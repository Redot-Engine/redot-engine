using System;
using System.Collections;
using System.Collections.Generic;
using System.Reflection;
using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Helpers that bridge Unity's reflection based serialization with the
	/// Godot scene metadata written by the Redot Unity importer.
	/// </summary>
	public static class UnityRuntime
	{
		public static void ApplySerializedFields(object target)
		{
			if (target is GodotObject godotObject && godotObject.HasMeta("unity_fields"))
			{
				Variant meta = godotObject.GetMeta("unity_fields");
				if (meta.VariantType == Variant.Type.Dictionary)
				{
					ApplySerializedFields(target, godotObject, meta.AsGodotDictionary());
				}
			}
		}

		public static void ApplySerializedFields(object target, GodotObject context, Godot.Collections.Dictionary fields)
		{
			Type type = target.GetType();
			foreach (KeyValuePair<Variant, Variant> pair in fields)
			{
				string name = pair.Key.AsString();
				FieldInfo? field = FindField(type, name);
				if (field == null)
				{
					continue;
				}
				try
				{
					object? converted = ConvertValue(pair.Value, field.FieldType, context);
					if (converted != null || !field.FieldType.IsValueType || Nullable.GetUnderlyingType(field.FieldType) != null)
					{
						field.SetValue(target, converted);
					}
				}
				catch (Exception e)
				{
					Godot.GD.PushWarning($"UnityRuntime: could not apply serialized field '{name}' on {type.FullName}: {e.Message}");
				}
			}
		}

		private static FieldInfo? FindField(Type type, string name)
		{
			while (type != null && type != typeof(object))
			{
				FieldInfo? field = type.GetField(name, BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.DeclaredOnly);
				if (field != null)
				{
					return field;
				}
				type = type.BaseType;
			}
			return null;
		}

		public static object? ConvertValue(Variant value, Type targetType, GodotObject context)
		{
			return ConvertObject(value.Obj, targetType, context);
		}

		public static object? ConvertObject(object? raw, Type targetType, GodotObject context)
		{
			if (raw == null || raw is Variant nil && ((Variant)nil).VariantType == Variant.Type.Nil)
			{
				return null;
			}
			if (raw is Variant variant)
			{
				raw = variant.Obj;
			}

			Type type = Nullable.GetUnderlyingType(targetType) ?? targetType;

			if (type == typeof(object))
			{
				return raw;
			}
			if (type == typeof(string))
			{
				return raw.ToString();
			}
			if (type == typeof(bool))
			{
				return raw is bool b ? b : Convert.ToBoolean(raw);
			}
			if (type.IsEnum)
			{
				if (raw is string enumName)
				{
					return Enum.Parse(type, enumName);
				}
				return Enum.ToObject(type, Convert.ToInt64(raw));
			}
			if (type == typeof(int)) return Convert.ToInt32(raw);
			if (type == typeof(long)) return Convert.ToInt64(raw);
			if (type == typeof(float)) return Convert.ToSingle(raw);
			if (type == typeof(double)) return Convert.ToDouble(raw);
			if (type == typeof(uint)) return Convert.ToUInt32(raw);
			if (type == typeof(byte)) return Convert.ToByte(raw);

			// Unity math types map from their Godot counterparts.
			if (type == typeof(Vector2) && raw is Godot.Vector2 gv2) return (Vector2)gv2;
			if (type == typeof(Vector3) && raw is Godot.Vector3 gv3) return (Vector3)gv3;
			if (type == typeof(Vector4) && raw is Godot.Vector4 gv4) return (Vector4)gv4;
			if (type == typeof(Quaternion) && raw is Godot.Quaternion gq) return new Quaternion(gq.X, gq.Y, gq.Z, gq.W);
			if (type == typeof(Color) && raw is Godot.Color gc) return (Color)gc;
			if (type == typeof(Rect) && raw is Godot.Rect2 gr) return new Rect(gr.Position.X, gr.Position.Y, gr.Size.X, gr.Size.Y);

			if (raw is Godot.Collections.Dictionary dictionary)
			{
				if (type == typeof(GameObject))
				{
					return null;
				}
				if (typeof(IDictionary).IsAssignableFrom(type))
				{
					Type? valueType = type.IsGenericType ? type.GetGenericArguments()[1] : typeof(object);
					IDictionary result = (IDictionary)Activator.CreateInstance(type)!;
					foreach (KeyValuePair<Variant, Variant> pair in dictionary)
					{
						result[pair.Key.Obj] = ConvertObject(pair.Value.Obj, valueType, context);
					}
					return result;
				}
				return null;
			}
			if (raw is Godot.Collections.Array array)
			{
				Type? elementType = null;
				if (type.IsArray)
				{
					elementType = type.GetElementType();
					Array result = Array.CreateInstance(elementType!, array.Count);
					for (int i = 0; i < array.Count; i++)
					{
						result.SetValue(ConvertObject(array[i].Obj, elementType!, context), i);
					}
					return result;
				}
				if (type.IsGenericType && typeof(IList).IsAssignableFrom(type))
				{
					elementType = type.GetGenericArguments()[0];
					IList result = (IList)Activator.CreateInstance(type)!;
					for (int i = 0; i < array.Count; i++)
					{
						result.Add(ConvertObject(array[i].Obj, elementType, context));
					}
					return result;
				}
				return null;
			}

			if (raw is string path && typeof(UnityEngine.Object).IsAssignableFrom(type) || raw is NodePath)
			{
				string nodePath = raw is NodePath np ? np.ToString() : (string)raw;
				Godot.Node? target = context is Godot.Node contextNode ? ResolveNode(contextNode, nodePath) : null;
				if (target != null)
				{
					object? resolved = ResolveNodeReference(target, type);
					if (resolved != null)
					{
						return resolved;
					}
				}
			}

			if (raw is Godot.GodotObject godotResource && typeof(UnityEngine.Object).IsAssignableFrom(type))
			{
				object? wrapped = WrapGodotResource(godotResource, type);
				if (wrapped != null)
				{
					return wrapped;
				}
			}

			if (type.IsInstanceOfType(raw))
			{
				return raw;
			}

			try
			{
				return Convert.ChangeType(raw, type);
			}
			catch
			{
				return type.IsValueType ? Activator.CreateInstance(type) : null;
			}
		}

		private static Godot.Node? ResolveNode(Godot.Node context, string path)
		{
			if (string.IsNullOrEmpty(path) || path == ".")
			{
				return context;
			}
			return context.GetNodeOrNull(new NodePath(path));
		}

		private static object? ResolveNodeReference(Godot.Node target, Type type)
		{
			if (type == typeof(GameObject))
			{
				return GameObject.ForNode(target);
			}
			if (type == typeof(Transform))
			{
				return GameObject.ForNode(target).transform;
			}
			if (type.IsInstanceOfType(target))
			{
				return target;
			}
			GameObject go = GameObject.ForNode(target);
			if (typeof(IComponent).IsAssignableFrom(type))
			{
				MethodInfo? method = typeof(GameObject).GetMethod(nameof(GameObject.GetComponent))?.MakeGenericMethod(type);
				if (method != null)
				{
					return method.Invoke(go, null);
				}
			}
			return null;
		}

		private static object? WrapGodotResource(Godot.GodotObject resource, Type type)
		{
			if (type.IsInstanceOfType(resource))
			{
				return resource;
			}
			if (resource is Godot.Texture2D texture && (type == typeof(Texture2D) || type == typeof(Texture)))
			{
				return new Texture2D { godot = texture };
			}
			if (resource is Godot.ShaderMaterial material && type == typeof(Material))
			{
				return new Material { godot = material };
			}
			if (resource is Godot.Shader shader && type == typeof(Shader))
			{
				return new Shader { godot = shader };
			}
			if (type == typeof(Sprite) && resource is Godot.Texture2D spriteTexture)
			{
				Texture2D tex = new Texture2D { godot = spriteTexture };
				return new Sprite { texture = tex };
			}
			return null;
		}
	}
}

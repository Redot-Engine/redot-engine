using System;
using System.Collections.Generic;
using System.Reflection;

namespace UnityEngine
{
	public enum FindObjectsSortMode
	{
		None = 0,
		InstanceID = 1
	}

	public enum FindObjectsInactive
	{
		Exclude = 0,
		Include = 1
	}

	/// <summary>
	/// Runtime implementations shared by Object and MonoBehaviour static methods
	/// (Instantiate/FindObjectsOfType/...). MonoBehaviour cannot inherit
	/// UnityEngine.Object in this compatibility layer because it derives from
	/// Godot.Node, so both classes forward here.
	/// </summary>
	internal static class UnityObjectOps
	{
		public static T Instantiate<T>(T original) where T : class
		{
			return Instantiate(original, null, null, null);
		}

		public static T Instantiate<T>(T original, Transform? parent) where T : class
		{
			return Instantiate(original, parent, null, null);
		}

		public static T Instantiate<T>(T original, Transform? parent, bool instantiateInWorldSpace) where T : class
		{
			return Instantiate(original, parent, null, null);
		}

		public static T Instantiate<T>(T original, Vector3 position, Quaternion rotation) where T : class
		{
			return Instantiate(original, null, position, rotation);
		}

		public static T Instantiate<T>(T original, Vector3 position, Quaternion rotation, Transform? parent) where T : class
		{
			return Instantiate(original, parent, position, rotation);
		}

		private static T Instantiate<T>(T original, Transform? parent, Vector3? position, Quaternion? rotation) where T : class
		{
			if (original == null)
			{
				return original;
			}

			if (original is GameObject go)
			{
				GameObject clone = CloneGameObject(go, parent);
				ApplyPlacement(clone, position, rotation);
				return (T)(object)clone;
			}

			if (original is Component component)
			{
				GameObject source = component.gameObject;
				GameObject clone = CloneGameObject(source, parent);
				object? result = FindOrCreateComponent(clone, typeof(T));
				if (result == null && clone.godot is T directClone)
				{
					result = directClone;
				}
				ApplyPlacement(clone, position, rotation);
				if (result != null)
				{
					return (T)result;
				}
				return default!;
			}

			if (original is ScriptableObject scriptable)
			{
				ScriptableObject clone = (ScriptableObject)Activator.CreateInstance(scriptable.GetType(), true)!;
				CopySerializableFields(scriptable, clone);
				return (T)(object)clone;
			}

			if (original is Object obj)
			{
				Type type = obj.GetType();
				ConstructorInfo? copyCtor = type.GetConstructor(new Type[] { type });
				object clone;
				if (copyCtor != null)
				{
					clone = copyCtor.Invoke(new object[] { obj });
				}
				else
				{
					clone = Activator.CreateInstance(type, true)!;
					CopySerializableFields(obj, clone);
				}
				return (T)clone;
			}

			return original;
		}

		private static GameObject CloneGameObject(GameObject source, Transform? parent)
		{
			Godot.Node cloneNode = (Godot.Node)source.godot.Duplicate();
			Godot.Node? parentNode = parent != null ? parent.gameObject.godot : null;
			if (parentNode != null)
			{
				parentNode.AddChild(cloneNode);
			}
			else
			{
				Godot.SceneTree? tree = Godot.Engine.GetMainLoop() as Godot.SceneTree;
				Godot.Node? scene = tree?.CurrentScene ?? tree?.Root;
				scene?.AddChild(cloneNode);
			}
			return GameObject.ForNode(cloneNode)!;
		}

		private static void ApplyPlacement(GameObject clone, Vector3? position, Quaternion? rotation)
		{
			if (position.HasValue)
			{
				clone.transform.position = position.Value;
			}
			if (rotation.HasValue)
			{
				clone.transform.rotation = rotation.Value;
			}
		}

		private static object? FindOrCreateComponent(GameObject go, Type type)
		{
			if (CompatTypes.IsCompatWrapper(type))
			{
				if (!CompatTypes.NodeSupportsWrapper(type, go.godot))
				{
					return null;
				}
				return go.GetComponentByType(type);
			}
			return FindComponentInNode(go.godot, type);
		}

		private static object? FindComponentInNode(Godot.Node node, Type type)
		{
			if (type.IsInstanceOfType(node))
			{
				return node;
			}
			foreach (Godot.Node child in node.GetChildren())
			{
				object? found = FindComponentInNode(child, type);
				if (found != null)
				{
					return found;
				}
			}
			return null;
		}

		private static void CopySerializableFields(object source, object destination)
		{
			Type type = source.GetType();
			while (type != null && type != typeof(object))
			{
				FieldInfo[] fields = type.GetFields(BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.DeclaredOnly);
				foreach (FieldInfo field in fields)
				{
					if (field.IsStatic || field.IsLiteral)
					{
						continue;
					}
					if (field.Name.StartsWith("m_", StringComparison.Ordinal)
						|| field.Name.StartsWith("_", StringComparison.Ordinal))
					{
						continue;
					}
					object? value = field.GetValue(source);
					field.SetValue(destination, value);
				}
				type = type.BaseType;
			}
		}

		// ---- Find APIs ----

		public static T FindObjectOfType<T>(bool includeInactive = false)
		{
			T[] all = FindObjectsOfType<T>(includeInactive);
			return all.Length > 0 ? all[0] : default!;
		}

		public static Object? FindObjectOfType(Type type, bool includeInactive = false)
		{
			return FindObjectOfTypeInternal(type, includeInactive) as Object;
		}

		public static T[] FindObjectsOfType<T>(bool includeInactive = false)
		{
			List<object> results = new List<object>();
			CollectAllObjects(typeof(T), includeInactive, results);
			T[] typed = new T[results.Count];
			for (int i = 0; i < results.Count; i++)
			{
				typed[i] = (T)results[i];
			}
			return typed;
		}

		public static Object[] FindObjectsOfType(Type type, bool includeInactive = false)
		{
			List<object> results = new List<object>();
			CollectAllObjects(type, includeInactive, results);
			List<Object> typed = new List<Object>();
			foreach (object result in results)
			{
				if (result is Object obj)
				{
					typed.Add(obj);
				}
			}
			return typed.ToArray();
		}

		public static T FindAnyObjectByType<T>()
		{
			return FindObjectOfType<T>(false);
		}

		public static T FindAnyObjectByType<T>(FindObjectsInactive inactive)
		{
			return FindObjectOfType<T>(inactive == FindObjectsInactive.Include);
		}

		public static Object? FindAnyObjectByType(Type type, FindObjectsInactive inactive)
		{
			return FindObjectOfType(type, inactive == FindObjectsInactive.Include);
		}

		public static T FindFirstObjectByType<T>()
		{
			return FindObjectOfType<T>(false);
		}

		public static T FindFirstObjectByType<T>(FindObjectsInactive inactive)
		{
			return FindObjectOfType<T>(inactive == FindObjectsInactive.Include);
		}

		public static Object? FindFirstObjectByType(Type type, FindObjectsInactive inactive)
		{
			return FindObjectOfType(type, inactive == FindObjectsInactive.Include);
		}

		public static T[] FindObjectsByType<T>()
		{
			return FindObjectsOfType<T>(false);
		}

		public static T[] FindObjectsByType<T>(FindObjectsSortMode sortMode)
		{
			return FindObjectsOfType<T>(false);
		}

		public static T[] FindObjectsByType<T>(FindObjectsInactive inactive, FindObjectsSortMode sortMode)
		{
			return FindObjectsOfType<T>(inactive == FindObjectsInactive.Include);
		}

		public static Object[] FindObjectsByType(Type type, FindObjectsSortMode sortMode)
		{
			return FindObjectsOfType(type, false);
		}

		public static Object[] FindObjectsByType(Type type, FindObjectsInactive inactive, FindObjectsSortMode sortMode)
		{
			return FindObjectsOfType(type, inactive == FindObjectsInactive.Include);
		}

		private static object? FindObjectOfTypeInternal(Type type, bool includeInactive)
		{
			List<object> results = new List<object>();
			CollectAllObjects(type, includeInactive, results);
			return results.Count > 0 ? results[0] : null;
		}

		private static void CollectAllObjects(Type type, bool includeInactive, List<object> results)
		{
			Godot.SceneTree? tree = Godot.Engine.GetMainLoop() as Godot.SceneTree;
			Godot.Node? root = tree?.Root;
			if (root == null)
			{
				return;
			}
			CollectNode(root, type, results);
		}

		private static void CollectNode(Godot.Node node, Type type, List<object> results)
		{
			if (type.IsInstanceOfType(node))
			{
				results.Add(node);
			}
			else if (type == typeof(GameObject))
			{
				GameObject? wrapper = GameObject.ForNode(node);
				if (wrapper != null)
				{
					results.Add(wrapper);
				}
			}
			else if (CompatTypes.IsCompatWrapper(type) && CompatTypes.NodeSupportsWrapper(type, node))
			{
				GameObject? wrapper = GameObject.ForNode(node);
				if (wrapper != null)
				{
					object? component = wrapper.GetComponentByType(type);
					if (component != null)
					{
						results.Add(component);
					}
				}
			}
			foreach (Godot.Node child in node.GetChildren())
			{
				CollectNode(child, type, results);
			}
		}
	}
}

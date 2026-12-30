using System;
using System.Reflection;
using System.Text.Json;
using System.Text.Json.Serialization;

namespace UnityEngine
{
	/// <summary>
	/// Managed implementation of Unity's JsonUtility backed by
	/// System.Text.Json. Public fields are included to match Unity's
	/// serialization model.
	/// </summary>
	public static class JsonUtility
	{
		private static readonly JsonSerializerOptions _options = new JsonSerializerOptions
		{
			IncludeFields = true,
			PropertyNameCaseInsensitive = true,
			NumberHandling = JsonNumberHandling.AllowReadingFromString,
			ReadCommentHandling = JsonCommentHandling.Skip,
			AllowTrailingCommas = true
		};

		public static string ToJson(object obj)
		{
			return ToJson(obj, false);
		}

		public static string ToJson(object obj, bool prettyPrint)
		{
			if (obj == null)
			{
				return "{}";
			}
			if (!prettyPrint)
			{
				return JsonSerializer.Serialize(obj, obj.GetType(), _options);
			}
			JsonSerializerOptions prettyOptions = new JsonSerializerOptions(_options)
			{
				WriteIndented = true
			};
			return JsonSerializer.Serialize(obj, obj.GetType(), prettyOptions);
		}

		public static T FromJson<T>(string json)
		{
			if (string.IsNullOrWhiteSpace(json))
			{
				return CreateDefault<T>();
			}
			try
			{
				T? result = JsonSerializer.Deserialize<T>(json, _options);
				return result != null ? result : CreateDefault<T>();
			}
			catch (Exception e)
			{
				Debug.LogError("JsonUtility.FromJson failed: " + e.Message);
				return CreateDefault<T>();
			}
		}

		public static object? FromJson(string json, Type type)
		{
			if (string.IsNullOrWhiteSpace(json) || type == null)
			{
				return null;
			}
			try
			{
				return JsonSerializer.Deserialize(json, type, _options);
			}
			catch (Exception e)
			{
				Debug.LogError("JsonUtility.FromJson failed: " + e.Message);
				return null;
			}
		}

		public static void FromJsonOverwrite(string json, object objectToOverwrite)
		{
			if (objectToOverwrite == null || string.IsNullOrWhiteSpace(json))
			{
				return;
			}
			try
			{
				Type type = objectToOverwrite.GetType();
				object? parsed = JsonSerializer.Deserialize(json, type, _options);
				if (parsed == null)
				{
					return;
				}
				for (Type? current = type; current != null && current != typeof(object); current = current.BaseType)
				{
					FieldInfo[] fields = current.GetFields(BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.DeclaredOnly);
					foreach (FieldInfo field in fields)
					{
						if (field.IsInitOnly || field.IsLiteral)
						{
							continue;
						}
						field.SetValue(objectToOverwrite, field.GetValue(parsed));
					}
				}
			}
			catch (Exception e)
			{
				Debug.LogError("JsonUtility.FromJsonOverwrite failed: " + e.Message);
			}
		}

		private static T CreateDefault<T>()
		{
			try
			{
				return Activator.CreateInstance<T>();
			}
			catch (Exception)
			{
				return default!;
			}
		}
	}
}

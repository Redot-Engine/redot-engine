using Godot;
using System;

namespace UnityEngine
{
	public static partial class Resources
	{
		/// <summary>
		/// Root path for resources in the Godot project. Override before loading assets.
		/// </summary>
		public static string ResourceRoot = "res://Resources/";

		/// <summary>
		/// Default texture extension for Load&lt;Texture2D&gt;.
		/// </summary>
		public static string TextureExtension = ".jpg";

		/// <summary>
		/// Default mesh extension for Load&lt;Mesh&gt;.
		/// </summary>
		public static string MeshExtension = ".obj";

		/// <summary>
		/// Default shader extension for Load&lt;Shader&gt;.
		/// </summary>
		public static string ShaderExtension = ".gdshader";

		public static T? Load<T>(string path) where T : Object
		{
			if (typeof(T) == typeof(Texture2D))
			{
				var godotTex = GD.Load<Godot.Texture2D>(ResourceRoot + path + TextureExtension);
				if (godotTex == null) godotTex = GD.Load<Godot.Texture2D>(ResourceRoot + path + ".png");
				if (godotTex == null) godotTex = GD.Load<Godot.Texture2D>(path); // try absolute
				return godotTex != null ? (T)(Object)new Texture2D(godotTex) : null;
			}

			if (typeof(T) == typeof(Font))
			{
				var godotFont = GD.Load<Godot.Font>(ResourceRoot + path + ".ttf");
				if (godotFont == null) godotFont = GD.Load<Godot.Font>(ResourceRoot + path + ".otf");
				if (godotFont == null) godotFont = GD.Load<Godot.Font>(path);
				return godotFont != null ? (T)(Object)new Font(godotFont) : null;
			}

			if (typeof(T) == typeof(TextAsset))
			{
				string textPath = path.StartsWith("res://") || System.IO.Path.IsPathRooted(path)
					? path
					: ResourceRoot + path;
				if (!textPath.StartsWith("res://") && !System.IO.Path.IsPathRooted(textPath))
				{
					textPath = "res://" + textPath;
				}
				using var file = Godot.FileAccess.Open(textPath, Godot.FileAccess.ModeFlags.Read);
				if (file == null)
				{
					return null;
				}
				return (T)(Object)new TextAsset(file.GetAsText());
			}

			if (typeof(T) == typeof(Mesh))
			{
				var godotMesh = GD.Load<Godot.Mesh>(ResourceRoot + path + MeshExtension);
				if (godotMesh == null) godotMesh = GD.Load<Godot.Mesh>(path);
				if (godotMesh == null) return null;
				var m = new Mesh();
				m.SetGodotMesh(godotMesh);
				return (T)(Object)m;
			}

			if (typeof(T) == typeof(Shader))
			{
				var godotShader = GD.Load<Godot.Shader>(ResourceRoot + path + ShaderExtension);
				if (godotShader == null) godotShader = GD.Load<Godot.Shader>(path);
				return godotShader != null ? (T)(Object)new Shader { godot = godotShader } : null;
			}

			if (typeof(T) == typeof(Material))
			{
				var godotMat = GD.Load<Godot.ShaderMaterial>(ResourceRoot + path + ".tres");
				if (godotMat == null) godotMat = GD.Load<Godot.ShaderMaterial>(path);
				if (godotMat == null) return null;
				var shader = new Shader { godot = godotMat.Shader };
				var mat = new Material(shader);
				mat.godot = godotMat;
				return (T)(Object)mat;
			}

			Debug.LogError($"Resources.Load<{typeof(T).Name}>(\"{path}\"): type not supported.");
			return null;
		}

		public static Object? Load(string path)
		{
			return Load(path, typeof(Object));
		}

		public static Object? Load(string path, Type systemTypeInstance)
		{
			if (systemTypeInstance == null)
			{
				return null;
			}
			if (systemTypeInstance == typeof(Texture2D))
			{
				return Load<Texture2D>(path);
			}
			if (systemTypeInstance == typeof(Mesh))
			{
				return Load<Mesh>(path);
			}
			if (systemTypeInstance == typeof(Shader))
			{
				return Load<Shader>(path);
			}
			if (systemTypeInstance == typeof(Material))
			{
				return Load<Material>(path);
			}
			if (systemTypeInstance == typeof(Font))
			{
				var godotFont = GD.Load<Godot.Font>(ResourceRoot + path + ".ttf");
				if (godotFont == null) godotFont = GD.Load<Godot.Font>(ResourceRoot + path + ".otf");
				if (godotFont == null) godotFont = GD.Load<Godot.Font>(path);
				return godotFont != null ? new Font(godotFont) : null;
			}
			if (systemTypeInstance == typeof(TextAsset))
			{
				string textPath = path.StartsWith("res://") || System.IO.Path.IsPathRooted(path)
					? path
					: ResourceRoot + path;
				if (!textPath.StartsWith("res://") && !System.IO.Path.IsPathRooted(textPath))
				{
					textPath = "res://" + textPath;
				}
				string resolved = textPath;
				if (!resolved.EndsWith(".txt") && !resolved.EndsWith(".json") && !resolved.EndsWith(".bytes"))
				{
					resolved += ".txt";
				}
				using var file = Godot.FileAccess.Open(resolved, Godot.FileAccess.ModeFlags.Read);
				if (file == null)
				{
					return null;
				}
				return new TextAsset(file.GetAsText());
			}
			if (systemTypeInstance == typeof(AudioClip))
			{
				return Load<AudioClip>(path);
			}
			Debug.LogWarning($"Resources.Load(\"{path}\", typeof({systemTypeInstance.Name})): type not supported.");
			return null;
		}

		public static T? GetBuiltinResource<T>(string path) where T : Object
		{
			return GetBuiltinResource(typeof(T), path) as T;
		}

		public static Object? GetBuiltinResource(Type type, string path)
		{
			if (type == null)
			{
				return null;
			}
			if (type == typeof(Font))
			{
				return new Font(ThemeDB.FallbackFont) { name = path };
			}
			if (type == typeof(Texture2D))
			{
				Godot.Texture2D? fallback = ThemeDB.FallbackIcon;
				return fallback != null ? new Texture2D(fallback) : null;
			}
			if (type == typeof(Material))
			{
				return new Material(Shader.Find(path));
			}
			if (type == typeof(Shader))
			{
				return Shader.Find(path);
			}
			if (type == typeof(Mesh))
			{
				string lower = (path ?? "").ToLowerInvariant();
				if (lower.Contains("sphere"))
				{
					return GameObject.CreatePrimitiveMesh(PrimitiveType.Sphere);
				}
				if (lower.Contains("capsule"))
				{
					return GameObject.CreatePrimitiveMesh(PrimitiveType.Capsule);
				}
				if (lower.Contains("cylinder"))
				{
					return GameObject.CreatePrimitiveMesh(PrimitiveType.Cylinder);
				}
				if (lower.Contains("plane"))
				{
					return GameObject.CreatePrimitiveMesh(PrimitiveType.Plane);
				}
				if (lower.Contains("quad"))
				{
					return GameObject.CreatePrimitiveMesh(PrimitiveType.Quad);
				}
				return GameObject.CreatePrimitiveMesh(PrimitiveType.Cube);
			}
			Debug.LogWarning($"Resources.GetBuiltinResource: type '{type.Name}' is not supported.");
			return null;
		}

		public static AsyncOperation UnloadUnusedAssets()
		{
			var asyncOp = new AsyncOperation { isDone = true };
			return asyncOp;
		}

		public static void UnloadAsset(Object asset) { }
	}
}

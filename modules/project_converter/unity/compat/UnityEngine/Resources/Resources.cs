using Godot;
using System;
using System.Collections.Generic;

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

		public static T? Load<T>(string path) where T : class
		{
			if (string.IsNullOrEmpty(path))
			{
				return null;
			}
			if (typeof(T) == typeof(Texture2D))
			{
				var godotTex = GD.Load<Godot.Texture2D>(ResourceRoot + path + TextureExtension);
				if (godotTex == null) godotTex = GD.Load<Godot.Texture2D>(ResourceRoot + path + ".png");
				if (godotTex == null) godotTex = GD.Load<Godot.Texture2D>(path); // try absolute
				return godotTex != null ? (T)(object)new Texture2D(godotTex) : null;
			}

			if (typeof(T) == typeof(Font))
			{
				var godotFont = GD.Load<Godot.Font>(ResourceRoot + path + ".ttf");
				if (godotFont == null) godotFont = GD.Load<Godot.Font>(ResourceRoot + path + ".otf");
				if (godotFont == null) godotFont = GD.Load<Godot.Font>(path);
				return godotFont != null ? (T)(object)new Font(godotFont) : null;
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
				return (T)(object)new TextAsset(file.GetAsText());
			}

			if (typeof(T) == typeof(Mesh))
			{
				var godotMesh = GD.Load<Godot.Mesh>(ResourceRoot + path + MeshExtension);
				if (godotMesh == null) godotMesh = GD.Load<Godot.Mesh>(path);
				if (godotMesh == null) return null;
				var m = new Mesh();
				m.SetGodotMesh(godotMesh);
				return (T)(object)m;
			}

			if (typeof(T) == typeof(Shader))
			{
				var godotShader = GD.Load<Godot.Shader>(ResourceRoot + path + ShaderExtension);
				if (godotShader == null) godotShader = GD.Load<Godot.Shader>(path);
				return godotShader != null ? (T)(object)new Shader { godot = godotShader } : null;
			}

			if (typeof(T) == typeof(Material))
			{
				var godotMat = GD.Load<Godot.ShaderMaterial>(ResourceRoot + path + ".tres");
				if (godotMat == null) godotMat = GD.Load<Godot.ShaderMaterial>(path);
				if (godotMat == null) return null;
				var shader = new Shader { godot = godotMat.Shader };
				var mat = new Material(shader);
				mat.godot = godotMat;
				return (T)(object)mat;
			}

			if (typeof(T) == typeof(AudioClip))
			{
				string[] audioExtensions = { ".ogg", ".mp3", ".wav" };
				foreach (string extension in audioExtensions)
				{
					Godot.AudioStream? stream = GD.Load<Godot.AudioStream>(ResourceRoot + path + extension);
					if (stream == null)
					{
						stream = GD.Load<Godot.AudioStream>("res://" + path + extension);
					}
					if (stream != null)
					{
						AudioClip clip = new AudioClip
						{
							name = System.IO.Path.GetFileName(path),
							godotStream = stream,
							length = (float)stream.GetLength()
						};
						return (T)(object)clip;
					}
				}
				return null;
			}

			if (typeof(ScriptableObject).IsAssignableFrom(typeof(T)) || typeof(Godot.Resource).IsAssignableFrom(typeof(T)))
			{
				Godot.Resource? resource = LoadGodotResource(path);
				return resource as T;
			}

			Debug.LogError($"Resources.Load<{typeof(T).Name}>(\"{path}\"): type not supported.");
			return null;
		}

		private static Godot.Resource? LoadGodotResource(string path)
		{
			string normalizedPath = path.Replace('\\', '/');
			string[] candidates =
			{
				normalizedPath,
				ResourceRoot + normalizedPath,
				ResourceRoot + normalizedPath + ".tres",
				ResourceRoot + normalizedPath + ".res",
				"res://" + normalizedPath,
				"res://" + normalizedPath + ".tres"
			};
			foreach (string candidate in candidates)
			{
				if (string.IsNullOrEmpty(candidate))
				{
					continue;
				}
				string resourcePath = candidate.StartsWith("res://") ? candidate : "res://" + candidate.TrimStart('/');
				if (Godot.ResourceLoader.Exists(resourcePath))
				{
					Godot.Resource? loaded = GD.Load<Godot.Resource>(resourcePath);
					if (loaded != null)
					{
						return loaded;
					}
				}
			}
			string baseDirectory = ResourceRoot.TrimEnd('/');
			if (!baseDirectory.StartsWith("res://"))
			{
				baseDirectory = "res://" + baseDirectory.TrimStart('/');
			}
			string baseName = System.IO.Path.GetFileNameWithoutExtension(normalizedPath);
			string? found = FindBakedResource(baseDirectory, baseName);
			return string.IsNullOrEmpty(found) ? null : GD.Load<Godot.Resource>(found);
		}

		private static string? FindBakedResource(string directory, string baseName)
		{
			using DirAccess? dir = DirAccess.Open(directory);
			if (dir == null)
			{
				return null;
			}
			dir.ListDirBegin();
			while (true)
			{
				string entry = dir.GetNext();
				if (string.IsNullOrEmpty(entry))
				{
					break;
				}
				if (entry == "." || entry == "..")
				{
					continue;
				}
				string entryPath = directory + "/" + entry;
				if (dir.CurrentIsDir())
				{
					string? nested = FindBakedResource(entryPath, baseName);
					if (!string.IsNullOrEmpty(nested))
					{
						return nested;
					}
					continue;
				}
				string extension = System.IO.Path.GetExtension(entry).ToLowerInvariant();
				if (extension != ".tres" && extension != ".res")
				{
					continue;
				}
				string stem = System.IO.Path.GetFileNameWithoutExtension(entry);
				if (stem.Equals(baseName, StringComparison.OrdinalIgnoreCase)
					|| stem.StartsWith(baseName + "_", StringComparison.OrdinalIgnoreCase))
				{
					return entryPath;
				}
			}
			dir.ListDirEnd();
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

		public static T[] FindObjectsOfTypeAll<T>() where T : class
		{
			return UnityObjectOps.FindObjectsOfType<T>(true);
		}

		public static Object[] FindObjectsOfTypeAll(Type type)
		{
			return type == null ? Array.Empty<Object>() : UnityObjectOps.FindObjectsOfType(type, true);
		}

		public static T[] LoadAll<T>(string path) where T : class
		{
			List<T> results = new List<T>();
			if (string.IsNullOrEmpty(path))
			{
				return results.ToArray();
			}
			string directory = ResourceRoot.TrimEnd('/') + "/" + path.Trim('/');
			if (!directory.StartsWith("res://") && !directory.StartsWith("user://"))
			{
				directory = "res://" + directory;
			}
			CollectAssetsInDirectory<T>(directory, path.Trim('/'), results);
			return results.ToArray();
		}

		private static void CollectAssetsInDirectory<T>(string directory, string relativePrefix, List<T> results) where T : class
		{
			using DirAccess? dir = DirAccess.Open(directory);
			if (dir == null)
			{
				return;
			}
			dir.ListDirBegin();
			while (true)
			{
				string entry = dir.GetNext();
				if (string.IsNullOrEmpty(entry))
				{
					break;
				}
				if (entry == "." || entry == "..")
				{
					continue;
				}
				string entryPath = directory + "/" + entry;
				if (dir.CurrentIsDir())
				{
					CollectAssetsInDirectory<T>(entryPath, relativePrefix + "/" + entry, results);
					continue;
				}
				string extension = System.IO.Path.GetExtension(entry).ToLowerInvariant();
				if (extension != ".tres" && extension != ".res" && extension != ".scn" && extension != ".tscn"
					&& extension != ".png" && extension != ".jpg" && extension != ".jpeg" && extension != ".webp"
					&& extension != ".ogg" && extension != ".mp3" && extension != ".wav" && extension != ".ttf" && extension != ".otf")
				{
					continue;
				}
				string stem = System.IO.Path.GetFileNameWithoutExtension(entry);
				if (typeof(GameObject).IsAssignableFrom(typeof(T)) && (extension == ".scn" || extension == ".tscn"))
				{
					try
					{
						PackedScene? packed = GD.Load<PackedScene>(entryPath);
						if (packed != null)
						{
							Node? instance = packed.Instantiate();
							if (instance != null)
							{
								GameObject? go = GameObject.ForNode(instance);
								if (go != null && go is T typedGo)
								{
									results.Add(typedGo);
								}
								else
								{
									instance.QueueFree();
								}
							}
						}
					}
					catch
					{
					}
					continue;
				}
				try
				{
					T? asset = Load<T>(relativePrefix + "/" + stem);
					if (asset != null)
					{
						results.Add(asset);
					}
				}
				catch
				{
				}
			}
			dir.ListDirEnd();
		}
	}
}

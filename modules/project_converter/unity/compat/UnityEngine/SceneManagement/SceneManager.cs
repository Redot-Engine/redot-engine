using System;
using System.Collections.Generic;
using Godot;

namespace UnityEngine.SceneManagement
{
	public enum LoadSceneMode
	{
		Single = 0,
		Additive = 1
	}

	public static class SceneManager
	{
		public static int sceneCount => 1;
		public static int sceneCountInBuildSettings
		{
			get
			{
				EnsureBuildScenes();
				return Math.Max(1, _buildScenes.Count);
			}
		}
		private static readonly List<string> _buildScenes = new List<string>();
		private static bool _buildScenesScanned;
		private static Scene _activeScene = new Scene { name = "Scene", path = "", buildIndex = 0, isLoaded = true };

		public static event Action<Scene, LoadSceneMode>? sceneLoaded;
		public static event Action<Scene>? sceneUnloaded;
		public static event Action<Scene, Scene>? activeSceneChanged;

		public static void LoadScene(string sceneName, LoadSceneMode mode = LoadSceneMode.Single)
		{
			ActiveGodotScene(sceneName);
		}

		public static void LoadScene(int sceneBuildIndex, LoadSceneMode mode = LoadSceneMode.Single)
		{
			EnsureBuildScenes();
			if (sceneBuildIndex >= 0 && sceneBuildIndex < _buildScenes.Count)
			{
				ActiveGodotScene(_buildScenes[sceneBuildIndex]);
			}
		}

		public static AsyncOperation LoadSceneAsync(string sceneName, LoadSceneMode mode = LoadSceneMode.Single)
		{
			LoadScene(sceneName, mode);
			return new AsyncOperation { isDone = true, progress = 1f };
		}

		public static AsyncOperation LoadSceneAsync(int sceneBuildIndex, LoadSceneMode mode = LoadSceneMode.Single)
		{
			LoadScene(sceneBuildIndex, mode);
			return new AsyncOperation { isDone = true, progress = 1f };
		}

		public static AsyncOperation UnloadSceneAsync(Scene scene)
		{
			sceneUnloaded?.Invoke(scene);
			return new AsyncOperation { isDone = true, progress = 1f };
		}

		public static AsyncOperation UnloadSceneAsync(string sceneName)
		{
			return UnloadSceneAsync(new Scene { name = sceneName });
		}

		public static AsyncOperation UnloadSceneAsync(int sceneBuildIndex)
		{
			return UnloadSceneAsync(new Scene { buildIndex = sceneBuildIndex });
		}

		public static Scene GetActiveScene() => _activeScene;

		public static bool SetActiveScene(Scene scene)
		{
			Scene previous = _activeScene;
			_activeScene = scene ?? _activeScene;
			activeSceneChanged?.Invoke(previous, _activeScene);
			return true;
		}

		public static Scene GetSceneAt(int index)
		{
			return index == 0 ? _activeScene : new Scene { name = "", isLoaded = false };
		}

		public static Scene GetSceneByName(string name)
		{
			if (_activeScene.name == name)
			{
				return _activeScene;
			}
			return new Scene { name = name ?? "", isLoaded = false };
		}

		public static Scene GetSceneByPath(string scenePath)
		{
			if (_activeScene.path == scenePath)
			{
				return _activeScene;
			}
			return new Scene { path = scenePath ?? "", isLoaded = false };
		}

		public static Scene GetSceneByBuildIndex(int buildIndex)
		{
			EnsureBuildScenes();
			if (buildIndex >= 0 && buildIndex < _buildScenes.Count)
			{
				return GetSceneByName(_buildScenes[buildIndex]);
			}
			return new Scene { buildIndex = buildIndex, isLoaded = false };
		}

		public static Scene CreateScene(string sceneName)
		{
			return new Scene { name = sceneName ?? "", isLoaded = false };
		}

		public static void MoveGameObjectToScene(GameObject go, Scene scene) { }

		private static void ActiveGodotScene(string sceneName)
		{
			if (string.IsNullOrEmpty(sceneName))
			{
				return;
			}
			EnsureBuildScenes();
			SceneTree? tree = Engine.GetMainLoop() as SceneTree;
			if (tree == null)
			{
				return;
			}
			string path = sceneName;
			if (!path.StartsWith("res://", StringComparison.Ordinal))
			{
				string[] candidates = new string[]
				{
					"res://Scenes/" + sceneName + ".tscn",
					"res://Scenes/" + sceneName,
					"res://" + sceneName + ".tscn",
					"res://" + sceneName
				};
				path = "";
				foreach (string candidate in candidates)
				{
					if (ResourceLoader.Exists(candidate))
					{
						path = candidate;
						break;
					}
				}
			}
			Scene next = new Scene
			{
				name = sceneName,
				path = path,
				buildIndex = Math.Max(0, _buildScenes.IndexOf(sceneName)),
				isLoaded = true
			};
			Scene previous = _activeScene;
			_activeScene = next;
			if (!string.IsNullOrEmpty(path) && ResourceLoader.Exists(path))
			{
				tree.ChangeSceneToFile(path);
			}
			sceneUnloaded?.Invoke(previous);
			sceneLoaded?.Invoke(next, LoadSceneMode.Single);
			activeSceneChanged?.Invoke(previous, next);
		}

		internal static void RegisterBuildScene(string sceneName)
		{
			if (!string.IsNullOrEmpty(sceneName) && !_buildScenes.Contains(sceneName))
			{
				_buildScenes.Add(sceneName);
			}
		}

		internal static void EnsureBuildScenes()
		{
			if (_buildScenes.Count > 0 || _buildScenesScanned)
			{
				return;
			}
			_buildScenesScanned = true;
			using DirAccess? dir = DirAccess.Open("res://Scenes");
			if (dir == null)
			{
				return;
			}
			List<string> names = new List<string>();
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
				if (dir.CurrentIsDir())
				{
					continue;
				}
				string extension = System.IO.Path.GetExtension(entry).ToLowerInvariant();
				if (extension == ".tscn" || extension == ".scn")
				{
					names.Add(System.IO.Path.GetFileNameWithoutExtension(entry));
				}
			}
			dir.ListDirEnd();
			names.Sort(StringComparer.OrdinalIgnoreCase);
			foreach (string name in names)
			{
				RegisterBuildScene(name);
			}
		}

		internal static IReadOnlyList<string> BuildScenes
		{
			get
			{
				EnsureBuildScenes();
				return _buildScenes;
			}
		}
	}

	public static class SceneUtility
	{
		public static int GetBuildIndexByScenePath(string scenePath)
		{
			if (string.IsNullOrEmpty(scenePath))
			{
				return -1;
			}
			string normalized = scenePath.Replace('\\', '/');
			string withoutExtension = normalized;
			if (withoutExtension.EndsWith(".unity", StringComparison.OrdinalIgnoreCase))
			{
				withoutExtension = withoutExtension.Substring(0, withoutExtension.Length - ".unity".Length);
			}
			string name = System.IO.Path.GetFileName(withoutExtension);
			IReadOnlyList<string> scenes = SceneManager.BuildScenes;
			for (int i = 0; i < scenes.Count; i++)
			{
				string entry = scenes[i];
				if (entry.Equals(name, StringComparison.OrdinalIgnoreCase)
					|| entry.Equals(withoutExtension, StringComparison.OrdinalIgnoreCase)
					|| ("res://Scenes/" + entry + ".tscn").Equals(normalized, StringComparison.OrdinalIgnoreCase))
				{
					return i;
				}
			}
			return -1;
		}

		public static string GetScenePathByBuildIndex(int buildIndex)
		{
			IReadOnlyList<string> scenes = SceneManager.BuildScenes;
			if (buildIndex >= 0 && buildIndex < scenes.Count)
			{
				return "Assets/Scenes/" + scenes[buildIndex] + ".unity";
			}
			return "";
		}
	}
}

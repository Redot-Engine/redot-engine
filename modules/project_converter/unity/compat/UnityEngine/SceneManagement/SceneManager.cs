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
		public static int sceneCountInBuildSettings => Math.Max(1, _buildScenes.Count);
		private static readonly List<string> _buildScenes = new List<string>();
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
	}
}

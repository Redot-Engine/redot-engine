using System;
using System.Collections.Generic;

namespace UnityEngine.SceneManagement
{
	public class Scene
	{
		public int buildIndex = 0;
		public string name = "";
		public string path = "";
		public bool isLoaded = true;
		public int rootCount => 1;
		public bool IsValid() => isLoaded;

		public GameObject[] GetRootGameObjects()
		{
			Godot.SceneTree? tree = Godot.Engine.GetMainLoop() as Godot.SceneTree;
			if (tree?.CurrentScene == null)
			{
				return Array.Empty<GameObject>();
			}
			List<GameObject> roots = new List<GameObject>();
			foreach (Godot.Node child in tree.CurrentScene.GetChildren())
			{
				GameObject? wrapper = GameObject.ForNode(child);
				if (wrapper != null)
				{
					roots.Add(wrapper);
				}
			}
			return roots.ToArray();
		}
	}
}

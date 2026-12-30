using Godot;

namespace UnityEngine
{
	/// <summary>
	/// A class you can derive from for creating objects that live outside of scenes.
	/// Converted Redot projects bake ScriptableObjects as Resources, so this base
	/// inherits Godot.Resource to allow attaching converted C# scripts to them.
	/// </summary>
	public partial class ScriptableObject : Resource
	{
		public string name { get; set; } = "";
		public HideFlags hideFlags { get; set; } = HideFlags.None;

		public static T CreateInstance<T>() where T : ScriptableObject, new()
		{
			return new T();
		}

		public static ScriptableObject CreateInstance(System.Type type)
		{
			return (ScriptableObject)System.Activator.CreateInstance(type)!;
		}

		protected virtual void OnEnable() { }
		protected virtual void OnDisable() { }
		protected virtual void OnDestroy() { }
		protected virtual void OnValidate() { }
	}
}

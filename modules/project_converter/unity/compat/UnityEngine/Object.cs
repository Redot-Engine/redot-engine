using System;
using Godot;

namespace UnityEngine
{
	public class Object
	{
		public virtual string name { get; set; } = "";
		public HideFlags hideFlags { get; set; } = HideFlags.None;

		public virtual int GetInstanceID() => System.Runtime.CompilerServices.RuntimeHelpers.GetHashCode(this);

		public static void Destroy(object? obj, float t = 0f)
		{
			if (obj is GameObject go)
				go.godot.QueueFree();
			else if (obj is Component c)
				c.gameObject?.godot?.QueueFree();
			else if (obj is Node node)
				node.QueueFree();
			else if (obj is Godot.Resource resource)
				resource.Dispose();
		}

		public static void DestroyImmediate(object? obj)
		{
			if (obj is GameObject go)
				go.godot.Free();
			else if (obj is Component c)
				c.gameObject?.godot?.Free();
			else if (obj is Node node)
				node.Free();
			else if (obj is Godot.Resource resource)
				resource.Dispose();
		}

		public static void DontDestroyOnLoad(object? obj)
		{
			// Not fully supported in Godot; no-op as closest equivalent
		}

		public static T Instantiate<T>(T original) where T : class
			=> UnityObjectOps.Instantiate(original);

		public static T Instantiate<T>(T original, Transform? parent) where T : class
			=> UnityObjectOps.Instantiate(original, parent);

		public static T Instantiate<T>(T original, Transform? parent, bool instantiateInWorldSpace) where T : class
			=> UnityObjectOps.Instantiate(original, parent, instantiateInWorldSpace);

		public static T Instantiate<T>(T original, Vector3 position, Quaternion rotation) where T : class
			=> UnityObjectOps.Instantiate(original, position, rotation);

		public static T Instantiate<T>(T original, Vector3 position, Quaternion rotation, Transform? parent) where T : class
			=> UnityObjectOps.Instantiate(original, position, rotation, parent);

		public static Object? Instantiate(Object original)
			=> UnityObjectOps.Instantiate(original);

		public static Object? Instantiate(Object original, Transform? parent)
			=> UnityObjectOps.Instantiate(original, parent);

		public static Object? Instantiate(Object original, Transform? parent, bool instantiateInWorldSpace)
			=> UnityObjectOps.Instantiate(original, parent, instantiateInWorldSpace);

		public static Object? Instantiate(Object original, Vector3 position, Quaternion rotation)
			=> UnityObjectOps.Instantiate(original, position, rotation);

		public static Object? Instantiate(Object original, Vector3 position, Quaternion rotation, Transform? parent)
			=> UnityObjectOps.Instantiate(original, position, rotation, parent);

		public static T FindObjectOfType<T>()
			=> UnityObjectOps.FindObjectOfType<T>(false);

		public static T FindObjectOfType<T>(bool includeInactive)
			=> UnityObjectOps.FindObjectOfType<T>(includeInactive);

		public static Object? FindObjectOfType(Type type)
			=> UnityObjectOps.FindObjectOfType(type, false);

		public static Object? FindObjectOfType(Type type, bool includeInactive)
			=> UnityObjectOps.FindObjectOfType(type, includeInactive);

		public static T FindAnyObjectByType<T>()
			=> UnityObjectOps.FindAnyObjectByType<T>();
		public static T FindAnyObjectByType<T>(FindObjectsInactive inactive)
			=> UnityObjectOps.FindAnyObjectByType<T>(inactive);
		public static Object? FindAnyObjectByType(Type type)
			=> UnityObjectOps.FindAnyObjectByType(type, FindObjectsInactive.Exclude);
		public static Object? FindAnyObjectByType(Type type, FindObjectsInactive inactive)
			=> UnityObjectOps.FindAnyObjectByType(type, inactive);

		public static T FindFirstObjectByType<T>()
			=> UnityObjectOps.FindFirstObjectByType<T>();
		public static T FindFirstObjectByType<T>(FindObjectsInactive inactive)
			=> UnityObjectOps.FindFirstObjectByType<T>(inactive);
		public static Object? FindFirstObjectByType(Type type)
			=> UnityObjectOps.FindFirstObjectByType(type, FindObjectsInactive.Exclude);
		public static Object? FindFirstObjectByType(Type type, FindObjectsInactive inactive)
			=> UnityObjectOps.FindFirstObjectByType(type, inactive);

		public static T[] FindObjectsOfType<T>()
			=> UnityObjectOps.FindObjectsOfType<T>(false);

		public static T[] FindObjectsOfType<T>(bool includeInactive)
			=> UnityObjectOps.FindObjectsOfType<T>(includeInactive);

		public static Object[] FindObjectsOfType(Type type)
			=> UnityObjectOps.FindObjectsOfType(type, false);

		public static Object[] FindObjectsOfType(Type type, bool includeInactive)
			=> UnityObjectOps.FindObjectsOfType(type, includeInactive);

		public static T[] FindObjectsByType<T>()
			=> UnityObjectOps.FindObjectsByType<T>();
		public static T[] FindObjectsByType<T>(FindObjectsSortMode sortMode)
			=> UnityObjectOps.FindObjectsByType<T>(sortMode);
		public static T[] FindObjectsByType<T>(FindObjectsInactive inactive, FindObjectsSortMode sortMode)
			=> UnityObjectOps.FindObjectsByType<T>(inactive, sortMode);
		public static Object[] FindObjectsByType(Type type, FindObjectsSortMode sortMode)
			=> UnityObjectOps.FindObjectsByType(type, sortMode);
		public static Object[] FindObjectsByType(Type type, FindObjectsInactive inactive, FindObjectsSortMode sortMode)
			=> UnityObjectOps.FindObjectsByType(type, inactive, sortMode);

		public static bool operator ==(Object? a, Object? b)
		{
			if (a is null && b is null) return true;
			if (a is null || b is null) return false;
			return ReferenceEquals(a, b);
		}

		public static bool operator !=(Object? a, Object? b) => !(a == b);

		public override bool Equals(object? other)
		{
			if (other is Object o) return this == o;
			return false;
		}

		public override int GetHashCode() => base.GetHashCode();

		public override string ToString() => name;

		// Implicit bool conversion: null Object == false
		public static implicit operator bool(Object? obj) => obj is not null;
	}
}

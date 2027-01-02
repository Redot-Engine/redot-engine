/**************************************************************************/
/*  unity_compat.cpp                                                      */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             REDOT ENGINE                               */
/*                        https://redotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2024-present Redot Engine contributors                   */
/*                                          (see REDOT_AUTHORS.md)        */
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "unity_compat.h"

#include "../import/engine_importer.h"

#include "core/io/file_access.h"

// clang-format off

// Embedded UnityEngine compatibility layer C# sources.

namespace UnityCompatData {

struct SourceFile {
	const char *path;
	const char *contents;
};

static const SourceFile kFiles[] = {
	{ R"UNITYPATH(AssetBundle.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public class AssetBundle
	{
	}
})UNITYSRC" },
	{ R"UNITYPATH(Behaviour.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	/// <summary>
	/// Behaviours are Components that can be enabled or disabled.
	/// This is an interface so converted MonoBehaviours can derive from
	/// Godot.Node while still being usable as Unity Behaviours.
	/// </summary>
	public interface Behaviour : Component
	{
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(CachedAssetBundle.cs)UNITYPATH", R"UNITYSRC(using UnityEngine.Scripting;

namespace UnityEngine
{
	[UsedByNativeCode]
	public struct CachedAssetBundle
	{
		//
		// Fields
		//
		private string m_Name;

		private Hash128 m_Hash;

		//
		// Properties
		//
		public Hash128 hash {
			get {
				return this.m_Hash;
			}
			set {
				this.m_Hash = value;
			}
		}

		public string name {
			get {
				return this.m_Name;
			}
			set {
				this.m_Name = value;
			}
		}

		//
		// Constructors
		//
		public CachedAssetBundle (string name, Hash128 hash)
		{
			this.m_Name = name;
			this.m_Hash = hash;
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(Canvas.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public partial class Canvas : ComponentBase
	{
		public RenderMode renderMode { get; set; } = RenderMode.ScreenSpaceOverlay;
		public Camera? worldCamera { get; set; }
		public float planeDistance { get; set; } = 100f;
		public string sortingLayerName { get; set; } = "Default";
		public int sortingLayerID { get; set; } = 0;
		public int sortingOrder { get; set; } = 0;
		public bool overrideSorting { get; set; } = false;
		public bool pixelPerfect { get; set; } = false;
		public float scaleFactor { get; set; } = 1f;
		public float referencePixelsPerUnit { get; set; } = 100f;
		public int targetDisplay { get; set; } = 0;
		public Canvas? rootCanvas => this;
		public bool isRootCanvas => true;
		public Rect pixelRect => new Rect(0f, 0f, 1920f, 1080f);
		public Vector2 renderingDisplaySize => new Vector2(1920f, 1080f);
		public bool overridePixelPerfect { get; set; } = false;
		public float normalizedSortingGridSize { get; set; } = 1f;
		public AdditionalCanvasShaderChannels additionalShaderChannels { get; set; } = AdditionalCanvasShaderChannels.None;

		public static event System.Action? willRenderCanvases;
		public static void ForceUpdateCanvases() { }
		public static void ForceUpdateCanvases(bool dummy) { }
	}

	[System.Flags]
	public enum AdditionalCanvasShaderChannels
	{
		None = 0,
		TexCoord1 = 1,
		TexCoord2 = 2,
		TexCoord3 = 4,
		Normal = 8,
		Tangent = 16
	}

	public partial class CanvasGroup : ComponentBase
	{
		public float alpha { get; set; } = 1f;
		public bool interactable { get; set; } = true;
		public bool blocksRaycasts { get; set; } = true;
		public bool ignoreParentGroups { get; set; } = false;
	}

	public partial class CanvasRenderer : ComponentBase
	{
		public Color color { get; set; } = Color.white;
		public int absoluteDepth { get; set; } = 0;
		public bool cull { get; set; } = false;
		public bool hasMoved => false;
		public int materialCount { get; set; } = 0;
		public void SetAlpha(float alpha) { }
		public float GetAlpha() => 1f;
		public void SetColor(Color color) { }
		public void SetMaterial(Material material, int index) { }
		public void Clear() { }
		public void SetTexture(Texture texture) { }
		public void SetMesh(Mesh mesh) { }
		public void SetVertices(UIVertex[] vertices, int size) { }
		public void SetVertices(UIVertex[] vertices, int start, int size) { }
		public void SetVertices(System.Collections.Generic.List<UIVertex> vertices) { }
		public void SetVertices(System.Collections.Generic.List<UIVertex> vertices, int start, int size) { }
		public void GetVertices(System.Collections.Generic.List<UIVertex> vertices) { }
		public void EnableRectClipping(Rect rect) { }
		public void DisableRectClipping() { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Component.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	/// <summary>
	/// Interface implemented by all Unity components. Converted MonoBehaviours
	/// derive from Godot.Node and therefore cannot inherit the Component class
	/// directly, so shared Unity APIs are exposed through this interface.
	/// </summary>
	public interface Component : IComponent
	{
		bool enabled { get; set; }
		GameObject gameObject { get; }
		Transform transform { get; }
		Renderer? renderer { get; }
		bool enabledInHierarchy { get; }
		bool isActiveAndEnabled { get; }
		string tag { get; set; }
		string name { get; set; }
		bool CompareTag(string tag);

		T? GetComponent<T>() where T : class;
		Component? GetComponent(System.Type type);
		bool TryGetComponent<T>(out T component) where T : class;
		T[] GetComponents<T>() where T : class;
		T? GetComponentInChildren<T>() where T : class;
		T? GetComponentInChildren<T>(bool includeInactive) where T : class;
		T[] GetComponentsInChildren<T>() where T : class;
		T[] GetComponentsInChildren<T>(bool includeInactive) where T : class;
		T? GetComponentInParent<T>() where T : class;
		T[] GetComponentsInParent<T>() where T : class;
	}

	/// <summary>
	/// Base class for everything attached to a GameObject.
	/// </summary>
	public class ComponentBase : Object, Behaviour
	{
		private bool _enabled = true;
		private GameObject? _gameObject;

		public bool enabled
		{
			get => _enabled;
			set
			{
				if (value != _enabled)
				{
					_enabled = value;
					if (_enabled) OnComponentEnable();
					else OnComponentDisable();
				}
			}
		}

		public GameObject gameObject => _gameObject!;

		public Transform transform => _gameObject!.transform;

		public Renderer? renderer => _gameObject?.GetComponent<Renderer>();

		public bool enabledInHierarchy => _enabled && (_gameObject?.activeInHierarchy ?? false);

		public bool isActiveAndEnabled => _enabled && (_gameObject?.activeInHierarchy ?? false);

		public string tag
		{
			get => _gameObject?.tag ?? "Untagged";
			set { if (_gameObject != null) _gameObject.tag = value; }
		}

		public bool CompareTag(string tag) => _gameObject != null && _gameObject.CompareTag(tag);

		public override string name
		{
			get => _gameObject?.name ?? "";
			set { if (_gameObject != null) _gameObject.name = value; }
		}

		public void InternalSetGameObject(GameObject go) => _gameObject = go;

		public virtual void Init() {}

		public virtual void OnComponentEnable() {}

		public virtual void OnComponentDisable() {}

		public T? GetComponent<T>() where T : class
			=> gameObject.GetComponent<T>();

		public Component? GetComponent(System.Type type)
			=> gameObject.GetComponent(type);

		public bool TryGetComponent<T>(out T component) where T : class
			=> gameObject.TryGetComponent(out component);

		public T[] GetComponents<T>() where T : class
			=> gameObject.GetComponents<T>();

		public T? GetComponentInChildren<T>() where T : class
			=> gameObject.GetComponentInChildren<T>();

		public T? GetComponentInChildren<T>(bool includeInactive) where T : class
			=> gameObject.GetComponentInChildren<T>(includeInactive);

		public T[] GetComponentsInChildren<T>() where T : class
			=> gameObject.GetComponentsInChildren<T>();

		public T[] GetComponentsInChildren<T>(bool includeInactive) where T : class
			=> gameObject.GetComponentsInChildren<T>(includeInactive);

		public T? GetComponentInParent<T>() where T : class
			=> gameObject.GetComponentInParent<T>();

		public T[] GetComponentsInParent<T>() where T : class
			=> gameObject.GetComponentsInParent<T>();
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Debug.cs)UNITYPATH", R"UNITYSRC(using System;
using Godot;

namespace UnityEngine
{
	public static class Debug
	{
		const string nullString = "Null";

		public static bool isDebugBuild { get { return OS.IsDebugBuild(); } }

		// ---- Log ----
		public static void Log(object? obj)
		{
			GD.Print(obj?.ToString() ?? nullString);
		}

		public static void Log(object? obj, object? context)
		{
			GD.Print(obj?.ToString() ?? nullString);
		}

		public static void LogFormat(string format, params object?[] args)
		{
			GD.Print(string.Format(format, args));
		}

		public static void LogFormat(object? context, string format, params object?[] args)
		{
			GD.Print(string.Format(format, args));
		}

		// ---- Warning ----
		public static void LogWarning(object? obj)
		{
			GD.Print("WARNING: " + (obj?.ToString() ?? nullString));
		}

		public static void LogWarning(object? obj, object? context)
		{
			GD.Print("WARNING: " + (obj?.ToString() ?? nullString));
		}

		public static void LogWarningFormat(string format, params object?[] args)
		{
			GD.Print("WARNING: " + string.Format(format, args));
		}

		public static void LogWarningFormat(object? context, string format, params object?[] args)
		{
			GD.Print("WARNING: " + string.Format(format, args));
		}

		// ---- Error ----
		public static void LogError(object? obj)
		{
			GD.PrintErr(obj?.ToString() ?? nullString);
		}

		public static void LogError(object? obj, object? context)
		{
			GD.PrintErr(obj?.ToString() ?? nullString);
		}

		public static void LogErrorFormat(string format, params object?[] args)
		{
			GD.PrintErr(string.Format(format, args));
		}

		public static void LogErrorFormat(object? context, string format, params object?[] args)
		{
			GD.PrintErr(string.Format(format, args));
		}

		// ---- Exception ----
		public static void LogException(Exception exception)
		{
			GD.PrintErr($"Exception: {exception.Message}\n{exception.StackTrace}");
		}

		public static void LogException(Exception exception, object? context)
		{
			GD.PrintErr($"Exception: {exception.Message}\n{exception.StackTrace}");
		}

		// ---- Drawing ----
		public static void DrawLine(Vector3 start, Vector3 end) { }
		public static void DrawLine(Vector3 start, Vector3 end, Color color) { }
		public static void DrawLine(Vector3 start, Vector3 end, Color color, float duration) { }
		public static void DrawLine(Vector3 start, Vector3 end, Color color, float duration, bool depthTest) { }
		public static void DrawRay(Vector3 start, Vector3 dir) { }
		public static void DrawRay(Vector3 start, Vector3 dir, Color color) { }
		public static void DrawRay(Vector3 start, Vector3 dir, Color color, float duration) { }
		public static void DrawRay(Vector3 start, Vector3 dir, Color color, float duration, bool depthTest) { }

		// ---- Assert ----
		public static void Assert(bool condition)
		{
			if (!condition) GD.PrintErr("Assertion failed!");
		}

		public static void Assert(bool condition, string? message)
		{
			if (!condition) GD.PrintErr("Assertion failed: " + (message ?? ""));
		}

		public static void Assert(bool condition, object? message)
		{
			if (!condition) GD.PrintErr("Assertion failed: " + (message?.ToString() ?? ""));
		}

		public static void AssertFormat(bool condition, string format, params object?[] args)
		{
			if (!condition) GD.PrintErr("Assertion failed: " + string.Format(format, args));
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(GameObject.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections.Generic;
using System.Linq;
using System.Runtime.CompilerServices;
using Godot;
using UnityEngine;
using UnityEngine.AI;

namespace UnityEngine
{
	public enum PrimitiveType
	{
		Sphere = 0,
		Capsule = 1,
		Cylinder = 2,
		Cube = 3,
		Plane = 4,
		Quad = 5
	}

	public class GameObject : Object
	{
		/// <summary>The underlying Godot Node for this GameObject.</summary>
		public Node godot;

		private static readonly ConditionalWeakTable<Node, GameObject> _wrappers = new();

		private Transform? _transform;
		private MeshRenderer? _meshRenderer;
		private MeshFilter? _meshFilter;
		private bool _active = true;
		private bool _activeInitialized;
		private readonly Dictionary<Type, List<IComponent>> _components = new();

		/// <summary>Returns the wrapper that represents an existing Godot node.</summary>
		public static GameObject? ForNode(Node? node)
		{
			if (node == null)
			{
				return null;
			}
			return _wrappers.GetValue(node, n =>
			{
				GameObject wrapper = new GameObject(n);
				return wrapper;
			});
		}

		public override string name
		{
			get => godot.Name;
			set => godot.Name = value;
		}

		public override int GetInstanceID() => (int)godot.GetInstanceId();

		public GameObject gameObject => this;

		public Transform transform
		{
			get
			{
				if (_transform == null)
				{
					_transform = new Transform();
					_transform.InternalSetGameObject(this);
					_transform.Init();
				}
				return _transform;
			}
		}

		public bool activeSelf
		{
			get
			{
				if (godot is CanvasItem canvasItem)
				{
					return canvasItem.Visible;
				}
				if (!_activeInitialized)
				{
					_activeInitialized = true;
					_active = !godot.HasMeta("_unity_inactive");
				}
				return _active;
			}
		}

		public bool activeInHierarchy
		{
			get
			{
				Node? current = godot;
				while (current != null)
				{
					GameObject? wrapper = ForNode(current);
					if (wrapper != null && !wrapper.activeSelf)
					{
						return false;
					}
					current = current.GetParent();
				}
				return true;
			}
		}

		public int layer { get; set; } = 0;
		public string tag { get; set; } = "Untagged";

		public string scenePath => godot.GetPath().ToString();

		public SceneManagement.Scene scene
		{
			get
			{
				if (godot.IsInsideTree())
				{
					return SceneManagement.SceneManager.GetActiveScene();
				}
				return new SceneManagement.Scene { isLoaded = false };
			}
		}

		// ---- Constructors ----
		public GameObject(string? name = null, Node? existingNode = null)
		{
			if (existingNode != null)
			{
				godot = existingNode;
			}
			else
			{
				godot = new Node3D();
				UnityEngineAutoLoad.Instance?.AddChild(godot);
			}

			if (name != null)
			{
				this.name = name;
			}
		}

		internal GameObject(Node existingNode)
		{
			godot = existingNode;
		}

		public GameObject(string? name, Type componentType, params Type[] extraComponents) : this(name, (Node?)null)
		{
			AddComponent(componentType);
			foreach (Type type in extraComponents)
			{
				AddComponent(type);
			}
		}

		public GameObject(Type componentType, params Type[] extraComponents) : this(null, (Node?)null)
		{
			AddComponent(componentType);
			foreach (Type type in extraComponents)
			{
				AddComponent(type);
			}
		}

		public static GameObject CreatePrimitive(PrimitiveType type)
		{
			GameObject go = new GameObject(type.ToString());
			go.AddComponent<MeshRenderer>();
			MeshFilter filter = go.AddComponent<MeshFilter>();
			filter.sharedMesh = CreatePrimitiveMesh(type);
			switch (type)
			{
				case PrimitiveType.Sphere:
					go.AddComponent<SphereCollider>();
					break;
				case PrimitiveType.Capsule:
					go.AddComponent<CapsuleCollider>();
					break;
				case PrimitiveType.Cylinder:
					CapsuleCollider cylinderCollider = go.AddComponent<CapsuleCollider>();
					cylinderCollider.radius = 0.5f;
					cylinderCollider.height = 2f;
					break;
				case PrimitiveType.Plane:
				case PrimitiveType.Quad:
					go.AddComponent<MeshCollider>();
					break;
				default:
					go.AddComponent<BoxCollider>();
					break;
			}
			return go;
		}

		internal static Mesh CreatePrimitiveMesh(PrimitiveType type)
		{
			Godot.Mesh godotMesh = type switch
			{
				PrimitiveType.Sphere => new SphereMesh(),
				PrimitiveType.Capsule => new CapsuleMesh(),
				PrimitiveType.Cylinder => new CylinderMesh(),
				PrimitiveType.Plane => new PlaneMesh { Size = new Godot.Vector2(10f, 10f) },
				PrimitiveType.Quad => new QuadMesh(),
				_ => new BoxMesh()
			};
			Mesh mesh = new Mesh();
			mesh.SetGodotMesh(godotMesh);
			return mesh;
		}

		public Component? AddComponent(Type componentType)
		{
			if (componentType == null || componentType.IsAbstract || componentType.IsInterface
				|| !typeof(IComponent).IsAssignableFrom(componentType))
			{
				Debug.LogWarning($"GameObject.AddComponent: type '{componentType?.Name}' is not a component.");
				return null;
			}
			System.Reflection.MethodInfo? method = typeof(GameObject).GetMethod(nameof(AddComponent), Type.EmptyTypes);
			if (method == null)
			{
				return null;
			}
			object? result = method.MakeGenericMethod(componentType).Invoke(this, null);
			return result as Component;
		}

		// ---- Mesh validation ----
		public void ValidateMesh()
		{
			if (_meshRenderer != null && _meshFilter != null)
			{
				var mat = _meshRenderer.sharedMaterial;
				if (mat != null)
				{
					_meshRenderer.godotMeshInstance3D.MaterialOverride = mat.godot;
				}
				_meshRenderer.godotMeshInstance3D.Mesh = _meshFilter.sharedMesh?.GetGodotMesh();
			}
		}

		// ---- Component API ----
		public T AddComponent<T>() where T : class, IComponent
		{
			if (typeof(T) == typeof(MeshRenderer))
			{
				return (T)(IComponent)CreateSpecial(ref _meshRenderer);
			}
			if (typeof(T) == typeof(MeshFilter))
			{
				return (T)(IComponent)CreateSpecial(ref _meshFilter);
			}
			if (typeof(T) == typeof(Transform))
			{
				Debug.LogWarning("Transform is always present on GameObjects.");
				return (T)(IComponent)transform;
			}

			if (typeof(T).IsAbstract || typeof(T).IsInterface)
			{
				Debug.LogWarning($"GameObject.AddComponent: cannot instantiate abstract type '{typeof(T).Name}'.");
				return null!;
			}
			var c = (T)Activator.CreateInstance(typeof(T), true)!;
			c.InternalSetGameObject(this);
			if (c is Node componentNode && componentNode != godot)
			{
				if (componentNode.GetParent() == null)
				{
					godot.AddChild(componentNode);
				}
			}
			c.Init();

			if (_components.TryGetValue(typeof(T), out var list))
			{
				list.Add(c);
			}
			else
			{
				_components[typeof(T)] = new List<IComponent> { c };
			}

			return c;
		}

		private T CreateSpecial<T>(ref T? field) where T : class, IComponent
		{
			if (field != null)
			{
				Debug.LogWarning($"Component {typeof(T).Name} already added to {name}.");
				return field;
			}
			field = (T)Activator.CreateInstance(typeof(T), true)!;
			field.InternalSetGameObject(this);
			field.Init();
			return field;
		}

		public T? GetComponent<T>() where T : class
		{
			if (typeof(T) == typeof(MeshRenderer))
			{
				return _meshRenderer as T;
			}
			if (typeof(T) == typeof(MeshFilter))
			{
				return _meshFilter as T;
			}
			if (typeof(T) == typeof(Transform))
			{
				return transform as T;
			}

			if (godot is T direct)
			{
				return direct;
			}

			if (_components.TryGetValue(typeof(T), out var list) && list.Count > 0)
			{
				return list[0] as T;
			}

			bool isInterface = typeof(T).IsInterface;
			if (isInterface || !typeof(IComponent).IsAssignableFrom(typeof(T)))
			{
				// Interfaces (for example user-defined IDamageable) are matched
				// against wrappers and attached script nodes rather than being
				// created as components themselves.
				foreach (KeyValuePair<Type, List<IComponent>> pair in _components)
				{
					foreach (IComponent component in pair.Value)
					{
						if (component is T interfaceMatch)
						{
							return interfaceMatch;
						}
					}
				}
)UNITYSRC"
R"UNITYSRC(			}

			bool isWrapper = CompatTypes.IsCompatWrapper(typeof(T));
			foreach (Node child in godot.GetChildren())
			{
				if (child is T childComponent)
				{
					return childComponent;
				}
			}

			if (isInterface || !typeof(IComponent).IsAssignableFrom(typeof(T)))
			{
				return null;
			}

			if (!CompatTypes.NodeSupportsWrapper(typeof(T), godot) && CompatTypes.IsCompatWrapper(typeof(T)))
			{
				return null;
			}

			if (!typeof(Node).IsAssignableFrom(typeof(T)) || isWrapper)
			{
				// Built-in Unity component wrappers (Rigidbody, Camera,
				// Collider, AudioSource, UI widgets, ...) are created lazily
				// around this GameObject's node.
				object? created = Activator.CreateInstance(typeof(T));
				if (created is T wrapper && wrapper is IComponent wrapperComponent)
				{
					wrapperComponent.InternalSetGameObject(this);
					wrapperComponent.Init();
					_components[typeof(T)] = new List<IComponent> { wrapperComponent };
					return wrapper;
				}
			}

			return null;
		}

		public Component? GetComponent(Type componentType)
		{
			return GetComponentByType(componentType) as Component;
		}

		public bool TryGetComponent<T>(out T component) where T : class
		{
			component = GetComponent<T>()!;
			return component != null;
		}

		internal object? GetComponentByType(Type type)
		{
			if (type == null)
			{
				return null;
			}
			System.Reflection.MethodInfo? method = typeof(GameObject).GetMethod(nameof(GetComponent), Type.EmptyTypes);
			if (method == null)
			{
				return null;
			}
			return method.MakeGenericMethod(type).Invoke(this, null);
		}

		public bool CompareTag(string tag) => tag == this.tag || godot.IsInGroup(tag);

		public T[] GetComponents<T>() where T : class
		{
			if (typeof(T) == typeof(MeshRenderer))
			{
				return _meshRenderer != null ? new T[] { (T)(IComponent)_meshRenderer } : Array.Empty<T>();
			}
			if (typeof(T) == typeof(MeshFilter))
			{
				return _meshFilter != null ? new T[] { (T)(IComponent)_meshFilter } : Array.Empty<T>();
			}
			if (typeof(T) == typeof(Transform))
			{
				return new T[] { (T)(IComponent)transform };
			}

			List<T> results = new List<T>();
			if (godot is T direct)
			{
				results.Add(direct);
			}
			foreach (KeyValuePair<Type, List<IComponent>> pair in _components)
			{
				foreach (IComponent component in pair.Value)
				{
					if (component is T match)
					{
						results.Add(match);
					}
				}
			}
			foreach (Node child in godot.GetChildren())
			{
				if (child is T childComponent)
				{
					results.Add(childComponent);
				}
			}
			if (results.Count == 0)
			{
				T? single = GetComponent<T>();
				if (single != null)
				{
					results.Add(single);
				}
			}
			return results.ToArray();
		}

		public T? GetComponentInChildren<T>() where T : class
		{
			return GetComponentInChildrenInternal<T>(false, true);
		}

		public T? GetComponentInChildren<T>(bool includeInactive) where T : class
		{
			return GetComponentInChildrenInternal<T>(includeInactive, true);
		}

		private T? GetComponentInChildrenInternal<T>(bool includeInactive, bool includeSelf) where T : class
		{
			if (includeSelf)
			{
				var result = GetComponent<T>();
				if (result != null)
				{
					return result;
				}
			}

			foreach (Node child in godot.GetChildren())
			{
				if (child is T childComponent)
				{
					return childComponent;
				}
				if (!includeInactive && child is CanvasItem canvasItem && !canvasItem.Visible)
				{
					continue;
				}
				GameObject? childGO = ForNode(child);
				if (childGO != null)
				{
					var result = childGO.GetComponentInChildrenInternal<T>(includeInactive, true);
					if (result != null)
					{
						return result;
					}
				}
			}
			return null;
		}

		public T[] GetComponentsInChildren<T>() where T : class
		{
			return GetComponentsInChildren<T>(true);
		}

		public T[] GetComponentsInChildren<T>(bool includeInactive) where T : class
		{
			var results = new List<T>();
			CollectComponentsInChildren(includeInactive, results);
			return results.ToArray();
		}

		private void CollectComponentsInChildren<T>(bool includeInactive, List<T> results) where T : class
		{
			var selfComponents = GetComponents<T>();
			results.AddRange(selfComponents);
			foreach (Node child in godot.GetChildren())
			{
				if (!includeInactive && child is CanvasItem canvasItem && !canvasItem.Visible)
				{
					continue;
				}
				GameObject? childGO = ForNode(child);
				if (childGO != null)
				{
					childGO.CollectComponentsInChildren<T>(includeInactive, results);
				}
			}
		}

		public T? GetComponentInParent<T>() where T : class
		{
			var result = GetComponent<T>();
			if (result != null)
			{
				return result;
			}

			Node? parentNode = godot.GetParent();
			if (parentNode != null)
			{
				GameObject? parentGO = ForNode(parentNode);
				if (parentGO != null)
				{
					return parentGO.GetComponentInParent<T>();
				}
			}
			return null;
		}

		public T[] GetComponentsInParent<T>() where T : class
		{
			var results = new List<T>();
			results.AddRange(GetComponents<T>());

			Node? parentNode = godot.GetParent();
			if (parentNode != null)
			{
				GameObject? parentGO = ForNode(parentNode);
				if (parentGO != null)
				{
					results.AddRange(parentGO.GetComponentsInParent<T>());
				}
			}
			return results.ToArray();
		}

		// ---- Scene API ----
		public void SetActive(bool value)
		{
			_active = value;
			_activeInitialized = true;
			if (godot is Node3D node3D)
			{
				node3D.Visible = value;
			}
			else if (godot is CanvasItem canvasItem)
			{
				canvasItem.Visible = value;
			}
			else if (!value)
			{
				godot.SetMeta("_unity_inactive", true);
			}
			else
			{
				godot.RemoveMeta("_unity_inactive");
			}
		}

		public static GameObject? Find(string name)
		{
			var root = UnityEngineAutoLoad.Instance?.GetTree()?.Root;
			if (root == null)
			{
				return null;
			}
			var node = FindNodeByName(root, name);
			return node != null ? ForNode(node) : null;
		}

		public static GameObject[] FindGameObjectsWithTag(string tag)
		{
			var root = UnityEngineAutoLoad.Instance?.GetTree()?.Root;
			if (root == null)
			{
				return Array.Empty<GameObject>();
			}
			List<GameObject> results = new List<GameObject>();
			CollectByTag(root, tag, results);
			return results.ToArray();
		}

		public static GameObject? FindWithTag(string tag)
		{
			GameObject[] all = FindGameObjectsWithTag(tag);
			return all.Length > 0 ? all[0] : null;
		}

		public static GameObject? FindGameObjectWithTag(string tag) => FindWithTag(tag);

		private static void CollectByTag(Node parent, string tag, List<GameObject> results)
		{
			if (parent.IsInGroup(tag))
			{
				results.Add(ForNode(parent)!);
			}
			foreach (Node child in parent.GetChildren())
			{
				CollectByTag(child, tag, results);
			}
		}

		private static Node? FindNodeByName(Node parent, string name)
		{
			if (parent.Name == name)
			{
				return parent;
			}
			foreach (Node child in parent.GetChildren())
			{
				var result = FindNodeByName(child, name);
				if (result != null)
				{
					return result;
				}
			}
			return null;
		}

		// ---- Implicit conversions (for backward compat) ----
		public static implicit operator Node(GameObject go) => go.godot;
		public static implicit operator Node3D?(GameObject go) => go.godot as Node3D;
	}
}

namespace Unity.AI.Navigation
{
	public enum CollectObjects
	{
		All = 0,
		Volume = 1,
		Children = 2,
		MarkedWithModifier = 3
	}

	public enum NavMeshCollectGeometry
	{
		RenderMeshes = 0,
		PhysicsColliders = 1
	}

	/// <summary>
	/// Compatibility surface for Unity's AI Navigation package. Redot projects
	/// use Godot navigation; this wrapper lets scripts request rebuilds without
	/// requiring the Unity navigation bake pipeline.
	/// </summary>
	public partial class NavMeshSurface : MonoBehaviour
	{
		public CollectObjects collectObjects { get; set; } = CollectObjects.All;
)UNITYSRC"
R"UNITYSRC(		public NavMeshCollectGeometry useGeometry { get; set; } = NavMeshCollectGeometry.RenderMeshes;
		public LayerMask layerMask { get; set; } = ~0;
		public int defaultArea { get; set; }
		public int agentTypeID { get; set; }
		public NavMeshData? navMeshData { get; set; }
		public bool overrideTileSize { get; set; }
		public int tileSize { get; set; } = 256;
		public bool overrideVoxelSize { get; set; }
		public float voxelSize { get; set; } = 0.16666667f;
		public bool buildHeightMesh { get; set; }
		public float minRegionArea { get; set; }
		public bool overrideVoxelSizeValue => overrideVoxelSize;

		public void BuildNavMesh()
		{
			navMeshData ??= new NavMeshData();
		}

		public AsyncOperation BuildNavMeshAsync()
		{
			BuildNavMesh();
			return new AsyncOperation { isDone = true, progress = 1f };
		}

		public AsyncOperation UpdateNavMesh(NavMeshData data)
		{
			navMeshData = data;
			return new AsyncOperation { isDone = true, progress = 1f };
		}

		public void AddData()
		{
			navMeshData ??= new NavMeshData();
		}

		public void RemoveData()
		{
			navMeshData = null;
		}

		public void RemoveAllNavMeshData()
		{
			navMeshData = null;
		}
	}
}

namespace UnityEngine.AI
{
	public enum ObstacleAvoidanceType
	{
		NoObstacleAvoidance = 0,
		LowQualityObstacleAvoidance = 1,
		MedQualityObstacleAvoidance = 2,
		GoodQualityObstacleAvoidance = 3,
		HighQualityObstacleAvoidance = 4
	}

	public enum NavMeshPathStatus
	{
		PathComplete = 0,
		PathPartial = 1,
		PathInvalid = 2
	}

	public enum NavMeshBuildSettings
	{
		None = 0
	}

	public struct NavMeshHit
	{
		public Vector3 position;
		public Vector3 normal;
		public float distance;
		public int mask;
		public bool hit;
	}

	public class NavMeshPath
	{
		public Vector3[] corners = Array.Empty<Vector3>();
		public NavMeshPathStatus status = NavMeshPathStatus.PathInvalid;

		public void ClearCorners()
		{
			corners = Array.Empty<Vector3>();
			status = NavMeshPathStatus.PathInvalid;
		}
	}

	public class NavMeshData : Object
	{
		public Bounds sourceBounds { get; set; }
		public Vector3 position { get; set; }
		public Quaternion rotation { get; set; } = Quaternion.identity;
	}

	public static class NavMesh
	{
		public const int AllAreas = -1;
		public const int WalkableAreaModifier = 0;

		public static bool SamplePosition(Vector3 sourcePosition, out NavMeshHit hit, float maxDistance, int areaMask)
		{
			hit = new NavMeshHit
			{
				position = sourcePosition,
				normal = Vector3.up,
				distance = 0f,
				mask = areaMask,
				hit = true
			};
			return true;
		}

		public static bool CalculatePath(Vector3 sourcePosition, Vector3 targetPosition, int areaMask, NavMeshPath path)
		{
			if (path == null)
			{
				return false;
			}
			path.corners = new[] { sourcePosition, targetPosition };
			path.status = NavMeshPathStatus.PathComplete;
			return true;
		}

		public static bool Raycast(Vector3 sourcePosition, Vector3 targetPosition, out NavMeshHit hit, int areaMask)
		{
			hit = new NavMeshHit
			{
				position = targetPosition,
				normal = Vector3.up,
				distance = Vector3.Distance(sourcePosition, targetPosition),
				mask = areaMask,
				hit = true
			};
			return true;
		}

		public static bool FindClosestEdge(Vector3 sourcePosition, out NavMeshHit hit, int areaMask)
		{
			hit = new NavMeshHit
			{
				position = sourcePosition,
				normal = Vector3.up,
				distance = float.MaxValue,
				mask = areaMask,
				hit = false
			};
			return false;
		}

		public static void AddNavMeshData(NavMeshData data) { }
		public static void AddNavMeshData(NavMeshData data, Vector3 position, Quaternion rotation) { }
		public static void RemoveNavMeshData(NavMeshData data) { }
		public static void RemoveAllNavMeshData() { }
		public static int GetAreaFromName(string areaName) => 0;
		public static float GetAreaCost(int areaIndex) => 1f;
		public static void SetAreaCost(int areaIndex, float cost) { }
	}

	public class NavMeshAgent : ComponentBase
	{
		private bool _onNavMesh = true;
		private Vector3 _destination;
		private bool _hasPath;

		public float speed { get; set; } = 3.5f;
		public float angularSpeed { get; set; } = 120f;
		public float acceleration { get; set; } = 8f;
		public float stoppingDistance { get; set; } = 0f;
		public bool updatePosition { get; set; } = true;
		public bool updateRotation { get; set; } = true;
		public bool updateUpAxis { get; set; } = true;
		public float radius { get; set; } = 0.5f;
		public float height { get; set; } = 2f;
		public float baseOffset { get; set; } = 0f;
		public bool autoTraverseOffMeshLink { get; set; } = true;
		public bool autoBraking { get; set; } = true;
		public bool autoRepath { get; set; } = true;
		public ObstacleAvoidanceType obstacleAvoidanceType { get; set; } = ObstacleAvoidanceType.HighQualityObstacleAvoidance;
		public int avoidancePriority { get; set; } = 50;
		public bool isStopped { get; set; }
		public bool pathPending { get; set; }
		public bool hasPath { get => _hasPath; set => _hasPath = value; }
		public bool isOnNavMesh => enabled && _onNavMesh;
		public Vector3 velocity { get; set; }
		public Vector3 desiredVelocity { get; set; }
		public Vector3 steeringTarget { get; set; }
		public Vector3 destination { get => _destination; set => _destination = value; }
		public Vector3 nextPosition
		{
			get => transform.position;
			set => transform.position = value;
		}
		public Vector3 nextPositionRaw => transform.position;
		public NavMeshPath path { get; } = new NavMeshPath();
		public int areaMask { get; set; } = NavMesh.AllAreas;
		public int agentTypeID { get; set; }
		public float remainingDistance
		{
			get
			{
				if (!_hasPath)
				{
					return 0f;
				}
				return Vector3.Distance(transform.position, _destination);
			}
		}
		public float baseOffsetValue => baseOffset;
		public bool isPathStale => false;

		public void SetDestination(Vector3 target)
		{
			_destination = target;
			_hasPath = true;
			pathPending = false;
			path.corners = new[] { transform.position, target };
			path.status = NavMeshPathStatus.PathComplete;
			steeringTarget = target;
		}

		public bool CalculatePath(Vector3 targetPosition, NavMeshPath path)
		{
			if (path == null)
			{
				return false;
			}
			path.corners = new[] { transform.position, targetPosition };
			path.status = NavMeshPathStatus.PathComplete;
			return true;
		}

		public void ResetPath()
		{
			_hasPath = false;
			pathPending = false;
			velocity = Vector3.zero;
			desiredVelocity = Vector3.zero;
		}

		public void Stop()
		{
			isStopped = true;
			velocity = Vector3.zero;
			desiredVelocity = Vector3.zero;
		}

		public void Resume()
		{
			isStopped = false;
		}

		public bool Warp(Vector3 newPosition)
		{
			transform.position = newPosition;
			_onNavMesh = true;
			return true;
		}

		public void Move(Vector3 offset)
		{
			transform.position += offset;
		}

		public void SetAreaCost(int areaIndex, float areaCost) { }
		public float GetAreaCost(int areaIndex) => 1f;
		public void SetPath(NavMeshPath path) { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(IComponent.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	/// <summary>
	/// Interface implemented by all Unity components.
	/// </summary>
	public interface IComponent
	{
		bool enabled { get; set; }
		GameObject gameObject { get; }
		Transform transform { get; }
		void InternalSetGameObject(GameObject go);
		void Init();
		void OnComponentEnable();
		void OnComponentDisable();
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Input.cs)UNITYPATH", R"UNITYSRC(using Godot;
using System;
using System.Collections.Generic;

namespace UnityEngine
{
	public static class Input
	{
		// ---- Mouse ----
		public static Vector3 mousePosition
		{
			get
			{
				var vp = UnityEngineAutoLoad.Instance?.GetViewport();
				if (vp == null) return Vector3.zero;
				var pos = vp.GetMousePosition();
				return new Vector3(pos.X, pos.Y, 0f);
			}
		}

		public static bool GetMouseButton(int button) => Godot.Input.IsMouseButtonPressed((MouseButton)(button + 1));
		public static bool GetMouseButtonDown(int button) => false; // Would need event-based tracking
		public static bool GetMouseButtonUp(int button) => false;

		// ---- KeyCode mapping ----
		private static readonly Dictionary<KeyCode, Key> _keyMap = BuildKeyMap();

		private static Dictionary<KeyCode, Key> BuildKeyMap()
		{
			var map = new Dictionary<KeyCode, Key>();
			map[KeyCode.None] = Key.None;
			map[KeyCode.Space] = Key.Space;
			map[KeyCode.Return] = Key.Enter;
			map[KeyCode.Escape] = Key.Escape;
			map[KeyCode.Backspace] = Key.Backspace;
			map[KeyCode.Tab] = Key.Tab;
			map[KeyCode.Delete] = Key.Delete;
			map[KeyCode.UpArrow] = Key.Up;
			map[KeyCode.DownArrow] = Key.Down;
			map[KeyCode.LeftArrow] = Key.Left;
			map[KeyCode.RightArrow] = Key.Right;
			map[KeyCode.LeftShift] = Key.Shift;
			map[KeyCode.RightShift] = Key.Shift;
			map[KeyCode.LeftControl] = Key.Ctrl;
			map[KeyCode.RightControl] = Key.Ctrl;
			map[KeyCode.LeftAlt] = Key.Alt;
			map[KeyCode.RightAlt] = Key.Alt;

			// Alpha keys
			for (int i = 0; i <= 9; i++)
				map[(KeyCode)((int)KeyCode.Alpha0 + i)] = (Key)((int)Key.Key0 + i);

			// Letters
			for (int i = 0; i < 26; i++)
				map[(KeyCode)((int)KeyCode.A + i)] = (Key)((int)Key.A + i);

			// Function keys
			for (int i = 0; i < 12; i++)
				map[(KeyCode)((int)KeyCode.F1 + i)] = (Key)((int)Key.F1 + i);

			return map;
		}

		private static Key ToGodotKey(KeyCode key)
		{
			return _keyMap.TryGetValue(key, out var godotKey) ? godotKey : Key.None;
		}

		// ---- Key input ----
		public static bool GetKey(KeyCode key)
		{
			var gk = ToGodotKey(key);
			return gk != Key.None && Godot.Input.IsKeyPressed(gk);
		}

		public static bool GetKeyDown(KeyCode key)
		{
			// Godot doesn't have a direct frame-based key-down check outside _Input.
			// This returns pressed state; for accurate down detection, use _Input in MonoBehaviour.
			return GetKey(key);
		}

		public static bool GetKeyUp(KeyCode key)
		{
			return false; // Requires event-based tracking
		}

		public static bool GetKey(string name) => GetKey(NameToKeyCode(name));
		public static bool GetKeyDown(string name) => GetKeyDown(NameToKeyCode(name));
		public static bool GetKeyUp(string name) => GetKeyUp(NameToKeyCode(name));

		// ---- Axis ----
		public static float GetAxis(string axisName)
		{
			switch (axisName)
			{
				case "Horizontal":
					float h = 0f;
					if (Godot.Input.IsKeyPressed(Key.D) || Godot.Input.IsKeyPressed(Key.Right)) h += 1f;
					if (Godot.Input.IsKeyPressed(Key.A) || Godot.Input.IsKeyPressed(Key.Left))  h -= 1f;
					return h;
				case "Vertical":
					float v = 0f;
					if (Godot.Input.IsKeyPressed(Key.W) || Godot.Input.IsKeyPressed(Key.Up))   v += 1f;
					if (Godot.Input.IsKeyPressed(Key.S) || Godot.Input.IsKeyPressed(Key.Down)) v -= 1f;
					return v;
				case "Mouse X":
				case "Mouse Y":
					return 0f; // Would need per-frame delta tracking
				default:
					return 0f;
			}
		}

		public static float GetAxisRaw(string axisName) => GetAxis(axisName);

		public static bool GetButton(string buttonName) => false;
		public static bool GetButtonDown(string buttonName) => false;
		public static bool GetButtonUp(string buttonName) => false;

		// ---- Touch ----
		public static int touchCount => 0;
		public static bool touchSupported => false;
		public static Touch GetTouch(int index) => default;

		// ---- Misc ----
		public static bool anyKey => Godot.Input.IsAnythingPressed();
		public static bool anyKeyDown => false;
		public static string inputString => "";
		public static bool simulateMouseWithTouches { get; set; } = true;
		public static bool mousePresent => true;
		public static Vector2 mouseScrollDelta => Vector2.zero;

		private static KeyCode NameToKeyCode(string name)
		{
			if (Enum.TryParse<KeyCode>(name, true, out var kc)) return kc;
			return name.ToLower() switch
			{
				"space" => KeyCode.Space,
				"return" or "enter" => KeyCode.Return,
				"escape" => KeyCode.Escape,
				"up" => KeyCode.UpArrow,
				"down" => KeyCode.DownArrow,
				"left" => KeyCode.LeftArrow,
				"right" => KeyCode.RightArrow,
				_ => KeyCode.None
			};
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Mesh.cs)UNITYPATH", R"UNITYSRC(using System;
using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Represents a mesh asset for procedural or loaded geometry.
	/// Wraps Godot's ArrayMesh.
	/// </summary>
	public class Mesh : Object
	{
		private ArrayMesh _godot = new();
		private Godot.Collections.Array _meshArrays = new();
		private Godot.Mesh? _godotMesh;
		private bool _valid = false;

		public int[] triangles
		{
			set => _meshArrays[(int)Godot.Mesh.ArrayType.Index] = value;
			get => (int[])_meshArrays[(int)Godot.Mesh.ArrayType.Index];
		}

		public Vector3[] vertices
		{
			set => _meshArrays[(int)Godot.Mesh.ArrayType.Vertex] = ToGodotVector3Array(value);
			get => FromGodotVector3Array((Godot.Vector3[])_meshArrays[(int)Godot.Mesh.ArrayType.Vertex]);
		}

		public Vector2[] uv
		{
			set => _meshArrays[(int)Godot.Mesh.ArrayType.TexUV] = ToGodotVector2Array(value);
			get => FromGodotVector2Array((Godot.Vector2[])_meshArrays[(int)Godot.Mesh.ArrayType.TexUV]);
		}

		public Vector3[] normals
		{
			set => _meshArrays[(int)Godot.Mesh.ArrayType.Normal] = ToGodotVector3Array(value);
			get => FromGodotVector3Array((Godot.Vector3[])_meshArrays[(int)Godot.Mesh.ArrayType.Normal]);
		}

		public Bounds bounds { get; set; } = new Bounds(Vector3.zero, Vector3.zero);

		public Color32[] colors32
		{
			set
			{
				if (value == null)
				{
					return;
				}
				var colors = new Godot.Color[value.Length];
				for (int i = 0; i < value.Length; i++)
				{
					Color32 c = value[i];
					colors[i] = new Godot.Color(c.r / 255f, c.g / 255f, c.b / 255f, c.a / 255f);
				}
				_meshArrays[(int)Godot.Mesh.ArrayType.Color] = colors;
			}
			get
			{
				var raw = (Godot.Color[])_meshArrays[(int)Godot.Mesh.ArrayType.Color];
				if (raw == null)
				{
					return Array.Empty<Color32>();
				}
				var result = new Color32[raw.Length];
				for (int i = 0; i < raw.Length; i++)
				{
					result[i] = new Color32((byte)(raw[i].R * 255f), (byte)(raw[i].G * 255f), (byte)(raw[i].B * 255f), (byte)(raw[i].A * 255f));
				}
				return result;
			}
		}

		public void SetUVs(int channel, Vector4[] uvs)
		{
			if (uvs == null)
			{
				return;
			}
			var result = new Godot.Vector2[uvs.Length];
			for (int i = 0; i < uvs.Length; i++)
			{
				result[i] = new Godot.Vector2(uvs[i].x, uvs[i].y);
			}
			_meshArrays[(int)Godot.Mesh.ArrayType.TexUV] = result;
		}

		public void SetUVs(int channel, Vector2[] uvs)
		{
			if (uvs == null)
			{
				return;
			}
			var result = new Godot.Vector2[uvs.Length];
			for (int i = 0; i < uvs.Length; i++)
			{
				result[i] = new Godot.Vector2(uvs[i].x, uvs[i].y);
			}
			_meshArrays[(int)Godot.Mesh.ArrayType.TexUV] = result;
		}

		public void SetUVs(int channel, global::TMPro.TMPUV0Array uvs)
		{
			if (uvs == null)
			{
				return;
			}
			SetUVs(channel, (Vector4[])uvs);
		}

		public Color[] colors
		{
			set
			{
				var colors = new Godot.Color[value.Length];
				for (int i = 0; i < value.Length; i++) colors[i] = value[i];
				_meshArrays[(int)Godot.Mesh.ArrayType.Color] = colors;
			}
			get
			{
				var raw = (Godot.Color[])_meshArrays[(int)Godot.Mesh.ArrayType.Color];
				if (raw == null) return System.Array.Empty<Color>();
				var result = new Color[raw.Length];
				for (int i = 0; i < raw.Length; i++) result[i] = raw[i];
				return result;
			}
		}

		public Mesh()
		{
			_godot = new ArrayMesh();
			_meshArrays = new Godot.Collections.Array();
			_meshArrays.Resize((int)Godot.Mesh.ArrayType.Max);
		}

		/// <summary>Called to set an externally-loaded Godot mesh (e.g. from Resources.Load).</summary>
		public void SetGodotMesh(Godot.Mesh? m)
		{
			if (m == null)
			{
				Debug.LogWarning("Mesh.SetGodotMesh: mesh was null, ignoring.");
				return;
			}
			_godotMesh = m;
			_valid = true;
		}

		public Godot.Mesh GetGodotMesh()
		{
			if (!_valid)
			{
				_godot.AddSurfaceFromArrays(Godot.Mesh.PrimitiveType.Triangles, _meshArrays);
				_godotMesh = _godot;
				_valid = true;
			}
			return _godotMesh!;
		}

		public void CopyFrom(Mesh other)
		{
			if (other == null)
			{
				return;
			}
			vertices = other.vertices;
			normals = other.normals;
			uv = other.uv;
			triangles = other.triangles;
			bounds = other.bounds;
			_valid = false;
		}

		public void SetVertices(Vector3[] inVertices)
		{
			vertices = inVertices;
			_valid = false;
		}

		public void SetVertices(System.Collections.Generic.List<Vector3> inVertices)
		{
			vertices = inVertices != null ? inVertices.ToArray() : System.Array.Empty<Vector3>();
			_valid = false;
		}

		public void SetNormals(Vector3[] inNormals)
		{
			normals = inNormals;
			_valid = false;
		}

		public void SetNormals(System.Collections.Generic.List<Vector3> inNormals)
		{
			normals = inNormals != null ? inNormals.ToArray() : System.Array.Empty<Vector3>();
			_valid = false;
		}

		public void SetTriangles(int[] triangles, int submesh)
		{
			this.triangles = triangles;
			_valid = false;
		}

		public void SetTriangles(System.Collections.Generic.List<int> triangles, int submesh)
		{
			this.triangles = triangles != null ? triangles.ToArray() : System.Array.Empty<int>();
			_valid = false;
		}

		public void SetUVs(int channel, System.Collections.Generic.List<Vector2> uvs)
		{
			SetUVs(channel, uvs != null ? uvs.ToArray() : System.Array.Empty<Vector2>());
			_valid = false;
		}

		public void SetUVs(int channel, System.Collections.Generic.List<Vector4> uvs)
		{
			SetUVs(channel, uvs != null ? uvs.ToArray() : System.Array.Empty<Vector4>());
			_valid = false;
		}

		public void MarkDynamic() { }
		public void UploadMeshData(bool markNoLongerReadable) { }
		public void Optimize() { }

		public void RecalculateNormals()
		{
			// Godot 4 can generate normals via SurfaceTool
			Debug.LogWarning("Mesh.RecalculateNormals: not fully implemented.");
		}

		public void RecalculateBounds()
		{
			// Godot recomputes bounds automatically
		}

		public void Clear()
		{
			_godot = new ArrayMesh();
			_meshArrays = new Godot.Collections.Array();
			_meshArrays.Resize((int)Godot.Mesh.ArrayType.Max);
			_godotMesh = null;
			_valid = false;
		}

		private static Godot.Vector3[] ToGodotVector3Array(Vector3[] data)
		{
			var result = new Godot.Vector3[data.Length];
			for (int i = 0; i < data.Length; i++) result[i] = data[i];
			return result;
		}

		private static Vector3[] FromGodotVector3Array(Godot.Vector3[]? data)
		{
			if (data == null) return System.Array.Empty<Vector3>();
			var result = new Vector3[data.Length];
			for (int i = 0; i < data.Length; i++) result[i] = data[i];
			return result;
		}

		private static Godot.Vector2[] ToGodotVector2Array(Vector2[] data)
		{
			var result = new Godot.Vector2[data.Length];
			for (int i = 0; i < data.Length; i++) result[i] = data[i];
			return result;
		}

		private static Vector2[] FromGodotVector2Array(Godot.Vector2[]? data)
		{
			if (data == null) return System.Array.Empty<Vector2>();
			var result = new Vector2[data.Length];
			for (int i = 0; i < data.Length; i++) result[i] = data[i];
			return result;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(MonoBehaviour.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections;
using System.Collections.Generic;
using System.Reflection;
using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Base class for all Unity scripts, wrapping Godot's Node lifecycle.
	///
	/// Converted scripts attach this component directly to the Godot node that
	/// represents their GameObject, so the node itself is the transform owner.
	/// </summary>
	public partial class MonoBehaviour : Node, Behaviour
	{
		// ---- IComponent ----
		private bool _enabled = true;
		private GameObject? _gameObject;
		private readonly Dictionary<string, SceneTreeTimer> _invokeTimers = new();

		public bool enabled
		{
			get => _enabled;
			set
			{
				if (value != _enabled)
				{
					_enabled = value;
					if (_enabled) OnComponentEnable();
					else OnComponentDisable();
				}
			}
		}

		public GameObject gameObject => _gameObject ??= GameObject.ForNode(this)!;

		public Transform transform => gameObject.transform;

		public Renderer? renderer => _gameObject?.GetComponent<Renderer>();

		public string name
		{
			get => Name;
			set => Name = value;
		}

		public void InternalSetGameObject(GameObject go) => _gameObject = go;

		public virtual void OnComponentEnable() { _onEnable?.Invoke(); }
		public virtual void OnComponentDisable() { _onDisable?.Invoke(); }
		public virtual void Init()
		{
			// Compatibility wrapper components are logical components that
			// mirror existing Godot nodes; they must not be added to the scene
			// tree as extra child nodes.
			if (CompatTypes.IsCompatWrapper(GetType()))
			{
				return;
			}
			// Components created through GameObject.AddComponent are added as a
			// child of the wrapper node. Scripts attached by the importer are
			// already the node itself and must not be re-parented.
			if (this == _gameObject?.godot)
			{
				return;
			}
			if (GetParent() == null)
				gameObject.godot.CallDeferred(Node.MethodName.AddChild, this);
		}

		// ---- Lifecycle actions resolved via reflection ----
		private Action? _awake;
		private Action? _start;
		private Action? _onEnable;
		private Action? _update;
		private Action? _lateUpdate;
		private Action? _fixedUpdate;
		private Action? _onDisable;
		private Action? _onDestroy;
		private bool _started;

		// ---- Coroutine support ----
		private readonly List<IEnumerator> _coroutines = new();
		private double _localTime = 0.0;

		// ---- Godot lifecycle ----
		public override void _Ready()
		{
			base._Ready();

			InternalSetGameObject(GameObject.ForNode(this)!);
			UnityRuntime.ApplySerializedFields(this);

			// Bind lifecycle methods via reflection
			var type = GetType();
			var methods = type.GetMethods(
				BindingFlags.DeclaredOnly |
				BindingFlags.NonPublic |
				BindingFlags.Public |
				BindingFlags.Instance);

			foreach (var method in methods)
			{
				if (method.GetParameters().Length != 0) continue;
				if (method.ReturnType == typeof(IEnumerator)) continue;
				switch (method.Name)
				{
					case "Awake":     _awake     = (Action)Delegate.CreateDelegate(typeof(Action), this, method); break;
					case "Start":     _start     = (Action)Delegate.CreateDelegate(typeof(Action), this, method); break;
					case "OnEnable":  _onEnable  = (Action)Delegate.CreateDelegate(typeof(Action), this, method); break;
					case "Update":    _update    = (Action)Delegate.CreateDelegate(typeof(Action), this, method); break;
					case "LateUpdate":_lateUpdate= (Action)Delegate.CreateDelegate(typeof(Action), this, method); break;
					case "FixedUpdate":_fixedUpdate=(Action)Delegate.CreateDelegate(typeof(Action), this, method); break;
					case "OnDisable": _onDisable = (Action)Delegate.CreateDelegate(typeof(Action), this, method); break;
					case "OnDestroy": _onDestroy = (Action)Delegate.CreateDelegate(typeof(Action), this, method); break;
				}
			}

			_awake?.Invoke();
			if (_enabled)
			{
				_onEnable?.Invoke();
			}
			if (_start != null)
			{
				_started = true;
				_start.Invoke();
			}
		}

		public override void _Process(double delta)
		{
			base._Process(delta);
			if (!_enabled) return;

			Time.deltaTime = (float)delta;
			_localTime += delta;
			Time.time = (float)_localTime;

			if (!_started && _start != null)
			{
				_started = true;
				try { _start.Invoke(); }
				catch (Exception e) { Debug.LogError($"Start error: {e}"); }
			}

			_update?.Invoke();
			_lateUpdate?.Invoke();

			// Advance coroutines
			for (int i = _coroutines.Count - 1; i >= 0; i--)
			{
				try
				{
					if (!_coroutines[i].MoveNext())
						_coroutines.RemoveAt(i);
				}
				catch (Exception e)
				{
					Debug.LogError($"Coroutine error: {e.Message}\n{e.StackTrace}");
					_coroutines.RemoveAt(i);
				}
			}
		}

		public override void _PhysicsProcess(double delta)
		{
			base._PhysicsProcess(delta);
			if (!_enabled) return;
			Time.fixedDeltaTime = (float)delta;
			_fixedUpdate?.Invoke();
		}

		public override void _ExitTree()
		{
			if (_enabled)
			{
				_onDisable?.Invoke();
			}
			_onDestroy?.Invoke();
			base._ExitTree();
		}

		// ---- Unity API ----
		public static implicit operator bool(MonoBehaviour? behaviour)
		{
			return behaviour != null && GodotObject.IsInstanceValid(behaviour);
		}

		public static bool operator !(MonoBehaviour? behaviour)
		{
			return behaviour == null || !GodotObject.IsInstanceValid(behaviour);
		}

		public Coroutine StartCoroutine(IEnumerator routine)
		{
			_coroutines.Add(routine);
			return new Coroutine(routine);
		}

		public Coroutine StartCoroutine(string methodName)
		{
			return StartCoroutine(methodName, null);
		}

		public Coroutine StartCoroutine(string methodName, object? value)
		{
			MethodInfo? method = GetType().GetMethod(
				methodName,
				BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic);
			if (method == null)
			{
				Debug.LogError($"MonoBehaviour.StartCoroutine: method '{methodName}' not found on {GetType().FullName}");
				return new Coroutine(EmptyRoutine());
			}
			object?[] args = method.GetParameters().Length > 0 ? new object?[] { value } : Array.Empty<object?>();
			object? result = method.Invoke(this, args);
			if (result is IEnumerator routine)
			{
				return StartCoroutine(routine);
			}
			return new Coroutine(EmptyRoutine());
		}

		private static IEnumerator EmptyRoutine()
		{
			yield break;
		}

		public void StopCoroutine(Coroutine coroutine)
		{
			if (coroutine?.enumerator != null)
				_coroutines.Remove(coroutine.enumerator);
		}

		public void StopAllCoroutines() => _coroutines.Clear();

		public bool enabledInHierarchy => enabled && (gameObject?.activeInHierarchy ?? false);

		public bool isActiveAndEnabled => enabled && (gameObject?.activeInHierarchy ?? false);

		public int GetInstanceID() => (int)GetInstanceId();

		public string tag
		{
			get => gameObject.tag;
			set => gameObject.tag = value;
		}

		public static new void Destroy(object? obj, float t = 0f)
		{
			if (obj is Object unityObject)
			{
				Object.Destroy(unityObject, t);
			}
			else if (obj is Node node)
			{
				node.QueueFree();
			}
		}

		public static new void DestroyImmediate(object? obj)
		{
			if (obj is Object unityObject)
			{
				Object.DestroyImmediate(unityObject);
			}
			else if (obj is Node node)
			{
				node.Free();
			}
		}

		public static void DontDestroyOnLoad(object? obj) { /* no-op */ }

		public static T Instantiate<T>(T original) where T : class
			=> UnityObjectOps.Instantiate(original);

		public static T Instantiate<T>(T original, Transform? parent) where T : class
			=> UnityObjectOps.Instantiate(original, parent);

		public static T Instantiate<T>(T original, Transform? parent, bool instantiateInWorldSpace) where T : class
			=> UnityObjectOps.Instantiate(original, parent, instantiateInWorldSpace);

		public static T Instantiate<T>(T original, Vector3 position, Quaternion rotation) where T : class
			=> UnityObjectOps.Instantiate(original, position, rotation);

)UNITYSRC"
R"UNITYSRC(		public static T Instantiate<T>(T original, Vector3 position, Quaternion rotation, Transform? parent) where T : class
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

		public static T FindObjectOfType<T>() => UnityObjectOps.FindObjectOfType<T>(false);
		public static T FindObjectOfType<T>(bool includeInactive) => UnityObjectOps.FindObjectOfType<T>(includeInactive);
		public static Object? FindObjectOfType(Type type) => UnityObjectOps.FindObjectOfType(type, false);
		public static Object? FindObjectOfType(Type type, bool includeInactive) => UnityObjectOps.FindObjectOfType(type, includeInactive);
		public static T FindAnyObjectByType<T>() => UnityObjectOps.FindAnyObjectByType<T>();
		public static T FindAnyObjectByType<T>(FindObjectsInactive inactive) => UnityObjectOps.FindAnyObjectByType<T>(inactive);
		public static Object? FindAnyObjectByType(Type type) => UnityObjectOps.FindAnyObjectByType(type, FindObjectsInactive.Exclude);
		public static Object? FindAnyObjectByType(Type type, FindObjectsInactive inactive) => UnityObjectOps.FindAnyObjectByType(type, inactive);
		public static T FindFirstObjectByType<T>() => UnityObjectOps.FindFirstObjectByType<T>();
		public static T FindFirstObjectByType<T>(FindObjectsInactive inactive) => UnityObjectOps.FindFirstObjectByType<T>(inactive);
		public static Object? FindFirstObjectByType(Type type) => UnityObjectOps.FindFirstObjectByType(type, FindObjectsInactive.Exclude);
		public static Object? FindFirstObjectByType(Type type, FindObjectsInactive inactive) => UnityObjectOps.FindFirstObjectByType(type, inactive);
		public static T[] FindObjectsOfType<T>() => UnityObjectOps.FindObjectsOfType<T>(false);
		public static T[] FindObjectsOfType<T>(bool includeInactive) => UnityObjectOps.FindObjectsOfType<T>(includeInactive);
		public static Object[] FindObjectsOfType(Type type) => UnityObjectOps.FindObjectsOfType(type, false);
		public static Object[] FindObjectsOfType(Type type, bool includeInactive) => UnityObjectOps.FindObjectsOfType(type, includeInactive);
		public static T[] FindObjectsByType<T>() => UnityObjectOps.FindObjectsByType<T>();
		public static T[] FindObjectsByType<T>(FindObjectsSortMode sortMode) => UnityObjectOps.FindObjectsByType<T>(sortMode);
		public static T[] FindObjectsByType<T>(FindObjectsInactive inactive, FindObjectsSortMode sortMode) => UnityObjectOps.FindObjectsByType<T>(inactive, sortMode);
		public static Object[] FindObjectsByType(Type type, FindObjectsSortMode sortMode) => UnityObjectOps.FindObjectsByType(type, sortMode);
		public static Object[] FindObjectsByType(Type type, FindObjectsInactive inactive, FindObjectsSortMode sortMode) => UnityObjectOps.FindObjectsByType(type, inactive, sortMode);

		public new T? GetComponent<T>() where T : class
			=> gameObject?.GetComponent<T>();

		public Component? GetComponent(Type type)
			=> gameObject?.GetComponent(type);

		public new bool TryGetComponent<T>(out T component) where T : class
		{
			if (gameObject != null)
			{
				return gameObject.TryGetComponent(out component);
			}
			component = null!;
			return false;
		}

		public new T[] GetComponents<T>() where T : class
			=> gameObject?.GetComponents<T>() ?? Array.Empty<T>();

		public new T? GetComponentInChildren<T>() where T : class
			=> gameObject?.GetComponentInChildren<T>();

		public new T? GetComponentInChildren<T>(bool includeInactive) where T : class
			=> gameObject?.GetComponentInChildren<T>(includeInactive);

		public new T[] GetComponentsInChildren<T>() where T : class
			=> gameObject?.GetComponentsInChildren<T>() ?? Array.Empty<T>();

		public new T[] GetComponentsInChildren<T>(bool includeInactive) where T : class
			=> gameObject?.GetComponentsInChildren<T>(includeInactive) ?? Array.Empty<T>();

		public new T? GetComponentInParent<T>() where T : class
			=> gameObject?.GetComponentInParent<T>();

		public new T[] GetComponentsInParent<T>() where T : class
			=> gameObject?.GetComponentsInParent<T>() ?? Array.Empty<T>();

		public bool CompareTag(string tag) => tag == this.tag || IsInGroup(tag);

		public void Invoke(string methodName, float time)
		{
			var method = GetType().GetMethod(methodName,
				BindingFlags.DeclaredOnly | BindingFlags.NonPublic | BindingFlags.Public | BindingFlags.Instance);
			if (method == null)
			{
				Debug.LogError($"MonoBehaviour.Invoke: method '{methodName}' not found on {GetType().FullName}");
				return;
			}
			var tree = GetTree();
			if (tree == null) return;
			var timer = tree.CreateTimer(time);
			_invokeTimers[methodName] = timer;
			timer.Timeout += () =>
			{
				_invokeTimers.Remove(methodName);
				method.Invoke(this, null);
			};
		}

		public void InvokeRepeating(string methodName, float time, float repeatRate)
		{
			var method = GetType().GetMethod(methodName,
				BindingFlags.DeclaredOnly | BindingFlags.NonPublic | BindingFlags.Public | BindingFlags.Instance);
			if (method == null)
			{
				Debug.LogError($"MonoBehaviour.InvokeRepeating: method '{methodName}' not found on {GetType().FullName}");
				return;
			}
			InvokeRepeatingInternal(method, methodName, time, repeatRate);
		}

		private async void InvokeRepeatingInternal(MethodInfo method, string methodName, float initialDelay, float repeatRate)
		{
			var tree = GetTree();
			if (tree == null) return;
			var timer = tree.CreateTimer(initialDelay);
			_invokeTimers[methodName] = timer;
			await ToSignal(timer, SceneTreeTimer.SignalName.Timeout);

			while (IsInsideTree() && _invokeTimers.ContainsKey(methodName))
			{
				method.Invoke(this, null);
				timer = GetTree()?.CreateTimer(repeatRate)!;
				if (timer == null) break;
				_invokeTimers[methodName] = timer;
				await ToSignal(timer, SceneTreeTimer.SignalName.Timeout);
			}
		}

		public bool IsInvoking(string methodName) => _invokeTimers.ContainsKey(methodName);
		public bool IsInvoking() => _invokeTimers.Count > 0;

		public void CancelInvoke(string methodName)
		{
			_invokeTimers.Remove(methodName);
		}

		public void CancelInvoke()
		{
			_invokeTimers.Clear();
		}

		public void SendMessage(string methodName, object? value = null) { }
		public void SendMessageUpwards(string methodName, object? value = null) { }
		public void BroadcastMessage(string methodName, object? value = null) { }

		public static void print(object? message) => Debug.Log(message);
	}

	/// <summary>
	/// Helper to map Node instances to UnityEngine GameObjects.
	/// </summary>
	internal static class UGGameObjectHelper
	{
		public static GameObject GetOrCreate(Node node)
		{
			return GameObject.ForNode(node)!;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(MonoBehaviourController.cs)UNITYPATH", R"UNITYSRC(using Godot;
using System.Reflection;
using System.Collections;
using System.Collections.Generic;

namespace UnityEngine
{
	/// <summary>
	/// Legacy controller kept for backward compatibility.
	/// New code should use MonoBehaviour directly (which implements Node lifecycle).
	/// </summary>
	public class MonoBehaviourController
	{
		Node referencedNode;

		public List<IEnumerator> coroutines = new List<IEnumerator>();
		bool startCalled;

		public GameObject? gameObject { get; private set; }
		public Transform? transform { get; private set; }

		public string name
		{
			get => referencedNode.Name;
			set => referencedNode.Name = value;
		}

		MethodInfo? awakeMethod;
		MethodInfo? startMethod;
		MethodInfo? startMethodCR;
		MethodInfo? updateMethod;
		MethodInfo? fixedUpdateMethod;
		MethodInfo? onEnabledMethod;
		MethodInfo? onDisabledMethod;

		const BindingFlags bindingFlags = BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic;

		VisibilityHandler visibilityHandler;
		bool prevVisibility;


		public MonoBehaviourController(Node node)
		{
			referencedNode = node;
			visibilityHandler = new VisibilityHandler();
		}


		MethodInfo? FindMethod(string methodName, System.Type returnType, System.Type? type = null)
		{
			type = type == null ? referencedNode.GetType() : type;
			MethodInfo? method = type.GetMethod(methodName, bindingFlags);

			if (method != null)
			{
				if (method.GetParameters().Length == 0 && method.ReturnType == returnType)
					return method;
			}

			return type == typeof(MonoBehaviour) || type.BaseType == null
				? null
				: FindMethod(methodName, returnType, type.BaseType);
		}


		public void Awake()
		{
			_SetupMonoBehaviour();
		}


		void _SetupMonoBehaviour()
		{
			InitMonoBehaviour();
			awakeMethod?.Invoke(referencedNode, null);
		}


		void InitMonoBehaviour()
		{
			if (referencedNode is Node3D node3D)
			{
				transform = new Transform();
				transform.InternalSetGameObject(new GameObject(null, node3D));
				gameObject = transform.gameObject;
				visibilityHandler = new SpatialVisibilityHandler(node3D);
			}
			else if (referencedNode is CanvasItem canvasItem)
			{
				visibilityHandler = new CanvasItemVisibilityHandler(canvasItem);
				gameObject = new GameObject();
			}
			else
			{
				visibilityHandler = new VisibilityHandler();
				gameObject = new GameObject();
			}

			awakeMethod      = FindMethod("Awake",    typeof(void));
			startMethod      = FindMethod("Start",    typeof(void));
			startMethodCR    = FindMethod("Start",    typeof(IEnumerator));
			updateMethod     = FindMethod("Update",   typeof(void));
			fixedUpdateMethod= FindMethod("FixedUpdate", typeof(void));
			onEnabledMethod  = FindMethod("OnEnable", typeof(void));
			onDisabledMethod = FindMethod("OnDisable", typeof(void));
		}


		public void Update()
		{
			try
			{
				if (!visibilityHandler.IsVisible) return;

				if (!startCalled)
				{
					startCalled = true;
					if (startMethod != null)
						startMethod.Invoke(referencedNode, null);
					else if (startMethodCR != null)
						StartCoroutine((IEnumerator)startMethodCR.Invoke(referencedNode, null)!);
				}

				updateMethod?.Invoke(referencedNode, null);

				for (int i = 0; i < coroutines.Count; i++)
				{
					CustomYieldInstruction? yielder = coroutines[i].Current as CustomYieldInstruction;
					bool yielded = yielder != null && yielder.MoveNext();
					if (!yielded && !coroutines[i].MoveNext())
					{
						coroutines.RemoveAt(i);
						i--;
					}
				}
			}
			catch (System.Exception e)
			{
				Debug.LogError(e.Message + "\n\n" + e.StackTrace);
			}
		}


		public void FixedUpdate()
		{
			fixedUpdateMethod?.Invoke(referencedNode, null);
		}


		public Coroutine StartCoroutine(IEnumerator routine)
		{
			coroutines.Add(routine);
			return new Coroutine(routine);
		}


		public static void Destroy(MonoBehaviour node)
		{
			node.QueueFree();
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Object.cs)UNITYPATH", R"UNITYSRC(using System;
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
)UNITYSRC" },
	{ R"UNITYPATH(RenderSettings.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public enum FogMode
	{
		Linear = 1,
		Exponential = 2,
		ExponentialSquared = 3
	}

	/// <summary>
	/// Global rendering settings. State is mirrored in managed fields and
	/// applied to a Godot WorldEnvironment when one exists.
	/// </summary>
	public static class RenderSettings
	{
		public static UnityEngine.Rendering.AmbientMode ambientMode { get; set; } = UnityEngine.Rendering.AmbientMode.Skybox;
		public static Color ambientLight { get; set; } = new Color(0.212f, 0.227f, 0.259f, 1f);
		public static Color ambientSkyColor { get; set; } = new Color(0.5f, 0.5f, 0.5f, 1f);
		public static Color ambientEquatorColor { get; set; } = new Color(0.5f, 0.5f, 0.5f, 1f);
		public static Color ambientGroundColor { get; set; } = new Color(0.5f, 0.5f, 0.5f, 1f);
		public static float ambientIntensity { get; set; } = 1f;
		public static float ambientProbeIntensity { get; set; } = 1f;
		public static float reflectionIntensity { get; set; } = 1f;
		public static int reflectionBounces { get; set; } = 1;
		public static UnityEngine.Rendering.DefaultReflectionMode defaultReflectionMode { get; set; } = UnityEngine.Rendering.DefaultReflectionMode.Skybox;
		public static int defaultReflectionResolution { get; set; } = 128;
		public static Texture? customReflection { get; set; }
		public static Material? skybox { get; set; }
		public static Light? sun { get; set; }
		public static Color subtractiveShadowColor { get; set; } = Color.black;
		public static bool fog { get; set; }
		public static Color fogColor { get; set; } = new Color(0.5f, 0.5f, 0.5f, 1f);
		public static FogMode fogMode { get; set; } = FogMode.ExponentialSquared;
		public static float fogDensity { get; set; } = 0.01f;
		public static float fogStartDistance { get; set; } = 0f;
		public static float fogEndDistance { get; set; } = 300f;
		public static float haloStrength { get; set; } = 0.5f;
		public static float flareStrength { get; set; } = 1f;
		public static float flareFadeSpeed { get; set; } = 3f;
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(ScriptableObject.cs)UNITYPATH", R"UNITYSRC(using Godot;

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
)UNITYSRC" },
	{ R"UNITYPATH(ThreadPriority.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public class ThreadPriority
	{
	}
})UNITYSRC" },
	{ R"UNITYPATH(Transform.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections;
using System.Collections.Generic;
using Godot;

namespace UnityEngine
{
	public class Transform : ComponentBase, IEnumerable<Transform>
	{
		private Transform? _parent;

		// ---- Coordinate conversion ----
		// The importer mirrors positions and rotations across the YZ plane
		// (Unity is left handed, Godot is right handed): position (x, y, z)
		// becomes (-x, y, z) and a rotation quaternion (x, y, z, w) becomes
		// (x, -y, -z, w). Both mappings are their own inverse.
		public static Godot.Vector3 ToGodotPosition(Vector3 p) => new Godot.Vector3(-p.x, p.y, p.z);
		public static Vector3 FromGodotPosition(Godot.Vector3 p) => new Vector3(-p.X, p.Y, p.Z);
		public static Godot.Vector3 ToGodotDirection(Vector3 p) => new Godot.Vector3(-p.x, p.y, p.z);
		public static Vector3 FromGodotDirection(Godot.Vector3 p) => new Vector3(-p.X, p.Y, p.Z);
		public static Godot.Quaternion ToGodotRotation(Quaternion q) => new Godot.Quaternion(q.x, -q.y, -q.z, q.w);
		public static Quaternion FromGodotRotation(Godot.Quaternion q) => new Quaternion(q.X, -q.Y, -q.Z, q.W);

		private Node Node => gameObject.godot;

		// ---- Position / Rotation / Scale ----
		public Vector3 localPosition
		{
			get
			{
				switch (Node)
				{
					case Node3D n3d:
						return FromGodotPosition(n3d.Position);
					case Node2D n2d:
						return new Vector3(n2d.Position.X, n2d.Position.Y, 0);
					case Control control:
						return new Vector3(control.Position.X, -control.Position.Y, 0);
					default:
						return Vector3.zero;
				}
			}
			set
			{
				switch (Node)
				{
					case Node3D n3d:
						n3d.Position = ToGodotPosition(value);
						break;
					case Node2D n2d:
						n2d.Position = new Godot.Vector2(value.x, value.y);
						break;
					case Control control:
						control.Position = new Godot.Vector2(value.x, -value.y);
						break;
				}
			}
		}

		public Quaternion localRotation
		{
			get
			{
				switch (Node)
				{
					case Node3D n3d:
						return FromGodotRotation(n3d.Quaternion);
					case Node2D n2d:
						return Quaternion.Euler(0, 0, -Mathf.Rad2Deg * n2d.Rotation);
					case Control control:
						return Quaternion.Euler(0, 0, -Mathf.Rad2Deg * control.Rotation);
					default:
						return Quaternion.identity;
				}
			}
			set
			{
				switch (Node)
				{
					case Node3D n3d:
						n3d.Quaternion = ToGodotRotation(value);
						break;
					case Node2D n2d:
						n2d.Rotation = -value.eulerAngles.z * Mathf.Deg2Rad;
						break;
					case Control control:
						control.Rotation = -value.eulerAngles.z * Mathf.Deg2Rad;
						break;
				}
			}
		}

		public Vector3 localEulerAngles
		{
			get => localRotation.eulerAngles;
			set => localRotation = Quaternion.Euler(value);
		}

		public Vector3 localScale
		{
			get
			{
				switch (Node)
				{
					case Node3D n3d:
						return (Vector3)n3d.Scale;
					case Node2D n2d:
						return new Vector3(n2d.Scale.X, n2d.Scale.Y, 1);
					case Control control:
						return new Vector3(control.Scale.X, control.Scale.Y, 1);
					default:
						return Vector3.one;
				}
			}
			set
			{
				switch (Node)
				{
					case Node3D n3d:
						n3d.Scale = value;
						break;
					case Node2D n2d:
						n2d.Scale = new Godot.Vector2(value.x, value.y);
						break;
					case Control control:
						control.Scale = new Godot.Vector2(value.x, value.y);
						break;
				}
			}
		}

		public Vector3 position
		{
			get
			{
				if (Node is Node3D n3d)
				{
					return FromGodotPosition(n3d.GlobalPosition);
				}
				return localPosition;
			}
			set
			{
				if (Node is Node3D n3d)
				{
					n3d.GlobalPosition = ToGodotPosition(value);
				}
				else
				{
					localPosition = value;
				}
			}
		}

		public Quaternion rotation
		{
			get
			{
				if (Node is Node3D n3d)
				{
					return FromGodotRotation(n3d.GlobalTransform.Basis.GetRotationQuaternion());
				}
				return localRotation;
			}
			set
			{
				if (Node is Node3D n3d)
				{
					var gt = n3d.GlobalTransform;
					Godot.Vector3 scale = gt.Basis.Scale;
					gt.Basis = new Basis(ToGodotRotation(value)) * Basis.FromScale(scale);
					n3d.GlobalTransform = gt;
				}
				else
				{
					localRotation = value;
				}
			}
		}

		public Vector3 eulerAngles
		{
			get => rotation.eulerAngles;
			set => rotation = Quaternion.Euler(value);
		}

		public void SetPositionAndRotation(Vector3 position, Quaternion rotation)
		{
			this.position = position;
			this.rotation = rotation;
		}

		public void SetLocalPositionAndRotation(Vector3 localPosition, Quaternion localRotation)
		{
			this.localPosition = localPosition;
			this.localRotation = localRotation;
		}

		public Vector3 lossyScale => Node is Node3D n3d ? (Vector3)n3d.GlobalTransform.Basis.Scale : localScale;

		public Matrix4x4 localToWorldMatrix => Matrix4x4.TRS(position, rotation, lossyScale);
		public Matrix4x4 worldToLocalMatrix => localToWorldMatrix.inverse;

		public int GetSiblingIndex() => Node.GetIndex();
		public void SetSiblingIndex(int index)
		{
			Node? parent = Node.GetParent();
			if (parent != null)
			{
				int clamped = Math.Clamp(index, 0, Math.Max(0, parent.GetChildCount() - 1));
				parent.MoveChild(Node, clamped);
			}
		}
		public void SetAsFirstSibling()
		{
			Node.GetParent()?.MoveChild(Node, 0);
		}
		public void SetAsLastSibling()
		{
			Node? parent = Node.GetParent();
			if (parent != null)
			{
				parent.MoveChild(Node, Math.Max(0, parent.GetChildCount() - 1));
			}
		}

		// ---- Direction Vectors ----
		public Vector3 forward
		{
			get
			{
				if (Node is Node3D n3d)
				{
					return FromGodotDirection(n3d.GlobalTransform.Basis.Z);
				}
				return rotation * Vector3.forward;
			}
			set => LookAt(position + value, Vector3.up);
		}

		public Vector3 right
		{
			get
			{
				if (Node is Node3D n3d)
				{
					return FromGodotDirection(n3d.GlobalTransform.Basis.X);
				}
				return rotation * Vector3.right;
			}
		}

		public Vector3 up
		{
			get
			{
				if (Node is Node3D n3d)
				{
					return FromGodotDirection(n3d.GlobalTransform.Basis.Y);
				}
				return rotation * Vector3.up;
			}
		}

		// ---- Hierarchy ----
		public Transform? parent
		{
			get
			{
				if (_parent != null)
				{
					return _parent;
				}
				Node? parentNode = Node.GetParent();
				if (parentNode is Node3D || parentNode is Node2D || parentNode is Control)
				{
					return GameObject.ForNode(parentNode)?.transform;
				}
				return null;
			}
			set => SetParent(value);
		}

		public Transform root
		{
			get
			{
				Transform current = this;
				while (current.parent != null)
				{
					current = current.parent;
				}
				return current;
			}
		}

		public int childCount => Node.GetChildCount();

		public void SetParent(Transform? newParent, bool worldPositionStays = true)
		{
			Godot.Vector3 globalPos = Node is Node3D self3d ? self3d.GlobalPosition : Godot.Vector3.Zero;
			Godot.Quaternion globalRot = Node is Node3D selfRot ? selfRot.GlobalTransform.Basis.GetRotationQuaternion() : Godot.Quaternion.Identity;

			Node? currentParent = Node.GetParent();
			if (currentParent != null)
			{
				currentParent.RemoveChild(Node);
			}

			if (newParent != null)
			{
				newParent.Node.AddChild(Node);
				if (worldPositionStays && Node is Node3D n3d)
				{
					n3d.GlobalPosition = globalPos;
					var gt = n3d.GlobalTransform;
					gt.Basis = new Basis(globalRot) * Basis.FromScale(gt.Basis.Scale);
					n3d.GlobalTransform = gt;
				}
			}

			_parent = newParent;
		}

		public Transform? GetChild(int index)
		{
			if (index < 0 || index >= Node.GetChildCount())
			{
				return null;
			}
			var child = Node.GetChild(index);
			return GameObject.ForNode(child)?.transform;
		}

		public bool IsChildOf(Transform parent) => parent.Node.IsAncestorOf(Node);

		public Transform? Find(string name)
		{
			var node = Node.FindChild(name, true, false);
			return node != null ? GameObject.ForNode(node)?.transform : null;
		}

		// ---- Rotation helpers ----
)UNITYSRC"
R"UNITYSRC(		public void Rotate(Vector3 eulerDegrees, Space relativeTo = Space.Self)
		{
			if (relativeTo == Space.Self)
			{
				localRotation = localRotation * Quaternion.Euler(eulerDegrees);
			}
			else
			{
				rotation = Quaternion.Euler(eulerDegrees) * rotation;
			}
		}

		public void Rotate(float xAngle, float yAngle, float zAngle, Space relativeTo = Space.Self)
			=> Rotate(new Vector3(xAngle, yAngle, zAngle), relativeTo);

		public void Rotate(Vector3 axis, float angle, Space relativeTo = Space.Self)
		{
			var q = Quaternion.AngleAxis(angle, axis);
			if (relativeTo == Space.Self)
			{
				localRotation = localRotation * q;
			}
			else
			{
				rotation = q * rotation;
			}
		}

		public void RotateAround(Vector3 point, Vector3 axis, float angle)
		{
			var q = Quaternion.AngleAxis(angle, axis);
			var diff = position - point;
			diff = q * diff;
			position = point + diff;
			Rotate(axis, angle, Space.World);
		}

		public void LookAt(Vector3 worldPosition, Vector3 worldUp = default)
		{
			if (worldUp == default)
			{
				worldUp = Vector3.up;
			}
			if (Node is Node3D n3d)
			{
				n3d.LookAt(ToGodotPosition(worldPosition), ToGodotDirection(worldUp), true);
			}
			else
			{
				rotation = Quaternion.LookRotation((worldPosition - position).normalized, worldUp);
			}
		}

		public void LookAt(Transform target, Vector3 worldUp = default)
			=> LookAt(target.position, worldUp);

		// ---- Translate ----
		public void Translate(Vector3 translation, Space relativeTo = Space.Self)
		{
			if (relativeTo == Space.Self)
			{
				position += rotation * translation;
			}
			else
			{
				position += translation;
			}
		}

		public void Translate(float x, float y, float z, Space relativeTo = Space.Self)
			=> Translate(new Vector3(x, y, z), relativeTo);

		// ---- Coordinate transforms ----
		public Vector3 TransformPoint(Vector3 point)
		{
			if (Node is Node3D n3d)
			{
				return FromGodotPosition(n3d.ToGlobal(ToGodotPosition(point)));
			}
			return position + rotation * Vector3.Scale(point, lossyScale);
		}

		public Vector3 InverseTransformPoint(Vector3 point)
		{
			if (Node is Node3D n3d)
			{
				return FromGodotPosition(n3d.ToLocal(ToGodotPosition(point)));
			}
			return Quaternion.Inverse(rotation) * (point - position);
		}

		public Vector3 TransformDirection(Vector3 direction) => rotation * direction;
		public Vector3 TransformDirection(float x, float y, float z) => TransformDirection(new Vector3(x, y, z));

		public Vector3 InverseTransformDirection(Vector3 direction) => Quaternion.Inverse(rotation) * direction;
		public Vector3 InverseTransformDirection(float x, float y, float z) => InverseTransformDirection(new Vector3(x, y, z));

		public Vector3 InverseTransformVector(Vector3 vector) => Quaternion.Inverse(rotation) * vector;
		public Vector3 InverseTransformVector(float x, float y, float z) => InverseTransformVector(new Vector3(x, y, z));
		public Vector3 TransformVector(Vector3 vector) => rotation * vector;

		// ---- IEnumerable ----
		public IEnumerator<Transform> GetEnumerator()
		{
			for (int i = 0; i < childCount; i++)
			{
				var c = GetChild(i);
				if (c != null)
				{
					yield return c;
				}
			}
		}

		IEnumerator IEnumerable.GetEnumerator() => GetEnumerator();
	}

	public enum Space { World, Self }
}
)UNITYSRC" },
	{ R"UNITYPATH(Attributes/AddComponentMenu.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>
	/// Add this component to the Component menu at a given path.
	/// </summary>
	[AttributeUsage(AttributeTargets.Class)]
	public sealed class AddComponentMenu : Attribute
	{
		public readonly string componentMenu;
		public readonly int componentOrder;

		public AddComponentMenu(string menuName)
		{
			componentMenu = menuName;
			componentOrder = 0;
		}

		public AddComponentMenu(string menuName, int order)
		{
			componentMenu = menuName;
			componentOrder = order;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Attributes/CommonAttributes.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>
	/// Use this attribute to specify a non-serialized field.
	/// </summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class NonSerializedAttribute : Attribute { }

	/// <summary>
	/// Use this attribute to specify a multiline text area for a string.
	/// </summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class MultilineAttribute : Attribute
	{
		public readonly int lines;
		public MultilineAttribute() { lines = 3; }
		public MultilineAttribute(int lines) { this.lines = lines; }
	}

	/// <summary>
	/// Attribute to make a string be edited with a height-flexible and scrollable text area.
	/// </summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class TextAreaAttribute : Attribute
	{
		public readonly int minLines;
		public readonly int maxLines;
		public TextAreaAttribute() { minLines = 3; maxLines = 3; }
		public TextAreaAttribute(int minLines, int maxLines) { this.minLines = minLines; this.maxLines = maxLines; }
	}

	/// <summary>
	/// Attribute for context menu items in the Inspector.
	/// </summary>
	[AttributeUsage(AttributeTargets.Method)]
	public sealed class ContextMenu : Attribute
	{
		public readonly string menuItem;
		public ContextMenu(string itemName) { menuItem = itemName; }
	}

	/// <summary>
	/// Use this attribute to add a context menu to a field in the Inspector.
	/// </summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class ContextMenuItemAttribute : Attribute
	{
		public readonly string name;
		public readonly string function;
		public ContextMenuItemAttribute(string name, string function) { this.name = name; this.function = function; }
	}

	/// <summary>
	/// Attribute to specify minimum value for a float or int property.
	/// </summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class MinAttribute : Attribute
	{
		public readonly float min;
		public MinAttribute(float min) { this.min = min; }
	}

	/// <summary>
	/// Attribute to define a field's color usage in the inspector.
	/// </summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class ColorUsageAttribute : Attribute
	{
		public readonly bool showAlpha;
		public readonly bool hdr;
		public ColorUsageAttribute(bool showAlpha) { this.showAlpha = showAlpha; this.hdr = false; }
		public ColorUsageAttribute(bool showAlpha, bool hdr) { this.showAlpha = showAlpha; this.hdr = hdr; }
	}

	/// <summary>
	/// Attribute to specify a gradient usage for a field.
	/// </summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class GradientUsageAttribute : Attribute
	{
		public readonly bool hdr;
		public GradientUsageAttribute(bool hdr = false) { this.hdr = hdr; }
	}
}

namespace UnityEngine
{
	/// <summary>Prevents the inspector from reordering elements in a list or array.</summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class NonReorderableAttribute : Attribute
	{
	}

	/// <summary>Overrides the display name of an enum value in the inspector.</summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class InspectorNameAttribute : Attribute
	{
		public string displayName { get; }

		public InspectorNameAttribute(string displayName)
		{
			this.displayName = displayName;
		}
	}

	/// <summary>Draws a field as a fixed-size array in the inspector.</summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class FixedBufferAttribute : Attribute
	{
		public Type elementType { get; }
		public int length { get; }

		public FixedBufferAttribute(Type elementType, int length)
		{
			this.elementType = elementType;
			this.length = length;
		}
	}
}

namespace UnityEngine.Scripting
{
	/// <summary>Preserves a type or member from managed code stripping.</summary>
	[AttributeUsage(AttributeTargets.All, Inherited = false)]
	public sealed class PreserveAttribute : Attribute
	{
		public bool AllMembers { get; set; }
		public bool Conditional { get; set; }
	}

	/// <summary>Marks code that is required by native code.</summary>
	[AttributeUsage(AttributeTargets.All, Inherited = false)]
	public sealed class AlwaysLinkAssemblyAttribute : Attribute
	{
	}
}

namespace UnityEngine
{
	/// <summary>
	/// Base class for attributes that customize how a serialized field is
	/// displayed in the Unity inspector. Converted scripts keep these
	/// attributes for reference even when Redot renders fields itself.
	/// </summary>
	[AttributeUsage(AttributeTargets.Field | AttributeTargets.Property, Inherited = true, AllowMultiple = true)]
	public abstract class PropertyAttribute : Attribute
	{
		public int order { get; set; }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Attributes/CommonUnityAttributes.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>Makes a script execute in edit mode as well as play mode.</summary>
	[AttributeUsage(AttributeTargets.Class, Inherited = false)]
	public sealed class ExecuteAlways : Attribute { }

	/// <summary>Makes a script execute in edit mode as well as play mode.</summary>
	[AttributeUsage(AttributeTargets.Class, Inherited = false)]
	public sealed class ExecuteInEditMode : Attribute { }

	/// <summary>Sets the script execution order for a MonoBehaviour.</summary>
	[AttributeUsage(AttributeTargets.Class, Inherited = false)]
	public sealed class DefaultExecutionOrder : Attribute
	{
		public int order { get; }

		public DefaultExecutionOrder(int order)
		{
			this.order = order;
		}
	}

	[AttributeUsage(AttributeTargets.Class)]
	public sealed class HelpURLAttribute : Attribute
	{
		public string URL { get; }

		public HelpURLAttribute(string url)
		{
			URL = url;
		}
	}

	[AttributeUsage(AttributeTargets.Class, Inherited = false)]
	public sealed class SelectionBaseAttribute : Attribute { }

	[AttributeUsage(AttributeTargets.Class, Inherited = false)]
	public sealed class PreferBinarySerialization : Attribute { }

	[AttributeUsage(AttributeTargets.Class, AllowMultiple = true)]
	public sealed class ImageEffectAllowedInSceneView : Attribute { }

	public enum RuntimeInitializeLoadType
	{
		AfterSceneLoad = 0,
		BeforeSceneLoad = 1,
		AfterAssembliesLoaded = 2,
		BeforeSplashScreen = 3,
		SubsystemRegistration = 4
	}

	[AttributeUsage(AttributeTargets.Method)]
	public sealed class RuntimeInitializeOnLoadMethodAttribute : Attribute
	{
		public RuntimeInitializeLoadType loadType { get; }

		public RuntimeInitializeOnLoadMethodAttribute() : this(RuntimeInitializeLoadType.AfterSceneLoad) { }

		public RuntimeInitializeOnLoadMethodAttribute(RuntimeInitializeLoadType loadType)
		{
			this.loadType = loadType;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Attributes/CreateAssetMenuAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>
	/// Mark a ScriptableObject-derived type to be automatically listed in the Assets/Create submenu.
	/// </summary>
	[AttributeUsage(AttributeTargets.Class)]
	public sealed class CreateAssetMenuAttribute : Attribute
	{
		public string menuName { get; set; } = "";
		public string fileName { get; set; } = "";
		public int order { get; set; } = 0;
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Attributes/DefaultValueAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine.Internal
{
	[AttributeUsage (AttributeTargets.GenericParameter | AttributeTargets.Parameter)]
	[Serializable]
	public class DefaultValueAttribute : Attribute
	{
		//
		// Fields
		//
		private object DefaultValue;

		//
		// Properties
		//
		public object Value {
			get {
				return this.DefaultValue;
			}
		}

		//
		// Constructors
		//
		public DefaultValueAttribute (string value)
		{
			this.DefaultValue = value;
		}

		//
		// Methods
		//
		public override bool Equals (object obj)
		{
			DefaultValueAttribute defaultValueAttribute = obj as DefaultValueAttribute;
			bool result;
			if (defaultValueAttribute == null) {
				result = false;
			} else if (this.DefaultValue == null) {
				result = (defaultValueAttribute.Value == null);
			} else {
				result = this.DefaultValue.Equals (defaultValueAttribute.Value);
			}
			return result;
		}

		public override int GetHashCode ()
		{
			int hashCode;
			if (this.DefaultValue == null) {
				hashCode = base.GetHashCode ();
			} else {
				hashCode = this.DefaultValue.GetHashCode ();
			}
			return hashCode;
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(Attributes/DisallowMultipleComponent.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>
	/// Prevents MonoBehaviour of the same type (or subtype) to be added more than once.
	/// </summary>
	[AttributeUsage(AttributeTargets.Class)]
	public sealed class DisallowMultipleComponent : Attribute { }
}
)UNITYSRC" },
	{ R"UNITYPATH(Attributes/ExcludeFromDocsAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine.Internal
{
	[Serializable]
	public class ExcludeFromDocsAttribute : Attribute
	{
	}
})UNITYSRC" },
	{ R"UNITYPATH(Attributes/FormerlySerializedAsAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine.Serialization
{
	/// <summary>
	/// Use this attribute to rename a field without losing its serialized value.
	/// </summary>
	[AttributeUsage(AttributeTargets.Field, AllowMultiple = true)]
	public sealed class FormerlySerializedAsAttribute : Attribute
	{
		public readonly string oldName;
		public FormerlySerializedAsAttribute(string oldName)
		{
			this.oldName = oldName;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Attributes/HeaderAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>
	/// Add a header above some fields in the Inspector.
	/// </summary>
	[AttributeUsage(AttributeTargets.Field, AllowMultiple = true)]
	public sealed class HeaderAttribute : Attribute
	{
		public readonly string header;
		public HeaderAttribute(string header) { this.header = header; }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Attributes/HideInInspector.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>
	/// Makes a variable not show up in the inspector but be serialized.
	/// </summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class HideInInspector : Attribute { }
}
)UNITYSRC" },
	{ R"UNITYPATH(Attributes/IL2CPPStructAlignmentAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	[AttributeUsage (AttributeTargets.Struct)]
	internal class IL2CPPStructAlignmentAttribute : Attribute
	{
		//
		// Fields
		//
		public int Align;

		//
		// Constructors
		//
		public IL2CPPStructAlignmentAttribute ()
		{
			this.Align = 1;
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(Attributes/MonoBehaviorAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	[AttributeUsage (AttributeTargets.Class)]
	public class UseAsMonoBehaviour : Attribute {}
})UNITYSRC" },
	{ R"UNITYPATH(Attributes/RangeAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>
	/// Attribute for editor sliders. Compatible with [Godot.Export(PropertyHint.Range, "min,max")].
	/// </summary>
	[AttributeUsage(AttributeTargets.Field | AttributeTargets.Property)]
	public sealed class RangeAttribute : Attribute
	{
		public readonly float min;
		public readonly float max;

		public RangeAttribute(float min, float max)
		{
			this.min = min;
			this.max = max;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Attributes/RequireComponent.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>
	/// Attribute that specifies a required component on the same GameObject.
	/// </summary>
	[AttributeUsage(AttributeTargets.Class, AllowMultiple = true)]
	public sealed class RequireComponent : Attribute
	{
		public readonly Type m_Type0;
		public readonly Type? m_Type1;
		public readonly Type? m_Type2;

		public RequireComponent(Type requiredComponent)
		{
			m_Type0 = requiredComponent;
		}

		public RequireComponent(Type requiredComponent, Type requiredComponent2)
		{
			m_Type0 = requiredComponent;
			m_Type1 = requiredComponent2;
		}

		public RequireComponent(Type requiredComponent, Type requiredComponent2, Type requiredComponent3)
		{
			m_Type0 = requiredComponent;
			m_Type1 = requiredComponent2;
			m_Type2 = requiredComponent3;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Attributes/SerializeField.cs)UNITYPATH", R"UNITYSRC(using System;
using UnityEngine.Scripting;

namespace UnityEngine
{
	[RequiredByNativeCode]
	public sealed class SerializeField : Attribute
	{
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Attributes/SpaceAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>
	/// Use this attribute to add some spacing in the Inspector.
	/// </summary>
	[AttributeUsage(AttributeTargets.Field, AllowMultiple = true)]
	public sealed class SpaceAttribute : Attribute
	{
		public readonly float height;
		public SpaceAttribute() { this.height = 8f; }
		public SpaceAttribute(float height) { this.height = height; }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Attributes/ThreadAndSerializationSafeAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	internal class ThreadAndSerializationSafeAttribute : Attribute
	{
	}
})UNITYSRC" },
	{ R"UNITYPATH(Attributes/TooltipAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>
	/// Specify a tooltip for a field in the Inspector window.
	/// </summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class TooltipAttribute : Attribute
	{
		public readonly string tooltip;
		public TooltipAttribute(string tooltip) { this.tooltip = tooltip; }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Attributes/WritableAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	[AttributeUsage (AttributeTargets.Parameter, AllowMultiple = false)]
	internal class WritableAttribute : Attribute
	{
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/Animator.cs)UNITYPATH", R"UNITYSRC(using System.Collections.Generic;
using Godot;
using System;
using UnityEngine;
using UnityEngine.Playables;

namespace UnityEngine
{
	public enum AnimatorUpdateMode
	{
		Normal = 0,
		AnimatePhysics = 1,
		UnscaledTime = 2
	}

	public enum AnimatorCullingMode
	{
		AlwaysAnimate = 0,
		CullUpdateTransforms = 1,
		CullCompletely = 2
	}

	public enum AnimatorRecorderMode
	{
		Offline = 0,
		Playback = 1,
		Record = 2
	}

	public struct AnimatorStateInfo
	{
		public int fullPathHash;
		public int nameHash;
		public int shortNameHash;
		public float normalizedTime;
		public float length;
		public float speed;
		public float speedMultiplier;
		public int tagHash;
		public bool loop;
		public bool isLooping => loop;
		public bool IsName(string name) => nameHash == Animator.StringToHash(name) || shortNameHash == Animator.StringToHash(name);
		public bool IsTag(string tag) => tagHash == Animator.StringToHash(tag);
	}

	public struct AnimatorTransitionInfo
	{
		public int fullPathHash;
		public int nameHash;
		public float normalizedTime;
		public bool anyState;
		public bool IsName(string name) => nameHash == Animator.StringToHash(name);
		public bool IsUserName(string name) => nameHash == Animator.StringToHash(name);
	}

	public struct AnimatorClipInfo
	{
		public AnimationClip? clip;
		public float weight;
	}

	public class RuntimeAnimatorController : Object
	{
		public AnimationClip[] animationClips { get; set; } = new AnimationClip[0];
	}

	public class AnimatorController : RuntimeAnimatorController
	{
		public AnimatorControllerLayer[] layers { get; set; } = new AnimatorControllerLayer[0];
		public AnimatorControllerParameter[] parameters { get; set; } = new AnimatorControllerParameter[0];
	}

	public class AnimatorControllerLayer
	{
		public string name = "";
		public float defaultWeight = 1f;
		public AnimatorStateMachine stateMachine = new AnimatorStateMachine();
	}

	public class AnimatorStateMachine
	{
		public string name = "";
		public AnimatorState[] states = new AnimatorState[0];
	}

	public class AnimatorState
	{
		public string name = "";
		public Motion? motion;
	}

	public class Motion : Object { }
	public class AnimationClip : Motion
	{
		public float length { get; set; }
		public float frameRate { get; set; } = 30f;
		public bool legacy { get; set; }
		public bool isLooping { get; set; }
		public Bounds localBounds { get; set; } = new Bounds(Vector3.zero, Vector3.one);
		public WrapMode wrapMode { get; set; } = WrapMode.Default;
	}

	public class Avatar : Object
	{
		public bool isValid { get; set; } = true;
		public bool isHuman { get; set; } = false;
		public float humanScale { get; set; } = 1f;
	}

	public class AvatarMask : Object
	{
		public int transformCount { get; set; }
	}

	public class AnimatorOverrideController : RuntimeAnimatorController
	{
		private readonly Dictionary<string, AnimationClip> _overrides = new Dictionary<string, AnimationClip>();
		public RuntimeAnimatorController? runtimeAnimatorController { get; set; }
		public AnimationClip this[string name]
		{
			get => _overrides.TryGetValue(name, out var clip) ? clip : new AnimationClip();
			set => _overrides[name] = value;
		}
		public void GetOverrides(List<KeyValuePair<AnimationClip, AnimationClip>> overrides)
		{
			overrides.Clear();
			foreach (var entry in _overrides)
			{
				overrides.Add(new KeyValuePair<AnimationClip, AnimationClip>(new AnimationClip { name = entry.Key }, entry.Value));
			}
		}
		public void ApplyOverrides(IList<KeyValuePair<AnimationClip, AnimationClip>> overrides) { }
	}

	public class AnimatorControllerParameter
	{
		public string name = "";
		public AnimatorControllerParameterType type = AnimatorControllerParameterType.Float;
		public float defaultFloat = 0f;
		public int defaultInt = 0;
		public bool defaultBool = false;
		public int nameHash => Animator.StringToHash(name);
		public int defaultHash => nameHash;
	}

	public enum AnimatorControllerParameterType
	{
		Float = 1,
		Int = 3,
		Bool = 4,
		Trigger = 9
	}

	public enum HumanBodyBones
	{
		Hips = 0,
		LeftUpperLeg = 1,
		RightUpperLeg = 2,
		LeftLowerLeg = 3,
		RightLowerLeg = 4,
		LeftFoot = 5,
		RightFoot = 6,
		Spine = 7,
		Chest = 8,
		Neck = 9,
		Head = 10,
		LeftShoulder = 11,
		RightShoulder = 12,
		LeftUpperArm = 13,
		RightUpperArm = 14,
		LeftLowerArm = 15,
		RightLowerArm = 16,
		LeftHand = 17,
		RightHand = 18,
		LeftToes = 19,
		RightToes = 20,
		LeftEye = 21,
		RightEye = 22,
		Jaw = 23,
		UpperChest = 54,
		LastBone = 55
	}

	public enum AvatarIKGoal
	{
		LeftFoot = 0,
		RightFoot = 1,
		LeftHand = 2,
		RightHand = 3
	}

	public enum AvatarIKHint
	{
		LeftKnee = 0,
		RightKnee = 1,
		LeftElbow = 2,
		RightElbow = 3
	}

	public class Animator : ComponentBase
	{
		private readonly Dictionary<int, float> _floats = new Dictionary<int, float>();
		private readonly Dictionary<int, int> _integers = new Dictionary<int, int>();
		private readonly Dictionary<int, bool> _bools = new Dictionary<int, bool>();
		private readonly Dictionary<int, bool> _triggers = new Dictionary<int, bool>();
		private Godot.AnimationPlayer? GodotPlayer => gameObject?.godot.GetNodeOrNull<Godot.AnimationPlayer>("AnimationPlayer");

		public float speed { get; set; } = 1f;
		public AnimatorUpdateMode updateMode { get; set; } = AnimatorUpdateMode.Normal;
		public AnimatorCullingMode cullingMode { get; set; } = AnimatorCullingMode.AlwaysAnimate;
		public bool applyRootMotion { get; set; } = true;
		public RuntimeAnimatorController? runtimeAnimatorController { get; set; }
		public Avatar? avatar { get; set; }
		public bool isInitialized => true;
		public bool isHuman => false;
		public bool hasRootMotion => false;
		public Vector3 deltaPosition => Vector3.zero;
		public Quaternion deltaRotation => Quaternion.identity;
		public Vector3 velocity => Vector3.zero;
		public Vector3 angularVelocity => Vector3.zero;
		public Vector3 rootPosition => transform.position;
		public Quaternion rootRotation => transform.rotation;
		public int layerCount => 1;
		public float speedMultiplier => 1f;
		public AnimatorRecorderMode recorderMode => AnimatorRecorderMode.Offline;

		public static int StringToHash(string name) => name != null ? name.GetHashCode() : 0;

		public void SetBool(string name, bool value) => _bools[StringToHash(name)] = value;
		public void SetBool(int id, bool value) => _bools[id] = value;
		public bool GetBool(string name) => _bools.TryGetValue(StringToHash(name), out var v) && v;
		public bool GetBool(int id) => _bools.TryGetValue(id, out var v) && v;

		public void SetFloat(string name, float value) => _floats[StringToHash(name)] = value;
		public void SetFloat(int id, float value) => _floats[id] = value;
		public void SetFloat(string name, float value, float dampTime, float deltaTime) => SetFloat(name, value);
		public void SetFloat(int id, float value, float dampTime, float deltaTime) => SetFloat(id, value);
		public float GetFloat(string name) => _floats.TryGetValue(StringToHash(name), out var v) ? v : 0f;
		public float GetFloat(int id) => _floats.TryGetValue(id, out var v) ? v : 0f;

		public void SetInteger(string name, int value) => _integers[StringToHash(name)] = value;
		public void SetInteger(int id, int value) => _integers[id] = value;
		public int GetInteger(string name) => _integers.TryGetValue(StringToHash(name), out var v) ? v : 0;
		public int GetInteger(int id) => _integers.TryGetValue(id, out var v) ? v : 0;

		public void SetTrigger(string name) => SetTrigger(StringToHash(name));
		public void SetTrigger(int id) => _triggers[id] = true;
		public void ResetTrigger(string name) => ResetTrigger(StringToHash(name));
		public void ResetTrigger(int id) => _triggers[id] = false;

		public void Play(string stateName, int layer = -1, float normalizedTime = float.NegativeInfinity)
		{
			GodotPlayer?.Play(stateName);
		}

		public void Play(int stateNameHash, int layer = -1, float normalizedTime = float.NegativeInfinity)
		{
			Play(stateNameHash.ToString(), layer, normalizedTime);
)UNITYSRC"
R"UNITYSRC(		}

		public void PlayInFixedTime(string stateName, int layer = -1, float fixedTime = float.NegativeInfinity)
		{
			GodotPlayer?.Play(stateName);
		}

		public void CrossFade(string stateName, float normalizedTransitionDuration, int layer = -1, float normalizedTimeOffset = float.NegativeInfinity, float normalizedTransitionTime = 0f)
		{
			GodotPlayer?.Play(stateName);
		}

		public void CrossFadeInFixedTime(string stateName, float fixedTransitionDuration, int layer = -1, float fixedTimeOffset = 0f, float normalizedTransitionTime = 0f)
		{
			GodotPlayer?.Play(stateName);
		}

		public void CrossFade(string stateName, float normalizedTransitionDuration) => CrossFade(stateName, normalizedTransitionDuration, -1);
		public void CrossFadeInFixedTime(string stateName, float fixedTransitionDuration) => CrossFadeInFixedTime(stateName, fixedTransitionDuration, -1);

		public void Rebind() { }
		public void Update(float deltaTime) { }
		public void Rebind(bool always) { }

		public bool HasState(int layerIndex, int stateID) => false;

		public AnimatorStateInfo GetCurrentAnimatorStateInfo(int layerIndex)
		{
			AnimatorStateInfo info = default;
			GodotPlayer?.GetCurrentAnimation();
			return info;
		}

		public AnimatorStateInfo GetNextAnimatorStateInfo(int layerIndex) => default;
		public bool IsInTransition(int layerIndex) => false;
		public AnimatorTransitionInfo GetAnimatorTransitionInfo(int layerIndex) => default;
		public AnimatorClipInfo[] GetCurrentAnimatorClipInfo(int layerIndex) => new AnimatorClipInfo[0];
		public AnimatorClipInfo[] GetNextAnimatorClipInfo(int layerIndex) => new AnimatorClipInfo[0];
		public void GetCurrentAnimatorClipInfo(int layerIndex, List<AnimatorClipInfo> clips) => clips.Clear();
		public void GetNextAnimatorClipInfo(int layerIndex, List<AnimatorClipInfo> clips) => clips.Clear();
		public int GetCurrentAnimatorClipInfoCount(int layerIndex) => 0;
		public int GetNextAnimatorClipInfoCount(int layerIndex) => 0;

		public AnimatorControllerParameter[] parameters
		{
			get => runtimeAnimatorController is AnimatorController controller && controller.parameters != null
				? controller.parameters
				: System.Array.Empty<AnimatorControllerParameter>();
		}

		public Transform? GetBoneTransform(HumanBodyBones humanBoneId)
		{
			if (humanBoneId == HumanBodyBones.LastBone)
			{
				return null;
			}
			string boneName = humanBoneId.ToString();
			Transform? root = transform;
			return FindBoneRecursive(root, boneName);
		}

		private static Transform? FindBoneRecursive(Transform? current, string boneName)
		{
			if (current == null)
			{
				return null;
			}
			if (string.Equals(current.name, boneName, System.StringComparison.OrdinalIgnoreCase))
			{
				return current;
			}
			int childCount = current.childCount;
			for (int i = 0; i < childCount; i++)
			{
				Transform? child = current.GetChild(i);
				Transform? found = FindBoneRecursive(child, boneName);
				if (found != null)
				{
					return found;
				}
			}
			return null;
		}

		public void SetIKHintPositionWeight(AvatarIKHint hint, float value) { }
		public void SetIKHintPosition(AvatarIKHint hint, Vector3 hintPosition) { }
		public void SetIKHintRotationWeight(AvatarIKHint hint, float value) { }
		public void SetIKHintRotation(AvatarIKHint hint, Quaternion hintRotation) { }

		public void SetLayerWeight(int layerIndex, float weight) { }
		public float GetLayerWeight(int layerIndex) => 1f;
		public void SetLayerName(int layerIndex, string name) { }
		public string GetLayerName(int layerIndex) => "";
		public void SetIKPosition(AvatarIKGoal goal, Vector3 goalPosition) { }
		public void SetIKRotation(AvatarIKGoal goal, Quaternion goalRotation) { }
		public void SetIKPositionWeight(AvatarIKGoal goal, float value) { }
		public void SetIKRotationWeight(AvatarIKGoal goal, float value) { }
		public void SetLookAtPosition(Vector3 lookAtPosition) { }
		public void SetLookAtWeight(float weight) { }
	}
}

namespace UnityEngine
{
	/// <summary>
	/// Exposed reference used by Timeline/Playables assets to reference scene
	/// objects without a hard serialized dependency.
	/// </summary>
	public interface IExposedPropertyTable
	{
		void SetReferenceValue(PropertyName id, Object value);
		Object GetReferenceValue(PropertyName id, out bool idValid);
		void ClearReferenceValue(PropertyName id);
	}

	public struct ExposedReference<T> where T : class
	{
		public PropertyName exposedName;
		public Object? defaultValue;

		public T? Resolve(IExposedPropertyTable? resolver)
		{
			if (resolver != null)
			{
				Object? resolved = resolver.GetReferenceValue(exposedName, out bool valid);
				if (valid)
				{
					if (resolved is T typed)
					{
						return typed;
					}
				}
			}
			return defaultValue as T;
		}

		public T? Resolve(UnityEngine.Playables.PlayableGraph graph)
		{
			return Resolve(graph.GetResolver());
		}
	}

	public struct PropertyName : IEquatable<PropertyName>
	{
		private string? _name;

		public PropertyName(string name)
		{
			_name = name;
		}

		public PropertyName(int id)
		{
			_name = id.ToString();
		}

		public string? String => _name;

		public static implicit operator PropertyName(string name) => new PropertyName(name);
		public static implicit operator PropertyName(int id) => new PropertyName(id);
		public static bool operator ==(PropertyName a, PropertyName b) => string.Equals(a._name, b._name, StringComparison.Ordinal);
		public static bool operator !=(PropertyName a, PropertyName b) => !(a == b);
		public bool Equals(PropertyName other) => _name == other._name;
		public override bool Equals(object? obj) => obj is PropertyName other && Equals(other);
		public override int GetHashCode() => _name != null ? _name.GetHashCode() : 0;
		public override string ToString() => _name ?? "";
	}
}

namespace UnityEngine.Playables
{
	public enum PlayState
	{
		Paused = 0,
		Playing = 1
	}

	public enum DirectorUpdateMode
	{
		DSPClock = 0,
		GameTime = 1,
		UnscaledGameTime = 2,
		Manual = 3
	}

	[Flags]
	public enum DirectorWrapMode
	{
		Hold = 0,
		Loop = 1,
		None = 2
	}

	public struct FrameData
	{
		[Flags]
		public enum EvaluationType
		{
			Evaluate = 1,
			Playback = 2,
			Dirty = 4,
			Delayed = 8
		}

		internal ulong m_FrameID;
		internal double m_DeltaTime;
		internal float m_Weight;
		internal float m_EffectiveWeight;
		internal double m_EffectiveParentDelay;
		internal float m_EffectiveParentSpeed;
		internal float m_EffectiveSpeed;
		internal EvaluationType m_EvaluationType;
		internal PlayState m_PlayState;
		internal int m_Output;
		internal bool m_SeekOccurred;
		internal bool m_TimeLooped;
		internal bool m_TimeHeld;

		public ulong frameId => m_FrameID;
		public float deltaTime => (float)m_DeltaTime;
		public float weight => m_Weight;
		public float effectiveWeight => m_EffectiveWeight;
		public float effectiveSpeed => m_EffectiveSpeed;
		public EvaluationType evaluationType
		{
			get => m_EvaluationType;
			set => m_EvaluationType = value;
		}
		public int output => m_Output;
		public bool seekOccurred => m_SeekOccurred;
		public bool timeLooped => m_TimeLooped;
		public bool timeHeld => m_TimeHeld;
		public PlayState playState => m_PlayState;
		public double effectiveParentDelay => m_EffectiveParentDelay;
		public float effectiveParentSpeed => m_EffectiveParentSpeed;
	}

	public struct PlayableGraph
	{
		private object? _resolver;

		public static PlayableGraph Create()
		{
			return new PlayableGraph();
		}

		public bool IsValid() => true;
		public void Destroy() { }
		public void Play() { }
		public void Stop() { }
		public void Evaluate() { }
		public void Evaluate(double deltaTime) { }
		public IExposedPropertyTable? GetResolver() => _resolver as IExposedPropertyTable;
		public void SetResolver(IExposedPropertyTable? resolver) => _resolver = resolver;
		public Playable GetRootPlayable(int index) => default;
		public int GetRootPlayableCount() => 0;
		public Playable Output;
	}

	public struct Playable
	{
		private object? _handle;
)UNITYSRC"
R"UNITYSRC(		private object? _behavior;

		internal Playable(object? handle, object? behavior = null)
		{
			_handle = handle;
			_behavior = behavior;
		}

		internal object? Behavior => _behavior;

		public static Playable Null => default;

		public bool IsValid() => _handle != null || _behavior != null;
		public void Destroy() { }
		public void Play() { }
		public void Pause() { }
		public void SetSpeed(double speed) { }
		public double GetSpeed() => 1.0;
		public void SetTime(double time) { }
		public double GetTime() => 0.0;
		public void SetDuration(double duration) { }
		public double GetDuration() => 0.0;
		public bool IsDone() => false;

		public int GetInputCount()
		{
			return _handle is PlayableInputList list ? list.Inputs.Count : 0;
		}

		public Playable GetInput(int inputPort)
		{
			if (_handle is PlayableInputList list && inputPort >= 0 && inputPort < list.Inputs.Count)
			{
				return list.Inputs[inputPort];
			}
			return default;
		}

		public void SetInputCount(int inputCount)
		{
			if (_handle is PlayableInputList list)
			{
				while (list.Inputs.Count < inputCount)
				{
					list.Inputs.Add(default);
					list.Weights.Add(0f);
				}
				while (list.Inputs.Count > inputCount)
				{
					list.Inputs.RemoveAt(list.Inputs.Count - 1);
					list.Weights.RemoveAt(list.Weights.Count - 1);
				}
			}
			else if (inputCount > 0)
			{
				var newList = new PlayableInputList();
				for (int i = 0; i < inputCount; i++)
				{
					newList.Inputs.Add(default);
					newList.Weights.Add(1f);
				}
				_handle = newList;
			}
		}

		public void SetInputWeight(int inputIndex, float weight)
		{
			if (_handle is PlayableInputList list && inputIndex >= 0 && inputIndex < list.Weights.Count)
			{
				list.Weights[inputIndex] = weight;
			}
		}

		public void SetInputWeight(Playable input, float weight)
		{
			if (_handle is PlayableInputList list)
			{
				for (int i = 0; i < list.Inputs.Count; i++)
				{
					if (list.Inputs[i].Equals(input))
					{
						list.Weights[i] = weight;
						return;
					}
				}
			}
		}

		public float GetInputWeight(int inputIndex)
		{
			if (_handle is PlayableInputList list && inputIndex >= 0 && inputIndex < list.Weights.Count)
			{
				return list.Weights[inputIndex];
			}
			return 0f;
		}

		public PlayState GetPlayState()
		{
			return _handle is PlayableInputList list ? list.PlayState : PlayState.Paused;
		}

		public void SetPlayState(PlayState state)
		{
			if (_handle is PlayableInputList list)
			{
				list.PlayState = state;
			}
		}

		public void SetPropagateSetTime(bool value) { }
		public void SetTraversalMode(object mode) { }

		public PlayableGraph GetGraph() => PlayableGraph.Create();
	}

	internal sealed class PlayableInputList
	{
		public readonly List<Playable> Inputs = new List<Playable>();
		public readonly List<float> Weights = new List<float>();
		public PlayState PlayState = PlayState.Paused;
	}

	public struct ScriptPlayable<T> where T : PlayableBehaviour, new()
	{
		private Playable _playable;

		public static ScriptPlayable<T> Create(PlayableGraph graph, int inputCount = 0)
		{
			var list = new PlayableInputList();
			for (int i = 0; i < inputCount; i++)
			{
				list.Inputs.Add(default);
				list.Weights.Add(0f);
			}
			var behavior = new T();
			var scriptPlayable = new ScriptPlayable<T>
			{
				_playable = new Playable(list, behavior)
			};
			return scriptPlayable;
		}

		public T GetBehaviour()
		{
			return _playable.Behavior is T behavior ? behavior : new T();
		}

		public void SetInputCount(int inputCount) => _playable.SetInputCount(inputCount);
		public int GetInputCount() => _playable.GetInputCount();
		public Playable GetInput(int inputPort) => _playable.GetInput(inputPort);
		public void SetInputWeight(int inputIndex, float weight) => _playable.SetInputWeight(inputIndex, weight);
		public float GetInputWeight(int inputIndex) => _playable.GetInputWeight(inputIndex);
		public PlayState GetPlayState() => _playable.GetPlayState();
		public bool IsValid() => _playable.IsValid();

		public static implicit operator Playable(ScriptPlayable<T> scriptPlayable) => scriptPlayable._playable;
		public static explicit operator ScriptPlayable<T>(Playable playable) => new ScriptPlayable<T> { _playable = playable };
	}

	public abstract class PlayableBehaviour
	{
		public virtual void OnGraphStart(Playable playable) { }
		public virtual void OnGraphStop(Playable playable) { }
		public virtual void OnBehaviourPlay(Playable playable, FrameData info) { }
		public virtual void OnBehaviourPause(Playable playable, FrameData info) { }
		public virtual void PrepareFrame(Playable playable, FrameData info) { }
		public virtual void ProcessFrame(Playable playable, FrameData info, object? playerData) { }
		public virtual void OnPlayableCreate(Playable playable) { }
		public virtual void OnPlayableDestroy(Playable playable) { }
	}

	public abstract partial class PlayableAsset : ScriptableObject
	{
		public virtual double duration => 0.0;
		public virtual Playable CreatePlayable(PlayableGraph graph, GameObject? owner) => default;
	}

	public class PlayableDirector : ComponentBase
	{
		public PlayState state { get; set; } = PlayState.Paused;
		public DirectorUpdateMode timeUpdateMode { get; set; } = DirectorUpdateMode.GameTime;
		public double time { get; set; }
		public double initialTime { get; set; }
		public double duration => 0.0;
		public bool playOnAwake { get; set; } = true;
		public PlayableAsset? playableAsset { get; set; }
		public PlayableGraph playableGraph => PlayableGraph.Create();

		public void Play() { state = PlayState.Playing; }
		public void Stop() { state = PlayState.Paused; }
		public void Pause() { state = PlayState.Paused; }
		public void Resume() { state = PlayState.Playing; }
		public void Evaluate() { }
		public void RebuildGraph() { }
		public void DeferredEvaluate() { }
		public void ClearGenericBinding(Object key) { }
		public void SetGenericBinding(Object key, Object? value) { }
		public Object? GetGenericBinding(Object key) => null;
	}

	public interface IPropertyCollector
	{
		void AddFromName<T>(string name) where T : ComponentBase;
		void AddFromName(Object? obj, string name);
		void AddObjectProperties(Object? obj, AnimationClip? clip);
		void AddClip(AnimationClip? clip, string binding);
	}
}

namespace UnityEngine.Timeline
{
	public class TimelineClip
	{
		public object? asset { get; set; }
		public string displayName { get; set; } = "";
		public double start { get; set; }
		public double duration { get; set; }
		public double end => start + duration;
		public double clipIn { get; set; }
		public double timeScale { get; set; } = 1.0;
		public AnimationCurve? curves { get; set; }
		public TimelineAsset? parentTrack { get; set; }
		public int displayIndex { get; set; }
	}

	public partial class TimelineAsset : ScriptableObject
	{
		public enum MediaType
		{
			Animation = 0,
			Audio = 1,
			Texture = 2,
			Script = 3,
			Hybrid = 4,
			Group = 5,
			Activation = 6,
			Control = 7
		}

		public double duration => 0.0;
		public double fixedDuration => 0.0;
		public double editorSettings => 0.0;

		public IEnumerable<TrackAsset> GetOutputTracks() => Array.Empty<TrackAsset>();
		public IEnumerable<TrackAsset> GetRootTracks() => Array.Empty<TrackAsset>();
		public void CreateTrack(Type type, TrackAsset? parent = null) { }
		public void DeleteClip(TimelineClip clip) { }
		public TrackAsset? CreateTrack<T>(TrackAsset? parent = null) where T : TrackAsset => null;
	}

	public abstract partial class TrackAsset : PlayableAsset
	{
		public string name { get; set; } = "";
		public bool locked { get; set; }
		public bool muted { get; set; }
		public TimelineAsset? parent { get; set; }

		public virtual Playable CreateTrackMixer(PlayableGraph graph, GameObject go, int inputCount) => default;
		public virtual Playable CreateMixer(PlayableGraph graph, GameObject go, int inputCount) => CreateTrackMixer(graph, go, inputCount);
)UNITYSRC"
R"UNITYSRC(		public IEnumerable<TimelineClip> GetClips() => Array.Empty<TimelineClip>();
		public TimelineClip CreateClip<T>() where T : PlayableAsset, new() => new TimelineClip { asset = new T() };
		public TimelineClip CreateDefaultClip() => new TimelineClip();
		public IEnumerable<TrackAsset> GetChildTracks() => Array.Empty<TrackAsset>();
		public void AddClip(TimelineClip clip, double start, double duration) { }
	}

	public interface IPropertyPreview
	{
		void GatherProperties(PlayableDirector director, IPropertyCollector driver);
	}

	public interface ITimeControl
	{
		void SetTime(double time);
		void OnControlTimeStart();
		void OnControlTimeStop();
	}

	[AttributeUsage(AttributeTargets.Class, AllowMultiple = true)]
	public sealed class TrackClipTypeAttribute : Attribute
	{
		public readonly Type inspectedType;
		public readonly bool allowAutoCreate;

		public TrackClipTypeAttribute(Type clipClass, bool allowAutoCreate = false)
		{
			inspectedType = clipClass;
			this.allowAutoCreate = allowAutoCreate;
		}
	}

	[AttributeUsage(AttributeTargets.Class, AllowMultiple = false)]
	public sealed class TrackMediaTypeAttribute : Attribute
	{
		public readonly TimelineAsset.MediaType mediaType;

		public TrackMediaTypeAttribute(TimelineAsset.MediaType mode)
		{
			mediaType = mode;
		}
	}

	[AttributeUsage(AttributeTargets.Class, AllowMultiple = true)]
	public sealed class TrackBindingTypeAttribute : Attribute
	{
		public readonly Type type;
		public readonly bool allowMultiple;

		public TrackBindingTypeAttribute(Type type, bool allowMultiple = false)
		{
			this.type = type;
			this.allowMultiple = allowMultiple;
		}
	}

	[AttributeUsage(AttributeTargets.Class, AllowMultiple = false)]
	public sealed class TrackColorAttribute : Attribute
	{
		public readonly Color color;

		public TrackColorAttribute(float r, float g, float b)
		{
			color = new Color(r, g, b, 1f);
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/AudioListener.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	public class AudioListener : ComponentBase
	{
		public static bool pause { get; set; }
		public static float volume { get; set; } = 1f;
		public AudioVelocityUpdateMode velocityUpdateMode { get; set; } = AudioVelocityUpdateMode.Auto;

		public static void GetOutputData(float[] samples, int channel) { }
		public static void GetSpectrumData(float[] samples, int channel, FFTWindow window) { }

		public override void Init()
		{
			Godot.AudioListener3D listener = new Godot.AudioListener3D();
			if (gameObject != null)
			{
				gameObject.godot.AddChild(listener);
			}
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/Camera.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Camera component wrapper. The Unity importer adds a Godot Camera3D child
	/// to the GameObject node, so the wrapper forwards to that camera.
	/// </summary>
	public class Camera : ComponentBase
	{
		private Camera3D? _camera;

		private Camera3D? ResolveCamera()
		{
			if (_camera != null)
			{
				return _camera;
			}
			Node? node = gameObject?.godot;
			if (node is Camera3D self)
			{
				_camera = self;
				return _camera;
			}
			if (node != null)
			{
				foreach (Node child in node.GetChildren())
				{
					if (child is Camera3D camera)
					{
						_camera = camera;
						return _camera;
					}
				}
			}
			return null;
		}

		public static Camera? main
		{
			get
			{
				Node? root = UnityEngineAutoLoad.Instance?.GetTree()?.Root;
				if (root == null)
				{
					return null;
				}
				Camera3D? camera = FindCamera(root);
				if (camera == null)
				{
					return null;
				}
				Node parent = camera.GetParent() ?? camera;
				return GameObject.ForNode(parent)?.GetComponent<Camera>();
			}
		}

		public static Camera? current
		{
			get => main;
			set
			{
				if (value?.ResolveCamera() != null)
				{
					value.ResolveCamera()!.Current = true;
				}
			}
		}

		private static Camera3D? FindCamera(Node node)
		{
			if (node is Camera3D camera)
			{
				if (camera.Current)
				{
					return camera;
				}
			}
			foreach (Node child in node.GetChildren())
			{
				Camera3D? found = FindCamera(child);
				if (found != null)
				{
					return found;
				}
			}
			return null;
		}

		public delegate void CameraCallback(Camera cam);
		public static event CameraCallback? onPreRender;
		public static event CameraCallback? onPostRender;

		internal static void NotifyPreRender(Camera camera) => onPreRender?.Invoke(camera);
		internal static void NotifyPostRender(Camera camera) => onPostRender?.Invoke(camera);

		public static int allCamerasCount => 0;
		public static Camera[] allCameras => System.Array.Empty<Camera>();

		public float fieldOfView
		{
			get => ResolveCamera()?.Fov ?? 60f;
			set { if (ResolveCamera() != null) ResolveCamera()!.Fov = value; }
		}

		public float nearClipPlane
		{
			get => ResolveCamera()?.Near ?? 0.3f;
			set { if (ResolveCamera() != null) ResolveCamera()!.Near = value; }
		}

		public float farClipPlane
		{
			get => ResolveCamera()?.Far ?? 1000f;
			set { if (ResolveCamera() != null) ResolveCamera()!.Far = value; }
		}

		public bool orthographic
		{
			get => ResolveCamera()?.Projection == Camera3D.ProjectionType.Orthogonal;
			set
			{
				if (ResolveCamera() != null)
				{
					ResolveCamera()!.Projection = value ? Camera3D.ProjectionType.Orthogonal : Camera3D.ProjectionType.Perspective;
				}
			}
		}

		public float orthographicSize
		{
			get => (ResolveCamera()?.Size ?? 10f) * 0.5f;
			set { if (ResolveCamera() != null) ResolveCamera()!.Size = value * 2f; }
		}

		private float _depth = 0f;

		public float depth
		{
			get => _depth;
			set => _depth = value;
		}

		public new bool enabled
		{
			get => ResolveCamera()?.Current ?? false;
			set { if (ResolveCamera() != null) ResolveCamera()!.Current = value; }
		}

		public Color backgroundColor
		{
			get => Color.black;
			set { }
		}

		public CameraClearFlags clearFlags { get; set; } = CameraClearFlags.Skybox;
		public int cullingMask { get; set; } = -1;
		public float aspect { get; set; } = 1f;
		public Rect rect { get; set; } = new Rect(0, 0, 1, 1);
		public float[] layerCullDistances { get; set; } = new float[32];

		public int pixelWidth => (int)(GetViewport()?.GetVisibleRect().Size.X ?? 0);
		public int pixelHeight => (int)(GetViewport()?.GetVisibleRect().Size.Y ?? 0);
		public float aspectRatio => pixelHeight > 0 ? (float)pixelWidth / pixelHeight : 1f;
		public int targetDisplay { get; set; } = 0;
		public RenderTexture? targetTexture { get; set; }

		private Viewport? GetViewport()
		{
			return ResolveCamera()?.GetViewport() ?? UnityEngineAutoLoad.Instance?.GetViewport();
		}

		public Vector3 ViewportToWorldPoint(Vector3 position)
		{
			Camera3D? camera = ResolveCamera();
			if (camera == null)
			{
				return position;
			}
			Godot.Vector3 godot = Transform.ToGodotPosition(position);
			return Transform.FromGodotPosition(camera.ProjectPosition(new Godot.Vector2(godot.X, godot.Y), godot.Z));
		}

		public Vector3 WorldToViewportPoint(Vector3 position)
		{
			Camera3D? camera = ResolveCamera();
			if (camera == null)
			{
				return position;
			}
			Godot.Vector3 godot = Transform.ToGodotPosition(position);
			Godot.Vector2 screen = camera.UnprojectPosition(godot);
			return new Vector3(screen.X / Mathf.Max(pixelWidth, 1), screen.Y / Mathf.Max(pixelHeight, 1), camera.IsPositionBehind(godot) ? -1f : 1f);
		}

		public Vector3 ViewportToScreenPoint(Vector3 position)
		{
			return new Vector3(position.x * pixelWidth, position.y * pixelHeight, position.z);
		}

		public Vector3 ScreenToViewportPoint(Vector3 position)
		{
			return new Vector3(position.x / Mathf.Max(pixelWidth, 1), position.y / Mathf.Max(pixelHeight, 1), position.z);
		}

		public Vector3 ScreenToWorldPoint(Vector3 position)
		{
			Camera3D? camera = ResolveCamera();
			if (camera == null)
			{
				return position;
			}
			Godot.Vector3 nearPoint = camera.ProjectPosition(new Godot.Vector2(position.x, position.y), camera.Near);
			Godot.Vector3 farPoint = camera.ProjectPosition(new Godot.Vector2(position.x, position.y), camera.Far);
			Godot.Vector3 point = nearPoint.MoveToward(farPoint, position.z);
			return Transform.FromGodotPosition(point);
		}

		public Vector4 WorldToScreenPoint(Vector3 position)
		{
			Camera3D? camera = ResolveCamera();
			if (camera == null)
			{
				return new Vector4(position.x, position.y, position.z, 0);
			}
			Godot.Vector3 godot = Transform.ToGodotPosition(position);
			Godot.Vector2 screen = camera.UnprojectPosition(godot);
			return new Vector4(screen.X, screen.Y, 0f, camera.IsPositionBehind(godot) ? 1 : 0);
		}

		public Ray ScreenPointToRay(Vector3 pos)
		{
			Camera3D? camera = ResolveCamera();
			if (camera == null)
			{
				return new Ray(transform.position, transform.forward);
			}
			Godot.Vector3 origin = camera.ProjectRayOrigin(new Godot.Vector2(pos.x, pos.y));
			Godot.Vector3 direction = camera.ProjectRayNormal(new Godot.Vector2(pos.x, pos.y));
			return new Ray(Transform.FromGodotPosition(origin), Transform.FromGodotDirection(direction));
		}

		public Ray ViewportPointToRay(Vector3 pos)
		{
			return ScreenPointToRay(new Vector3(pos.x * pixelWidth, pos.y * pixelHeight, pos.z));
		}

		public void Render()
		{
			try
			{
				RenderingServer.ForceDraw();
			}
			catch
			{
				// Headless or no active renderer.
			}
		}

		public void RenderWithShader(Shader? shader, string replacementTag) => Render();
		public void ResetAspect() { }
		public void ResetProjectionMatrix() { }
		public void ResetWorldToCameraMatrix() { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/Collider.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	/// <summary>
	/// Base wrapper for physics colliders attached to a GameObject. The importer
	/// represents Unity colliders as Godot CollisionShape3D children; scripts can
	/// still query and toggle the wrapper through GetComponent&lt;Collider&gt;().
	/// </summary>
	public class Collider : ComponentBase
	{
		public bool isTrigger { get; set; } = false;

		public Rigidbody? attachedRigidbody => gameObject?.GetComponent<Rigidbody>();

		public Bounds bounds
		{
			get
			{
				Vector3 center = transform.position;
				return new Bounds(center, Vector3.one);
			}
		}

		public Vector3 ClosestPoint(Vector3 position) => bounds.center;
		public bool Raycast(Ray ray, out RaycastHit hitInfo, float maxDistance)
		{
			hitInfo = default;
			return false;
		}
	}

	public class BoxCollider : Collider
	{
		public Vector3 center { get; set; } = Vector3.zero;
		public Vector3 size { get; set; } = Vector3.one;
	}

	public class SphereCollider : Collider
	{
		public Vector3 center { get; set; } = Vector3.zero;
		public float radius { get; set; } = 0.5f;
	}

	public class CapsuleCollider : Collider
	{
		public Vector3 center { get; set; } = Vector3.zero;
		public float radius { get; set; } = 0.5f;
		public float height { get; set; } = 2f;
		public int direction { get; set; } = 1;
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/Collider2D.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections.Generic;

namespace UnityEngine
{
	/// <summary>
	/// Base wrapper for 2D physics colliders. The importer approximates Unity
	/// colliders with Godot collision shapes; scripts can inspect and tweak the
	/// common Unity fields through this component.
	/// </summary>
	public class Collider2D : ComponentBase
	{
		public bool isTrigger { get; set; } = false;
		public bool usedByEffector { get; set; } = false;
		public bool usedByComposite { get; set; } = false;
		public Vector2 offset { get; set; } = Vector2.zero;
		public PhysicsMaterial2D? sharedMaterial { get; set; }
		public float density { get; set; } = 1f;
		public Rigidbody2D? attachedRigidbody => gameObject?.GetComponent<Rigidbody2D>();
		public Rigidbody2D? attachedRigidBody => attachedRigidbody;

		public Bounds bounds
		{
			get
			{
				Vector3 pos = transform.position;
				return new Bounds(pos, Vector3.one);
			}
		}

		public Vector2 ClosestPoint(Vector2 position) => new Vector2(transform.position.x, transform.position.y);
		public bool IsTouching(Collider2D collider) => false;
		public bool IsTouchingLayers(int layerMask = -1) => false;
		public bool OverlapPoint(Vector2 point) => false;
		public bool Cast(Vector2 direction, RaycastHit2D[] results, float distance = Mathf.Infinity, bool ignoreSiblingColliders = true) => false;
	}

	public class BoxCollider2D : Collider2D
	{
		public Vector2 size { get; set; } = Vector2.one;
		public float edgeRadius { get; set; } = 0f;
		public bool autoTiling { get; set; } = false;
	}

	public class CircleCollider2D : Collider2D
	{
		public float radius { get; set; } = 0.5f;
	}

	public class CapsuleCollider2D : Collider2D
	{
		public Vector2 size { get; set; } = new Vector2(0.5f, 1f);
		public CapsuleDirection2D direction { get; set; } = CapsuleDirection2D.Vertical;
	}

	public class PolygonCollider2D : Collider2D
	{
		public int pathCount { get; set; } = 1;
		public Vector2[] points { get; set; } = new Vector2[0];
		private readonly List<Vector2[]> _paths = new List<Vector2[]>();

		public Vector2[] GetPath(int index)
		{
			return index >= 0 && index < _paths.Count ? _paths[index] : points;
		}

		public void SetPath(int index, Vector2[] path)
		{
			if (index < 0)
			{
				return;
			}
			while (_paths.Count <= index)
			{
				_paths.Add(new Vector2[0]);
			}
			_paths[index] = path ?? new Vector2[0];
			pathCount = _paths.Count;
		}
	}

	public class EdgeCollider2D : Collider2D
	{
		public Vector2[] points { get; set; } = new Vector2[0];
		public int edgeCount => points != null ? points.Length : 0;
		public float edgeRadius { get; set; } = 0f;

		public void SetPoints(Vector2[] points)
		{
			this.points = points ?? new Vector2[0];
		}
	}

	public class CompositeCollider2D : Collider2D
	{
		public CompositeCollider2D.GeometryType geometryType { get; set; } = CompositeCollider2D.GeometryType.Outlines;
		public CompositeCollider2D.GenerationType generationType { get; set; } = CompositeCollider2D.GenerationType.Synchronous;
		private readonly List<Vector2[]> _paths = new List<Vector2[]>();

		public int pathCount => _paths.Count;

		public int pointCount
		{
			get
			{
				int total = 0;
				foreach (Vector2[] path in _paths)
				{
					total += path?.Length ?? 0;
				}
				return total;
			}
		}

		public int GetPath(int index, Vector2[] points)
		{
			if (index < 0 || index >= _paths.Count || points == null)
			{
				return 0;
			}
			Vector2[] path = _paths[index];
			int count = Math.Min(points.Length, path.Length);
			Array.Copy(path, points, count);
			return path.Length;
		}

		public Vector2[] GetPath(int index)
		{
			return index >= 0 && index < _paths.Count ? _paths[index] : new Vector2[0];
		}

		public void SetPath(int index, Vector2[] points)
		{
			if (index < 0)
			{
				return;
			}
			while (_paths.Count <= index)
			{
				_paths.Add(new Vector2[0]);
			}
			_paths[index] = points ?? new Vector2[0];
		}

		public enum GeometryType
		{
			Outlines = 0,
			Polygons = 1
		}

		public enum GenerationType
		{
			Synchronous = 0,
			Manual = 1
		}

		public void GenerateGeometry() { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/Collision.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	public struct ContactPoint
	{
		public Vector3 point;
		public Vector3 normal;
		public float impulse;
		public float separation;
		public Collider? thisCollider;
		public Collider? otherCollider;
	}

	public struct ContactPoint2D
	{
		public Vector2 point;
		public Vector2 normal;
		public float impulse;
		public float separation;
		public float normalImpulse;
		public float tangentImpulse;
		public Collider2D? collider;
		public Collider2D? otherCollider;
		public Rigidbody2D? rigidbody;
		public Rigidbody2D? otherRigidbody;
	}

	public class Collision
	{
		public GameObject? gameObject { get; set; }
		public Transform? transform => gameObject?.transform;
		public Collider? collider { get; set; }
		public int contactCount => 0;
		public ContactPoint[] contacts => Array.Empty<ContactPoint>();
		public Vector3 relativeVelocity { get; set; } = Vector3.zero;
		public ContactPoint GetContact(int index) => default;
		public int GetContacts(ContactPoint[] contacts) => 0;
	}

	public class Collision2D
	{
		public GameObject? gameObject { get; set; }
		public Transform? transform => gameObject?.transform;
		public Collider2D? collider { get; set; }
		public Collider2D? otherCollider { get; set; }
		public Rigidbody2D? rigidbody { get; set; }
		public Rigidbody2D? otherRigidbody { get; set; }
		public int contactCount => 0;
		public ContactPoint2D[] contacts => Array.Empty<ContactPoint2D>();
		public Vector2 relativeVelocity { get; set; } = Vector2.zero;
		public float relativeSpeed => relativeVelocity.magnitude;
		public bool enabled { get; set; } = true;
		public ContactPoint2D GetContact(int index) => default;
		public int GetContacts(ContactPoint2D[] contacts) => 0;
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/Light.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	public enum LightType
	{
		Spot = 0,
		Directional = 1,
		Point = 2,
		Area = 3,
		Rectangle = 3,
		Disc = 4,
		Pyramid = 5,
		Box = 6
	}

	public enum LightShadows
	{
		None = 0,
		Hard = 1,
		Soft = 2
	}

	public enum LightShadowResolution
	{
		FromQualitySettings = -1,
		Low = 0,
		Medium = 1,
		High = 2,
		VeryHigh = 3
	}

	public enum LightRenderMode
	{
		Auto = 0,
		ForcePixel = 1,
		ForceVertex = 2
	}

	public class Light : ComponentBase
	{
		private Color _color = Color.white;
		private float _intensity = 1f;
		private float _range = 10f;
		private float _spotAngle = 30f;
		private float _innerSpotAngle = 21.8f;
		private LightType _type = LightType.Point;
		private LightShadows _shadows = LightShadows.None;
		private float _shadowStrength = 1f;
		private float _shadowBias = 0.05f;
		private float _shadowNormalBias = 0.4f;
		private float _shadowNearPlane = 0.2f;
		private int _cullingMask = ~0;
		private float _bounceIntensity = 1f;
		private bool _useColorTemperature = false;
		private float _colorTemperature = 6570f;
		private int _renderingLayerMask = 1;

		private Godot.Light3D? GodotLight => gameObject?.godot?.GetNodeOrNull<Godot.Light3D>("Light");

		public Color color
		{
			get => _color;
			set { _color = value; if (GodotLight != null) GodotLight.LightColor = value.toGodot(); }
		}

		public float intensity
		{
			get => _intensity;
			set { _intensity = value; if (GodotLight != null) GodotLight.LightEnergy = value; }
		}

		public float range
		{
			get => _range;
			set
			{
				_range = value;
				if (GodotLight is OmniLight3D omni)
				{
					omni.OmniRange = value;
				}
				else if (GodotLight is SpotLight3D spot)
				{
					spot.SpotRange = value;
				}
			}
		}

		public float spotAngle
		{
			get => _spotAngle;
			set { _spotAngle = value; if (GodotLight is SpotLight3D spot) spot.SpotAngle = value; }
		}

		public float innerSpotAngle
		{
			get => _innerSpotAngle;
			set => _innerSpotAngle = value;
		}

		public LightType type
		{
			get => _type;
			set => _type = value;
		}

		public LightShadows shadows
		{
			get => _shadows;
			set
			{
				_shadows = value;
				if (GodotLight != null)
				{
					GodotLight.ShadowEnabled = value != LightShadows.None;
				}
			}
		}

		public float shadowStrength { get => _shadowStrength; set => _shadowStrength = value; }
		public float shadowBias { get => _shadowBias; set { _shadowBias = value; if (GodotLight != null) GodotLight.ShadowBias = value; } }
		public float shadowNormalBias { get => _shadowNormalBias; set { _shadowNormalBias = value; if (GodotLight != null) GodotLight.ShadowNormalBias = value; } }
		public float shadowNearPlane { get => _shadowNearPlane; set => _shadowNearPlane = value; }
		public int cullingMask { get => _cullingMask; set => _cullingMask = value; }
		public float bounceIntensity { get => _bounceIntensity; set => _bounceIntensity = value; }
		public bool useColorTemperature { get => _useColorTemperature; set => _useColorTemperature = value; }
		public float colorTemperature { get => _colorTemperature; set => _colorTemperature = value; }
		public int renderingLayerMask { get => _renderingLayerMask; set => _renderingLayerMask = value; }
		public LightShadowResolution shadowResolution { get; set; } = LightShadowResolution.FromQualitySettings;
		public LightRenderMode renderMode { get; set; } = LightRenderMode.Auto;
		public float shadowRadius { get; set; } = 1f;
		public Vector2 areaSize { get; set; } = new Vector2(1f, 1f);
		public Texture? cookie { get; set; }
		public UnityEngine.Rendering.LightUnit lightUnit { get; set; } = UnityEngine.Rendering.LightUnit.Lumen;
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/MeshCollider.cs)UNITYPATH", R"UNITYSRC(using System;
namespace UnityEngine
{
	public class MeshCollider : Collider
	{
		public bool convex { get; set; } = false;
		public Mesh? sharedMesh { get; set; }
		public PhysicMaterial? sharedMaterial { get; set; }
		public PhysicMaterial? material { get => sharedMaterial; set => sharedMaterial = value; }
	}
})UNITYSRC" },
	{ R"UNITYPATH(Components/MeshFilter.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Holds a mesh reference for rendering. Attach to a GameObject alongside MeshRenderer.
	/// </summary>
	public class MeshFilter : ComponentBase
	{
		private Mesh? _sharedMesh;

		/// <summary>
		/// The mesh used for rendering (shared reference, not a copy).
		/// Assigning triggers mesh update on the owning GameObject.
		/// </summary>
		public Mesh? sharedMesh
		{
			get => _sharedMesh;
			set { _sharedMesh = value; gameObject?.ValidateMesh(); }
		}

		/// <summary>
		/// Returns the mesh (same as sharedMesh in Godot context).
		/// Setting this creates a copy in Unity but not here.
		/// </summary>
		public Mesh? mesh
		{
			get => _sharedMesh;
			set { _sharedMesh = value; gameObject?.ValidateMesh(); }
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/MeshRenderer.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Renders a mesh using a material. Works in conjunction with MeshFilter.
	/// </summary>
	public class MeshRenderer : ComponentBase
	{
		private Material? _sharedMaterial;
		public MeshInstance3D godotMeshInstance3D = new();

		/// <summary>The shared material (no copy made).</summary>
		public Material? sharedMaterial
		{
			get => _sharedMaterial;
			set { _sharedMaterial = value; gameObject?.ValidateMesh(); }
		}

		/// <summary>The material (same as sharedMaterial here).</summary>
		public Material? material
		{
			get => _sharedMaterial;
			set { _sharedMaterial = value; gameObject?.ValidateMesh(); }
		}

		public Material[]? materials
		{
			get => _sharedMaterial != null ? new[] { _sharedMaterial } : null;
			set { if (value != null && value.Length > 0) sharedMaterial = value[0]; }
		}

		public Material[]? sharedMaterials
		{
			get => materials;
			set => materials = value;
		}

		public bool enabled
		{
			get => godotMeshInstance3D.Visible;
			set => godotMeshInstance3D.Visible = value;
		}

		public UnityEngine.Rendering.ShadowCastingMode shadowCastingMode { get; set; } = UnityEngine.Rendering.ShadowCastingMode.On;
		public bool receiveShadows { get; set; } = true;

		public override void Init()
		{
			godotMeshInstance3D = new MeshInstance3D();
			gameObject?.ValidateMesh();
			gameObject?.godot.CallDeferred(Node.MethodName.AddChild, godotMeshInstance3D);
		}

		public override void OnComponentDisable() => godotMeshInstance3D.Visible = false;
		public override void OnComponentEnable()  => godotMeshInstance3D.Visible = true;

		public Bounds bounds => new Bounds(gameObject.transform.position, Vector3.one);
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/RectTransform.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	public class RectTransform : Transform
	{
		public enum Axis
		{
			Horizontal = 0,
			Vertical = 1
		}

		public enum Edge
		{
			Left = 0,
			Right = 1,
			Top = 2,
			Bottom = 3
		}

		public Vector2 anchorMin { get; set; } = new Vector2(0.5f, 0.5f);
		public Vector2 anchorMax { get; set; } = new Vector2(0.5f, 0.5f);
		public Vector2 anchoredPosition { get; set; } = Vector2.zero;
		public Vector3 anchoredPosition3D
		{
			get => new Vector3(anchoredPosition.x, anchoredPosition.y, 0f);
			set => anchoredPosition = new Vector2(value.x, value.y);
		}
		public Vector2 sizeDelta { get; set; } = new Vector2(100f, 100f);
		public Vector2 pivot { get; set; } = new Vector2(0.5f, 0.5f);

		public Vector2 offsetMin
		{
			get => anchoredPosition - Vector2.Scale(sizeDelta, pivot);
			set
			{
				Vector2 delta = value - offsetMin;
				sizeDelta -= delta;
				anchoredPosition += Vector2.Scale(delta, Vector2.one - pivot);
			}
		}

		public Vector2 offsetMax
		{
			get => offsetMin + sizeDelta;
			set
			{
				Vector2 delta = value - offsetMax;
				sizeDelta += delta;
				anchoredPosition += Vector2.Scale(delta, pivot);
			}
		}

		public Rect rect => new Rect(0f, 0f, sizeDelta.x, sizeDelta.y);

		public void SetSizeWithCurrentAnchors(Axis axis, float size)
		{
			if (axis == Axis.Horizontal)
			{
				sizeDelta = new Vector2(size, sizeDelta.y);
			}
			else
			{
				sizeDelta = new Vector2(sizeDelta.x, size);
			}
		}

		public void SetInsetAndSizeFromParentEdge(Edge edge, float inset, float size)
		{
			switch (edge)
			{
				case Edge.Left:
					anchorMin = new Vector2(0f, anchorMin.y);
					anchorMax = new Vector2(0f, anchorMax.y);
					pivot = new Vector2(0f, pivot.y);
					anchoredPosition = new Vector2(inset + size * pivot.x, anchoredPosition.y);
					sizeDelta = new Vector2(size, sizeDelta.y);
					break;
				case Edge.Right:
					anchorMin = new Vector2(1f, anchorMin.y);
					anchorMax = new Vector2(1f, anchorMax.y);
					pivot = new Vector2(1f, pivot.y);
					anchoredPosition = new Vector2(-inset - size * (1f - pivot.x), anchoredPosition.y);
					sizeDelta = new Vector2(size, sizeDelta.y);
					break;
				case Edge.Top:
					anchorMin = new Vector2(anchorMin.x, 1f);
					anchorMax = new Vector2(anchorMax.x, 1f);
					pivot = new Vector2(pivot.x, 1f);
					anchoredPosition = new Vector2(anchoredPosition.x, -inset - size * (1f - pivot.y));
					sizeDelta = new Vector2(sizeDelta.x, size);
					break;
				case Edge.Bottom:
					anchorMin = new Vector2(anchorMin.x, 0f);
					anchorMax = new Vector2(anchorMax.x, 0f);
					pivot = new Vector2(pivot.x, 0f);
					anchoredPosition = new Vector2(anchoredPosition.x, inset + size * pivot.y);
					sizeDelta = new Vector2(sizeDelta.x, size);
					break;
			}
		}

		public void GetWorldCorners(Vector3[] fourCornersArray)
		{
			if (fourCornersArray == null || fourCornersArray.Length < 4)
			{
				return;
			}
			Vector3 center = position;
			fourCornersArray[0] = center;
			fourCornersArray[1] = center;
			fourCornersArray[2] = center;
			fourCornersArray[3] = center;
		}

		public void GetLocalCorners(Vector3[] fourCornersArray)
		{
			if (fourCornersArray == null || fourCornersArray.Length < 4)
			{
				return;
			}
			Vector3 center = localPosition;
			fourCornersArray[0] = center;
			fourCornersArray[1] = center;
			fourCornersArray[2] = center;
			fourCornersArray[3] = center;
		}

		public void ForceUpdateRectTransforms() { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/Renderer.cs)UNITYPATH", R"UNITYSRC(using System.Collections.Generic;
using System.Linq;
using Godot;
using System;
namespace UnityEngine
{
	public class Renderer : ComponentBase
	{
		private MaterialPropertyBlock? _propertyBlock;

		public void GetPropertyBlock(MaterialPropertyBlock properties)
		{
			if (properties == null)
			{
				return;
			}
			properties.CopyFrom(_propertyBlock);
		}

		public void SetPropertyBlock(MaterialPropertyBlock properties)
		{
			if (_propertyBlock == null)
			{
				_propertyBlock = new MaterialPropertyBlock();
			}
			_propertyBlock.CopyFrom(properties);
			Material? targetMaterial = material ?? sharedMaterial;
			if (targetMaterial == null || properties == null)
			{
				return;
			}
			foreach (System.Collections.Generic.KeyValuePair<string, object?> pair in properties.Values)
			{
				if (pair.Value is Texture texture)
				{
					targetMaterial.SetTexture(pair.Key, texture);
				}
				else if (pair.Value is Color color)
				{
					targetMaterial.SetColor(pair.Key, color);
				}
				else if (pair.Value is float floatValue)
				{
					targetMaterial.SetFloat(pair.Key, floatValue);
				}
				else if (pair.Value is Vector4 vector)
				{
					targetMaterial.SetVector(pair.Key, vector);
				}
			}
		}

		public Material? material { get; set; }
		public Material? sharedMaterial { get; set; }
		public Material[]? materials { get; set; }
		public Material[]? sharedMaterials { get; set; }
		public bool enabled { get; set; } = true;
		public bool receiveShadows { get; set; } = true;
		public UnityEngine.Rendering.ShadowCastingMode shadowCastingMode { get; set; } = UnityEngine.Rendering.ShadowCastingMode.On;
		public UnityEngine.Rendering.ReflectionProbeUsage reflectionProbeUsage { get; set; } = UnityEngine.Rendering.ReflectionProbeUsage.BlendProbes;
		public UnityEngine.Rendering.LightProbeUsage lightProbeUsage { get; set; } = UnityEngine.Rendering.LightProbeUsage.BlendProbes;
		public bool allowOcclusionWhenDynamic { get; set; } = true;
		public Bounds bounds => new Bounds(gameObject.transform.position, Vector3.one);
		public bool isVisible
		{
			get
			{
				Godot.Node? node = gameObject?.godot;
				if (node == null || !node.IsInsideTree())
				{
					return false;
				}
				if (node is Godot.CanvasItem canvasItem && !canvasItem.IsVisibleInTree())
				{
					return false;
				}
				if (node is Godot.Node3D node3D && !node3D.IsVisibleInTree())
				{
					return false;
				}
				return true;
			}
		}
		public bool isVisibleInHierarchy => isVisible;
	}
}

namespace UnityEngine
{
	public enum PlayMode
	{
		StopSameLayer = 0,
		StopAll = 1,
		Queue = 2
	}

	public enum AnimationBlendMode
	{
		Blend = 0,
		Additive = 1
	}

	public enum AnimationPlayMode
	{
		StopSameLayer = 0,
		StopAll = 1,
		Queue = 2
	}

	public enum QueueMode
	{
		CompleteOthers = 0,
		PlayNow = 2
	}

	public enum AnimationCullingType
	{
		AlwaysAnimate = 0,
		BasedOnRenderers = 1,
		BasedOnClipBounds = 2,
		BasedOnUserBounds = 3
	}

	public class AnimationState
	{
		public string name { get; set; } = "";
		public AnimationClip? clip { get; set; }
		public float speed { get; set; } = 1f;
		public float weight { get; set; } = 1f;
		public float time { get; set; }
		public float normalizedTime { get; set; }
		public float length => clip?.length ?? 0f;
		public bool enabled { get; set; } = true;
		public WrapMode wrapMode { get; set; } = WrapMode.Loop;
		public int layer { get; set; }
		public AnimationBlendMode blendMode { get; set; } = AnimationBlendMode.Blend;

		public void AddMixingTransform(Transform mix, bool recursive = true) { }
		public void RemoveMixingTransform(Transform mix) { }
	}

	/// <summary>
	/// Legacy animation component. Clips registered with AddClip are tracked by
	/// name and, when a Godot AnimationPlayer exists on the node, playback is
	/// forwarded to it as well.
	/// </summary>
	public class Animation : ComponentBase
	{
		private readonly Dictionary<string, AnimationClip> _clips = new Dictionary<string, AnimationClip>();
		private readonly Dictionary<string, AnimationState> _states = new Dictionary<string, AnimationState>();
		private string? _currentClip;
		private bool _playing;
		private float _speed = 1f;

		public AnimationClip? clip
		{
			get => _currentClip != null && _clips.TryGetValue(_currentClip, out AnimationClip clip) ? clip : _clips.Values.FirstOrDefault();
			set
			{
				if (value != null)
				{
					string name = string.IsNullOrEmpty(value.name) ? "clip" : value.name;
					_clips[name] = value;
					_currentClip = name;
				}
			}
		}

		public WrapMode wrapMode { get; set; } = WrapMode.Loop;
		public bool playAutomatically { get; set; } = true;
		public bool animatePhysics { get; set; }
		public bool animateOnlyIfVisible { get; set; }
		public AnimationCullingType cullingType { get; set; } = AnimationCullingType.AlwaysAnimate;
		public Bounds localBounds { get; set; } = new Bounds(Vector3.zero, Vector3.one);
		public bool isPlaying => _playing;

		public AnimationState this[string name]
		{
			get
			{
				if (!_states.TryGetValue(name, out AnimationState state))
				{
					state = new AnimationState
					{
						name = name,
						clip = _clips.TryGetValue(name, out AnimationClip clip) ? clip : null,
						wrapMode = wrapMode
					};
					_states[name] = state;
				}
				return state;
			}
		}

		private Godot.AnimationPlayer? GodotPlayer => gameObject?.godot is Node node ? node.GetNodeOrNull<Godot.AnimationPlayer>("AnimationPlayer") ?? (node as Godot.AnimationPlayer) : null;

		public void AddClip(AnimationClip clip, string newName)
		{
			if (clip == null)
			{
				return;
			}
			_clips[newName] = clip;
			_states.Remove(newName);
		}

		public void AddClip(AnimationClip clip, string newName, int firstFrame, int lastFrame, bool addLoopFrame)
		{
			AddClip(clip, newName);
		}

		public void RemoveClip(AnimationClip clip)
		{
			if (clip == null)
			{
				return;
			}
			foreach (string key in _clips.Where(pair => pair.Value == clip).Select(pair => pair.Key).ToArray())
			{
				_clips.Remove(key);
				_states.Remove(key);
			}
		}

		public void RemoveClip(string clipName)
		{
			_clips.Remove(clipName);
			_states.Remove(clipName);
		}

		public AnimationClip? GetClip(string name)
		{
			return _clips.TryGetValue(name, out AnimationClip clip) ? clip : null;
		}

		public int GetClipCount() => _clips.Count;

		public bool Play()
		{
			if (string.IsNullOrEmpty(_currentClip))
			{
				return Play(_clips.Keys.FirstOrDefault() ?? "");
			}
			return Play(_currentClip);
		}

		public bool Play(PlayMode mode) => Play();

		public bool Play(string animation)
		{
			if (!_clips.ContainsKey(animation))
			{
				_states.TryGetValue(animation, out AnimationState? state);
				if (state?.clip != null)
				{
					_clips[animation] = state.clip;
				}
				else
				{
					_playing = false;
					return false;
				}
			}
			_currentClip = animation;
			_playing = true;
			GodotPlayer?.Play(animation);
			return true;
		}

		public bool Play(string animation, PlayMode mode) => Play(animation);

		public void CrossFade(string animation, float fadeLength = 0.3f, PlayMode mode = PlayMode.StopSameLayer)
		{
			Play(animation);
		}

		public void CrossFadeQueued(string animation, float fadeLength = 0.3f, QueueMode queue = QueueMode.CompleteOthers, PlayMode mode = PlayMode.StopSameLayer)
		{
			Play(animation);
		}

		public void PlayQueued(string animation, QueueMode queue = QueueMode.CompleteOthers, PlayMode mode = PlayMode.StopSameLayer)
		{
			Play(animation);
		}

		public void Stop()
		{
			_playing = false;
			GodotPlayer?.Stop();
		}

		public void Stop(string animation)
		{
			if (_currentClip == animation)
			{
				Stop();
			}
		}

		public void Rewind()
		{
			GodotPlayer?.Seek(0.0, true);
		}

		public void Rewind(string animation)
		{
			if (_currentClip == animation)
			{
				Rewind();
			}
		}

		public void Sample()
		{
		}

		public bool IsPlaying(string animation) => _playing && _currentClip == animation;

)UNITYSRC"
R"UNITYSRC(		public void Blend(string animation, float targetWeight, float fadeLength = 0.3f)
		{
			Play(animation);
			if (_states.TryGetValue(animation, out AnimationState state))
			{
				state.weight = targetWeight;
			}
		}

		public void SyncLayer(int layer) { }
	}
}

namespace UnityEngine
{
	/// <summary>
	/// A simple kinematic character controller. Movement is applied directly to
	/// the wrapped Godot node, with a downward raycast used to approximate the
	/// grounded state.
	/// </summary>
	public class CharacterController : Collider
	{
		public float height { get; set; } = 2f;
		public float radius { get; set; } = 0.5f;
		public Vector3 center { get; set; }
		public float slopeLimit { get; set; } = 45f;
		public float stepOffset { get; set; } = 0.3f;
		public float skinWidth { get; set; } = 0.08f;
		public float minMoveDistance { get; set; } = 0.001f;
		public bool detectCollisions { get; set; } = true;
		public bool enableOverlapRecovery { get; set; } = true;

		public Vector3 velocity { get; private set; }
		public bool isGrounded { get; private set; }
		public bool wasGrounded { get; private set; }
		public CollisionFlags collisionFlags { get; private set; } = CollisionFlags.None;

		public void Move(Vector3 motion)
		{
			float dt = Mathf.Max(Time.deltaTime, 0.00001f);
			velocity = motion / dt;
			wasGrounded = isGrounded;

			Vector3 before = transform.position;
			Vector3 target = before + motion;
			transform.position = target;
			UpdateGroundedState();
		}

		public bool SimpleMove(Vector3 speed)
		{
			float dt = Time.deltaTime;
			Vector3 motion = speed * dt;
			motion.y = -Time.deltaTime * 9.81f;
			if (isGrounded && motion.y < 0f)
			{
				motion.y = 0f;
			}
			Move(motion);
			return isGrounded;
		}

		private void UpdateGroundedState()
		{
			bool grounded = false;
			Node? node = gameObject?.godot;
			if (node is Godot.Node3D node3D && node.IsInsideTree())
			{
				Godot.World3D? world = node3D.GetWorld3D();
				if (world != null)
				{
					Godot.Vector3 origin = Transform.ToGodotPosition(transform.position + center + Vector3.up * (height * 0.5f));
					Godot.Vector3 destination = origin + new Godot.Vector3(0f, -(height * 0.5f + skinWidth + 0.1f), 0f);
					Godot.PhysicsRayQueryParameters3D query = Godot.PhysicsRayQueryParameters3D.Create(origin, destination);
					if (node is Godot.CollisionObject3D collisionObject)
					{
						query.Exclude = new Godot.Collections.Array<Godot.Rid> { collisionObject.GetRid() };
					}
					grounded = world.DirectSpaceState.IntersectRay(query).Count > 0;
				}
			}
			if (!grounded)
			{
				// Without physics geometry a controller is considered grounded while
				// standing still or moving along the ground plane.
				grounded = velocity.y <= 0.01f;
			}
			isGrounded = grounded;
		}
	}
}

namespace UnityEngine
{
	/// <summary>
	/// Renders a line strip. Redot has no direct LineRenderer equivalent, so
	/// this compatibility component keeps the authored points and exposes them
	/// to scripts through the standard Unity API.
	/// </summary>
	public class LineRenderer : Renderer
	{
		private readonly List<Vector3> _positions = new List<Vector3>();

		public bool useWorldSpace { get; set; } = true;
		public bool loop { get; set; }
		public int positionCount
		{
			get => _positions.Count;
			set
			{
				while (_positions.Count < value)
				{
					_positions.Add(Vector3.zero);
				}
				while (_positions.Count > value && _positions.Count > 0)
				{
					_positions.RemoveAt(_positions.Count - 1);
				}
			}
		}
		public float widthMultiplier { get; set; } = 1f;
		public float startWidth { get; set; } = 1f;
		public float endWidth { get; set; } = 1f;
		public float shadowBias { get; set; } = 0.5f;
		public Color startColor { get; set; } = Color.white;
		public Color endColor { get; set; } = Color.white;
		public int numCornerVertices { get; set; }
		public int numCapVertices { get; set; }
		public bool generateLightingData { get; set; }
		public int alignment { get; set; }
		public int textureMode { get; set; }
		public AnimationCurve? widthCurve { get; set; }
		public Gradient? colorGradient { get; set; }

		public void SetPosition(int index, Vector3 position)
		{
			while (_positions.Count <= index)
			{
				_positions.Add(Vector3.zero);
			}
			if (index >= 0)
			{
				_positions[index] = position;
			}
		}

		public Vector3 GetPosition(int index)
		{
			return index >= 0 && index < _positions.Count ? _positions[index] : Vector3.zero;
		}

		public void SetPositions(Vector3[] positions)
		{
			_positions.Clear();
			if (positions != null)
			{
				_positions.AddRange(positions);
			}
		}

		public int GetPositions(Vector3[] positions)
		{
			int count = Math.Min(positions.Length, _positions.Count);
			for (int i = 0; i < count; i++)
			{
				positions[i] = _positions[i];
			}
			return count;
		}

		public void Simplify(float tolerance) { }
		public void BakeMesh(Mesh mesh, bool useTransform = false) { }
	}

	public class TrailRenderer : LineRenderer
	{
		public float time { get; set; } = 5f;
		public float minVertexDistance { get; set; } = 0.1f;
		public bool autodestruct { get; set; }
		public bool emitting { get; set; } = true;
		public int numCornerVerticesTrail { get; set; }
		public void Clear() { positionCount = 0; }
	}

	public class LODGroup : ComponentBase
	{
		public struct LOD
		{
			public float screenRelativeTransitionHeight;
			public Renderer[] renderers;
			public bool fadeTransition;
			public float fadeTransitionWidth;

			public LOD(float screenRelativeTransitionHeight, Renderer[] renderers)
			{
				this.screenRelativeTransitionHeight = screenRelativeTransitionHeight;
				this.renderers = renderers;
				fadeTransition = false;
				fadeTransitionWidth = 0f;
			}
		}

		public enum FadeMode
		{
			Percentage = 0,
			Pixel = 1
		}

		private LOD[] _lods = Array.Empty<LOD>();

		public Vector3 localReferencePoint { get; set; }
		public float size { get; set; } = 1f;
		public FadeMode fadeMode { get; set; } = FadeMode.Percentage;
		public bool animateCrossFading { get; set; }
		public bool crossFadeAnimationAnimatePhysics { get; set; }
		public bool enabled
		{
			get => _enabled;
			set => _enabled = value;
		}
		private bool _enabled = true;

		public void SetLODs(LOD[] lods)
		{
			_lods = lods ?? Array.Empty<LOD>();
		}

		public LOD[] GetLODs()
		{
			return _lods;
		}

		public void RecalculateBounds() { }
		public bool ForceLOD(int index) => false;
		public int GetCurrentLOD() => _lods.Length > 0 ? 0 : -1;
	}

	public class Joint : ComponentBase
	{
		public Rigidbody? connectedBody { get; set; }
		public Vector3 anchor { get; set; }
		public Vector3 connectedAnchor { get; set; }
		public bool autoConfigureConnectedAnchor { get; set; } = true;
		public bool enableCollision { get; set; }
		public bool enablePreprocessing { get; set; } = true;
		public float breakForce { get; set; } = float.PositiveInfinity;
		public float breakTorque { get; set; } = float.PositiveInfinity;
		public float massScale { get; set; } = 1f;
		public float connectedMassScale { get; set; } = 1f;
		public Vector3 currentForce { get; set; }
		public Vector3 currentTorque { get; set; }
	}

	public class SpringJoint : Joint
	{
		public float spring { get; set; } = 10f;
		public float damper { get; set; } = 0.5f;
		public float minDistance { get; set; } = 0f;
		public float maxDistance { get; set; } = 1f;
		public float tolerance { get; set; } = 0.025f;
	}

	public class HingeJoint : Joint
	{
		public Vector3 axis { get; set; } = Vector3.right;
		public Vector3 secondaryAxis { get; set; } = Vector3.up;
		public bool useSpring { get; set; }
		public float spring { get; set; }
		public float damper { get; set; }
		public float targetPosition { get; set; }
		public bool useLimits { get; set; }
		public float minLimit { get; set; }
		public float maxLimit { get; set; }
		public float useMotor { get; set; }
	}

	public class FixedJoint : Joint
	{
	}

	public class CharacterJoint : Joint
	{
)UNITYSRC"
R"UNITYSRC(		public Vector3 axis { get; set; } = Vector3.right;
		public Vector3 swingAxis { get; set; } = Vector3.up;
		public float lowTwistLimit { get; set; }
		public float highTwistLimit { get; set; }
		public float swing1Limit { get; set; }
		public float swing2Limit { get; set; }
		public bool enableProjection { get; set; }
	}

	public class ConfigurableJoint : Joint
	{
		public Vector3 axis { get; set; } = Vector3.right;
		public Vector3 secondaryAxis { get; set; } = Vector3.up;
	}

	public class ControllerColliderHit
	{
		public CharacterController controller { get; set; } = null!;
		public Collider collider { get; set; } = null!;
		public Rigidbody? rigidbody => collider?.attachedRigidbody;
		public GameObject gameObject => collider?.gameObject!;
		public Transform transform => collider?.transform!;
		public Vector3 point { get; set; }
		public Vector3 normal { get; set; }
		public Vector3 moveDirection { get; set; }
		public float moveLength { get; set; }
	}
}

namespace UnityEngine
{
	public enum ParticleSystemSimulationSpace
	{
		Local = 0,
		World = 1,
		Custom = 2
	}

	public enum ParticleSystemScalingMode
	{
		Hierarchy = 0,
		Local = 1,
		Shape = 2
	}

	public enum ParticleSystemStopBehavior
	{
		StopEmittingAndClear = 0,
		StopEmitting = 1
	}

	public enum ParticleSystemStopAction
	{
		None = 0,
		Disable = 1,
		Destroy = 2,
		Callback = 3
	}

	public enum ParticleSystemCullingMode
	{
		Automatic = 0,
		PauseAndCatchup = 1,
		Pause = 2,
		AlwaysSimulate = 3
	}

	public enum ParticleSystemCurveMode
	{
		Constant = 0,
		Curve = 1,
		TwoCurves = 2,
		TwoConstants = 3
	}

	public enum ParticleSystemGradientMode
	{
		Color = 0,
		Gradient = 1,
		TwoColors = 2,
		TwoGradients = 3,
		RandomColor = 4
	}

	public enum ParticleSystemShapeType
	{
		Sphere = 0,
		SphereShell = 1,
		Hemisphere = 2,
		HemisphereShell = 3,
		Cone = 4,
		ConeShell = 5,
		ConeVolume = 6,
		ConeVolumeShell = 7,
		Circle = 8,
		CircleEdge = 9,
		SingleSidedEdge = 10,
		Mesh = 11,
		MeshRenderer = 12,
		SkinnedMeshRenderer = 13,
		Box = 14,
		MeshEdge = 15,
		BoxShell = 16,
		BoxEdge = 17,
		Donut = 18,
		Rectangle = 19,
		Sprite = 20,
		SpriteRenderer = 21
	}

	public enum ParticleSystemRenderMode
	{
		Billboard = 0,
		Stretch = 1,
		HorizontalBillboard = 2,
		VerticalBillboard = 3,
		Mesh = 4,
		None = 5
	}

	public enum ParticleSystemRenderSpace
	{
		View = 0,
		World = 1,
		Local = 2,
		Facing = 3,
		Velocity = 4
	}

	public enum ParticleSystemSortMode
	{
		None = 0,
		Distance = 1,
		OldestInFront = 2,
		YoungestInFront = 3
	}

	public enum ParticleSystemCustomData
	{
		Custom1 = 0,
		Custom2 = 1
	}

	public enum ParticleSystemEmitterVelocityMode
	{
		Transform = 0,
		Rigidbody = 1,
		Custom = 2
	}

	public enum ParticleSystemRingBufferMode
	{
		Disabled = 0,
		PauseUntilReplaced = 1,
		LoopUntilReplaced = 2
	}

	public class ParticleSystemRenderer : Renderer
	{
		public Vector3 pivot { get; set; }
		public ParticleSystemRenderMode renderMode { get; set; } = ParticleSystemRenderMode.Billboard;
		public ParticleSystemSortMode sortMode { get; set; } = ParticleSystemSortMode.None;
		public ParticleSystemRenderSpace alignment { get; set; } = ParticleSystemRenderSpace.View;
		public float sortingFudge { get; set; }
		public float minParticleSize { get; set; }
		public float maxParticleSize { get; set; }
		public float lengthScale { get; set; } = 2f;
		public float velocityScale { get; set; } = 0.1f;
		public float cameraVelocityScale { get; set; } = 0f;
		public float normalDirection { get; set; } = 1f;
		public bool enableGPUInstancing { get; set; }
		public Mesh? mesh { get; set; }
		public Material? trailMaterial { get; set; }
		public int sortingOrder { get; set; }
		public string sortingLayerName { get; set; } = "Default";
		public int maskInteraction { get; set; }
		public bool allowOcclusionWhenDynamic { get; set; } = true;
		public Vector3 localBoundsCenter { get; set; }
		public Vector3 localBoundsSize { get; set; } = Vector3.one;
	}

	public class ParticleSystem : ComponentBase
	{
		public struct MinMaxCurve
		{
			public float constant;
			public float constantMin;
			public float constantMax;
			public AnimationCurve? curve;
			public AnimationCurve? curveMin;
			public AnimationCurve? curveMax;
			public float curveMultiplier;
			public ParticleSystemCurveMode mode;

			public MinMaxCurve(float constant)
			{
				this.constant = constant;
				constantMin = constant;
				constantMax = constant;
				curve = null;
				curveMin = null;
				curveMax = null;
				curveMultiplier = 1f;
				mode = ParticleSystemCurveMode.Constant;
			}

			public MinMaxCurve(float min, float max)
			{
				constant = min;
				constantMin = min;
				constantMax = max;
				curve = null;
				curveMin = null;
				curveMax = null;
				curveMultiplier = 1f;
				mode = ParticleSystemCurveMode.TwoConstants;
			}

			public static implicit operator MinMaxCurve(float value) => new MinMaxCurve(value);
			public static implicit operator float(MinMaxCurve curve) => curve.mode == ParticleSystemCurveMode.TwoConstants ? curve.constantMax : curve.constant;

			public float Evaluate(float time, float lerpFactor = 0.5f)
			{
				if (mode == ParticleSystemCurveMode.TwoConstants)
				{
					return constantMin + (constantMax - constantMin) * lerpFactor;
				}
				if (mode == ParticleSystemCurveMode.Curve && curve != null)
				{
					return curve.Evaluate(time) * curveMultiplier;
				}
				return constant;
			}
		}

		public struct MinMaxGradient
		{
			public Color color;
			public Color colorMin;
			public Color colorMax;
			public Gradient? gradient;
			public ParticleSystemGradientMode mode;

			public MinMaxGradient(Color color)
			{
				this.color = color;
				colorMin = color;
				colorMax = color;
				gradient = null;
				mode = ParticleSystemGradientMode.Color;
			}

			public MinMaxGradient(Color min, Color max)
			{
				color = min;
				colorMin = min;
				colorMax = max;
				gradient = null;
				mode = ParticleSystemGradientMode.TwoColors;
			}

			public MinMaxGradient(Gradient gradient)
			{
				color = Color.white;
				colorMin = Color.white;
				colorMax = Color.white;
				this.gradient = gradient;
				mode = ParticleSystemGradientMode.Gradient;
			}

			public static implicit operator MinMaxGradient(Color value) => new MinMaxGradient(value);
			public static implicit operator MinMaxGradient(Gradient gradient) => new MinMaxGradient(gradient);
			public static implicit operator Color(MinMaxGradient gradient) => gradient.color;

			public Color Evaluate(float time, float lerpFactor = 0.5f)
			{
				if (mode == ParticleSystemGradientMode.TwoColors)
				{
					return new Color(
							colorMin.r + (colorMax.r - colorMin.r) * lerpFactor,
							colorMin.g + (colorMax.g - colorMin.g) * lerpFactor,
							colorMin.b + (colorMax.b - colorMin.b) * lerpFactor,
							colorMin.a + (colorMax.a - colorMin.a) * lerpFactor);
				}
				if (gradient != null)
				{
					return gradient.Evaluate(time);
				}
				return color;
			}
		}

		public struct EmitParams
		{
			public Vector3 position { get; set; }
			public Vector3 velocity { get; set; }
			public float startLifetime { get; set; }
			public float startSize { get; set; }
			public Color32 startColor { get; set; }
			public float rotation { get; set; }
			public float angularVelocity { get; set; }
			public Vector3 startSize3D { get; set; }
			public Vector3 rotation3D { get; set; }
			public Vector3 angularVelocity3D { get; set; }
			public bool applyShapeToPosition { get; set; }
			public Vector3 randomSeed { get; set; }
		}

		public struct Particle
		{
			public Vector3 position { get; set; }
			public Vector3 velocity { get; set; }
			public Vector3 animatedVelocity { get; set; }
			public Vector3 totalVelocity { get; set; }
			public float remainingLifetime { get; set; }
			public float startLifetime { get; set; }
			public Color32 startColor { get; set; }
			public float rotation { get; set; }
			public float angularVelocity { get; set; }
)UNITYSRC"
R"UNITYSRC(			public float startSize { get; set; }
			public Vector3 startSize3D { get; set; }
			public uint randomSeed { get; set; }
			public bool custom1 { get; set; }
			public bool custom2 { get; set; }
		}

		public class MainModule
		{
			public float duration { get; set; } = 5f;
			public bool loop { get; set; } = true;
			public bool prewarm { get; set; }
			public MinMaxCurve startDelay { get; set; } = new MinMaxCurve(0f);
			public MinMaxCurve startLifetime { get; set; } = new MinMaxCurve(5f);
			public MinMaxCurve startSpeed { get; set; } = new MinMaxCurve(5f);
			public MinMaxCurve startSize { get; set; } = new MinMaxCurve(1f);
			public bool startSize3D { get; set; }
			public MinMaxCurve startSizeX { get; set; } = new MinMaxCurve(1f);
			public MinMaxCurve startSizeY { get; set; } = new MinMaxCurve(1f);
			public MinMaxCurve startSizeZ { get; set; } = new MinMaxCurve(1f);
			public float startSizeXMultiplier { get; set; } = 1f;
			public float startSizeYMultiplier { get; set; } = 1f;
			public float startSizeZMultiplier { get; set; } = 1f;
			public MinMaxGradient startColor { get; set; } = new MinMaxGradient(Color.white);
			public MinMaxCurve gravityModifier { get; set; } = new MinMaxCurve(0f);
			public ParticleSystemSimulationSpace simulationSpace { get; set; } = ParticleSystemSimulationSpace.Local;
			public Transform? customSimulationSpace { get; set; }
			public float simulationSpeed { get; set; } = 1f;
			public bool useUnscaledTime { get; set; }
			public bool playOnAwake { get; set; } = true;
			public int maxParticles { get; set; } = 1000;
			public MinMaxCurve startRotation { get; set; } = new MinMaxCurve(0f);
			public bool startRotation3D { get; set; }
			public ParticleSystemScalingMode scalingMode { get; set; } = ParticleSystemScalingMode.Local;
			public bool flipRotation { get; set; }
			public ParticleSystemStopAction stopAction { get; set; } = ParticleSystemStopAction.None;
			public ParticleSystemCullingMode cullingMode { get; set; } = ParticleSystemCullingMode.Automatic;
			public ParticleSystemRingBufferMode ringBufferMode { get; set; } = ParticleSystemRingBufferMode.Disabled;
			public int ringBufferLoopRange { get; set; }
			public ParticleSystemEmitterVelocityMode emitterVelocityMode { get; set; } = ParticleSystemEmitterVelocityMode.Transform;
		}

		public class EmissionModule
		{
			public bool enabled { get; set; } = true;
			public MinMaxCurve rateOverTime { get; set; } = new MinMaxCurve(10f);
			public MinMaxCurve rateOverDistance { get; set; } = new MinMaxCurve(0f);
			public float rateOverTimeMultiplier
			{
				get => (float)rateOverTime;
				set => rateOverTime = new MinMaxCurve(value);
			}
			public float rateOverDistanceMultiplier
			{
				get => (float)rateOverDistance;
				set => rateOverDistance = new MinMaxCurve(value);
			}
			public int burstCount { get; set; }
			public void SetBurst(int index, Burst burst) { }
			public void SetBursts(Burst[] bursts) { burstCount = bursts?.Length ?? 0; }
			public int GetBursts(Burst[] bursts) => 0;
			public void SetBursts(Burst[] bursts, int size) { burstCount = size; }
			public void GetBursts(Burst[] bursts, int size) { }
			public void AddBursts(Burst[] bursts) { }
		}

		public struct Burst
		{
			public float time { get; set; }
			public MinMaxCurve count { get; set; }
			public int cycleCount { get; set; }
			public float repeatInterval { get; set; }
			public float probability { get; set; }
			public short minCount { get; set; }
			public short maxCount { get; set; }
		}

		public class ShapeModule
		{
			public bool enabled { get; set; } = true;
			public ParticleSystemShapeType shapeType { get; set; } = ParticleSystemShapeType.Sphere;
			public float angle { get; set; } = 25f;
			public float radius { get; set; } = 1f;
			public float radiusThickness { get; set; } = 1f;
			public Vector3 scale { get; set; } = Vector3.one;
			public Vector3 position { get; set; }
			public Vector3 rotation { get; set; }
			public Vector3 box { get; set; } = Vector3.one;
			public bool alignToDirection { get; set; }
			public bool randomDirectionAmount { get; set; }
			public float sphericalDirectionAmount { get; set; }
			public float arc { get; set; } = 360f;
			public float length { get; set; } = 5f;
			public float donutRadius { get; set; } = 0.2f;
			public Mesh? mesh { get; set; }
			public MeshRenderer? meshRenderer { get; set; }
			public SkinnedMeshRenderer? skinnedMeshRenderer { get; set; }
			public Sprite? sprite { get; set; }
			public SpriteRenderer? spriteRenderer { get; set; }
			public bool useMeshColors { get; set; } = true;
			public bool textureUVChannel { get; set; }
			public int meshShapeType { get; set; }
		}

		public class ColorOverLifetimeModule { public bool enabled { get; set; } public MinMaxGradient color { get; set; } = new MinMaxGradient(Color.white); }
		public class SizeOverLifetimeModule { public bool enabled { get; set; } public MinMaxCurve size { get; set; } = new MinMaxCurve(1f); public MinMaxCurve x { get; set; } = new MinMaxCurve(1f); public MinMaxCurve y { get; set; } = new MinMaxCurve(1f); public MinMaxCurve z { get; set; } = new MinMaxCurve(1f); public bool separateAxes { get; set; } }
		public class RotationOverLifetimeModule { public bool enabled { get; set; } public MinMaxCurve z { get; set; } = new MinMaxCurve(0f); }
		public class VelocityOverLifetimeModule { public bool enabled { get; set; } public MinMaxCurve x { get; set; } public MinMaxCurve y { get; set; } public MinMaxCurve z { get; set; } public MinMaxCurve speedModifier { get; set; } = new MinMaxCurve(1f); public ParticleSystemSimulationSpace space { get; set; } = ParticleSystemSimulationSpace.Local; public bool orbitalX { get; set; } public bool orbitalY { get; set; } public bool orbitalZ { get; set; } }
		public class LimitVelocityOverLifetimeModule { public bool enabled { get; set; } public MinMaxCurve limit { get; set; } = new MinMaxCurve(1f); }
		public class ForceOverLifetimeModule { public bool enabled { get; set; } public MinMaxCurve x { get; set; } public MinMaxCurve y { get; set; } public MinMaxCurve z { get; set; } public ParticleSystemSimulationSpace space { get; set; } }
		public class InheritVelocityModule { public bool enabled { get; set; } public MinMaxCurve curve { get; set; } }
		public class NoiseModule { public bool enabled { get; set; } public MinMaxCurve strength { get; set; } public float frequency { get; set; } = 0.5f; public float scrollSpeed { get; set; } public int octaveCount { get; set; } = 1; public int quality { get; set; } }
		public class CollisionModule { public bool enabled { get; set; } public int type { get; set; } public int mode { get; set; } public float bounce { get; set; } public float dampen { get; set; } }
		public class TriggerModule { public bool enabled { get; set; } }
		public class SubEmittersModule { public int enabled { get; set; } public int subEmittersCount => 0; public void AddSubEmitter(ParticleSystem subEmitter, int type, int properties, bool emitProbability) { } }
		public class TextureSheetAnimationModule { public bool enabled { get; set; } public int numTilesX { get; set; } = 1; public int numTilesY { get; set; } = 1; public int animation { get; set; } public int frameOverTimeMode { get; set; } public MinMaxCurve frameOverTime { get; set; } public MinMaxCurve startFrame { get; set; } public int cycleCount { get; set; } = 1; public int spriteCount { get; set; } public void SetSprite(int index, Sprite? sprite) { if (sprite != null && index >= spriteCount) { spriteCount = index + 1; } } }
		public class LightsModule { public bool enabled { get; set; } public float ratio { get; set; } }
		public class TrailModule { public bool enabled { get; set; } public float time { get; set; } = 0.5f; public float width { get; set; } = 1f; public MinMaxCurve widthCurve { get; set; } = new MinMaxCurve(1f); public float ratio { get; set; } = 1f; }
)UNITYSRC"
R"UNITYSRC(		public class CustomDataModule { public bool enabled { get; set; } public void SetColor(ParticleSystemCustomData stream, Color color) { } public void SetVector(ParticleSystemCustomData stream, Vector3 vector) { } }
		public class RotationBySpeedModule { public bool enabled { get; set; } }
		public class SizeBySpeedModule { public bool enabled { get; set; } }
		public class ColorBySpeedModule { public bool enabled { get; set; } }
		public class ExternalForcesModule { public bool enabled { get; set; } }
		public class LifetimeByEmitterSpeedModule { public bool enabled { get; set; } }

		private readonly MainModule _main = new MainModule();
		private readonly EmissionModule _emission = new EmissionModule();
		private readonly ShapeModule _shape = new ShapeModule();
		private readonly ColorOverLifetimeModule _colorOverLifetime = new ColorOverLifetimeModule();
		private readonly SizeOverLifetimeModule _sizeOverLifetime = new SizeOverLifetimeModule();
		private readonly RotationOverLifetimeModule _rotationOverLifetime = new RotationOverLifetimeModule();
		private readonly VelocityOverLifetimeModule _velocityOverLifetime = new VelocityOverLifetimeModule();
		private readonly LimitVelocityOverLifetimeModule _limitVelocityOverLifetime = new LimitVelocityOverLifetimeModule();
		private readonly ForceOverLifetimeModule _forceOverLifetime = new ForceOverLifetimeModule();
		private readonly InheritVelocityModule _inheritVelocity = new InheritVelocityModule();
		private readonly NoiseModule _noise = new NoiseModule();
		private readonly CollisionModule _collision = new CollisionModule();
		private readonly TriggerModule _trigger = new TriggerModule();
		private readonly SubEmittersModule _subEmitters = new SubEmittersModule();
		private readonly TextureSheetAnimationModule _textureSheetAnimation = new TextureSheetAnimationModule();
		private readonly LightsModule _lights = new LightsModule();
		private readonly TrailModule _trails = new TrailModule();
		private readonly CustomDataModule _customData = new CustomDataModule();
		private readonly RotationBySpeedModule _rotationBySpeed = new RotationBySpeedModule();
		private readonly SizeBySpeedModule _sizeBySpeed = new SizeBySpeedModule();
		private readonly ColorBySpeedModule _colorBySpeed = new ColorBySpeedModule();
		private readonly ExternalForcesModule _externalForces = new ExternalForcesModule();
		private readonly LifetimeByEmitterSpeedModule _lifetimeByEmitterSpeed = new LifetimeByEmitterSpeedModule();
		private readonly List<Particle> _particles = new List<Particle>();

		private bool _isPlaying = true;
		private bool _isEmitting = true;
		private bool _isPaused;
		private float _time;

		public bool loop { get => _main.loop; set => _main.loop = value; }
		public bool playOnAwake { get => _main.playOnAwake; set => _main.playOnAwake = value; }
		public float duration { get => _main.duration; set => _main.duration = value; }
		public MainModule main => _main;
		public EmissionModule emission => _emission;
		public ShapeModule shape => _shape;
		public ColorOverLifetimeModule colorOverLifetime => _colorOverLifetime;
		public SizeOverLifetimeModule sizeOverLifetime => _sizeOverLifetime;
		public RotationOverLifetimeModule rotationOverLifetime => _rotationOverLifetime;
		public VelocityOverLifetimeModule velocityOverLifetime => _velocityOverLifetime;
		public LimitVelocityOverLifetimeModule limitVelocityOverLifetime => _limitVelocityOverLifetime;
		public ForceOverLifetimeModule forceOverLifetime => _forceOverLifetime;
		public InheritVelocityModule inheritVelocity => _inheritVelocity;
		public NoiseModule noise => _noise;
		public CollisionModule collision => _collision;
		public TriggerModule trigger => _trigger;
		public SubEmittersModule subEmitters => _subEmitters;
		public TextureSheetAnimationModule textureSheetAnimation => _textureSheetAnimation;
		public LightsModule lights => _lights;
		public TrailModule trails => _trails;
		public CustomDataModule customData => _customData;
		public RotationBySpeedModule rotationBySpeed => _rotationBySpeed;
		public SizeBySpeedModule sizeBySpeed => _sizeBySpeed;
		public ColorBySpeedModule colorBySpeed => _colorBySpeed;
		public ExternalForcesModule externalForces => _externalForces;
		public LifetimeByEmitterSpeedModule lifetimeByEmitterSpeed => _lifetimeByEmitterSpeed;

		private Godot.CpuParticles3D? _godotParticles;

		public bool isPlaying => _isPlaying;
		public bool isEmitting => _isEmitting;
		public bool isStopped => !_isPlaying && !_isEmitting;
		public bool isPaused => _isPaused;
		public float time { get => _time; set => _time = value; }
		public int particleCount => _particles.Count;
		public uint randomSeed { get; set; }
		public bool useAutoRandomSeed { get; set; } = true;
		public bool isPlayingOrStopped => !_isPlaying;

		private Godot.CpuParticles3D? EnsureGodotParticles()
		{
			if (_godotParticles != null)
			{
				return _godotParticles;
			}
			Node? host = gameObject?.godot;
			if (host == null)
			{
				return null;
			}
			_godotParticles = new Godot.CpuParticles3D
			{
				Emitting = _isPlaying && _isEmitting,
				OneShot = !_main.loop,
				Lifetime = Math.Max(0.01, (float)_main.startLifetime),
				Amount = Math.Min(4096, Math.Max(1, _main.maxParticles)),
				LocalCoords = _main.simulationSpace == ParticleSystemSimulationSpace.Local
			};
			host.CallDeferred(Node.MethodName.AddChild, _godotParticles);
			return _godotParticles;
		}

		private void SyncGodotParticles()
		{
			if (_godotParticles == null)
			{
				return;
			}
			_godotParticles.Emitting = _isPlaying && _isEmitting && !_isPaused;
			_godotParticles.OneShot = !_main.loop;
			_godotParticles.Lifetime = Math.Max(0.01, (float)_main.startLifetime);
			_godotParticles.Amount = Math.Min(4096, Math.Max(1, _main.maxParticles));
			_godotParticles.LocalCoords = _main.simulationSpace == ParticleSystemSimulationSpace.Local;
		}

		public void Play(bool withChildren = true)
		{
			_isPlaying = true;
			_isEmitting = true;
			_isPaused = false;
			_time = 0f;
			EnsureGodotParticles();
			SyncGodotParticles();
		}

		public void Stop(bool withChildren = true, ParticleSystemStopBehavior stopBehavior = ParticleSystemStopBehavior.StopEmittingAndClear)
		{
			_isPlaying = false;
			_isEmitting = false;
			_isPaused = false;
			if (stopBehavior == ParticleSystemStopBehavior.StopEmittingAndClear)
			{
				_particles.Clear();
				_time = 0f;
			}
			SyncGodotParticles();
		}

		public void Pause(bool withChildren = true)
		{
			_isPaused = true;
			SyncGodotParticles();
		}

		public void Clear(bool withChildren = true)
		{
			_particles.Clear();
			_time = 0f;
		}

		public void Simulate(float t, bool withChildren = true, bool restart = true, bool fixedTimeStep = true)
		{
			if (restart)
			{
				_time = 0f;
			}
			_time += t;
		}

		public void Emit(int count)
		{
			for (int i = 0; i < count; i++)
			{
				_particles.Add(default);
			}
		}

		public void Emit(EmitParams emitParams, int count)
		{
			for (int i = 0; i < count; i++)
			{
				Particle particle = default;
				particle.position = emitParams.position;
				particle.velocity = emitParams.velocity;
				particle.startLifetime = emitParams.startLifetime;
				particle.startSize = emitParams.startSize;
				particle.startColor = emitParams.startColor;
				_particles.Add(particle);
			}
		}

		public int GetParticles(Particle[] particles) => GetParticles(particles, particles?.Length ?? 0);
		public int GetParticles(Particle[] particles, int size)
		{
			if (particles == null)
			{
				return 0;
			}
			int count = Math.Min(size, Math.Min(particles.Length, _particles.Count));
			for (int i = 0; i < count; i++)
			{
				particles[i] = _particles[i];
			}
			return count;
		}
		public int GetParticles(List<Particle> particles)
		{
			if (particles == null)
			{
				return 0;
			}
			particles.Clear();
			particles.AddRange(_particles);
			return _particles.Count;
		}
		public void SetParticles(Particle[] particles, int size)
		{
)UNITYSRC"
R"UNITYSRC(			_particles.Clear();
			if (particles != null)
			{
				for (int i = 0; i < size && i < particles.Length; i++)
				{
					_particles.Add(particles[i]);
				}
			}
		}
		public void SetParticles(Particle[] particles) => SetParticles(particles, particles?.Length ?? 0);
		public bool IsAlive(bool withChildren = true) => _isPlaying && (_particles.Count > 0 || _isEmitting);
		public int GetCustomParticleData(List<Vector4> customData, ParticleSystemCustomData streamIndex) => 0;
		public void SetCustomParticleData(List<Vector4> customData, ParticleSystemCustomData streamIndex) { }
	}
}

namespace UnityEngine
{
	public enum ReflectionProbeMode
	{
		Baked = 0,
		Realtime = 1,
		Custom = 2
	}

	public enum ReflectionProbeRefreshMode
	{
		OnAwake = 0,
		EveryFrame = 1,
		ViaScripting = 2
	}

	public enum ReflectionProbeTimeSlicingMode
	{
		AllFacesAtOnce = 0,
		IndividualFaces = 1,
		NoTimeSlicing = 2
	}

	public enum ReflectionProbeBlendInfo
	{
		None = 0
	}

	public class ReflectionProbe : ComponentBase
	{
		public Vector3 center { get; set; } = Vector3.zero;
		public Vector3 size { get; set; } = Vector3.one;
		public float intensity { get; set; } = 1f;
		public float importance { get; set; } = 1f;
		public float blendDistance { get; set; } = 1f;
		public float nearClipPlane { get; set; } = 0.3f;
		public float farClipPlane { get; set; } = 1000f;
		public int resolution { get; set; } = 128;
		public int cullingMask { get; set; } = -1;
		public int importanceInt { get; set; } = 1;
		public bool boxProjection { get; set; }
		public bool hdr { get; set; } = true;
		public Color backgroundColor { get; set; } = Color.black;
		public ReflectionProbeMode mode { get; set; } = ReflectionProbeMode.Baked;
		public ReflectionProbeRefreshMode refreshMode { get; set; } = ReflectionProbeRefreshMode.OnAwake;
		public ReflectionProbeTimeSlicingMode timeSlicingMode { get; set; } = ReflectionProbeTimeSlicingMode.AllFacesAtOnce;
		public int RenderProbe() => 0;
		public void SetTexture(Texture? texture) { }
	}
}

namespace UnityEngine
{
	/// <summary>
	/// Renders a skinned mesh. The compatibility layer stores the Unity skinning
	/// state and mirrors the shared mesh/material onto the wrapped node's
	/// MeshInstance3D when one exists.
	/// </summary>
	public class SkinnedMeshRenderer : Renderer
	{
		private Transform[] _bones = Array.Empty<Transform>();
		private Transform? _rootBone;
		private Mesh? _sharedMesh;
		private readonly Dictionary<int, float> _blendShapeWeights = new Dictionary<int, float>();

		public Transform[] bones
		{
			get => _bones;
			set => _bones = value ?? Array.Empty<Transform>();
		}

		public Transform? rootBone
		{
			get => _rootBone;
			set => _rootBone = value;
		}

		public Mesh? sharedMesh
		{
			get => _sharedMesh;
			set => _sharedMesh = value;
		}

		public Mesh? mesh
		{
			get => _sharedMesh;
			set => _sharedMesh = value;
		}

		public bool updateWhenOffscreen { get; set; }
		public bool forceMatrixRecalculationPerRender { get; set; }
		public bool skinnedMotionVectors { get; set; } = true;
		public float quality { get; set; } = 1f;
		public Bounds localBounds { get; set; } = new Bounds(Vector3.zero, Vector3.one);

		public float GetBlendShapeWeight(int index)
		{
			return _blendShapeWeights.TryGetValue(index, out float weight) ? weight : 0f;
		}

		public void SetBlendShapeWeight(int index, float value)
		{
			_blendShapeWeights[index] = value;
			if (gameObject?.godot is Godot.MeshInstance3D meshInstance && _sharedMesh != null)
			{
				Godot.Mesh godotMesh = _sharedMesh.GetGodotMesh();
				if (godotMesh is Godot.ArrayMesh arrayMesh)
				{
					int blendShapeCount = arrayMesh.GetBlendShapeCount();
					if (index >= 0 && index < blendShapeCount)
					{
						meshInstance.SetBlendShapeValue(index, value / 100f);
					}
				}
			}
		}

		public void BakeMesh(Mesh mesh, bool useScale = false)
		{
			if (mesh != null && _sharedMesh != null)
			{
				mesh.CopyFrom(_sharedMesh);
			}
		}

		public void BakeMesh(Mesh mesh, bool useScale, bool bakeAnimations)
		{
			BakeMesh(mesh, useScale);
		}
	}
}

namespace UnityEngine
{
	public class TerrainLayer : Object
	{
		public Texture2D? diffuseTexture { get; set; }
		public Texture2D? normalMapTexture { get; set; }
		public Texture2D? maskMap { get; set; }
		public Vector2 tileSize { get; set; } = new Vector2(10f, 10f);
		public Vector2 tileOffset { get; set; }
		public Color diffuseRemapMin { get; set; } = Color.white;
		public Color diffuseRemapMax { get; set; } = Color.white;
		public Color specularRemapMin { get; set; } = Color.white;
		public Color specularRemapMax { get; set; } = Color.white;
		public float smoothness { get; set; } = 0.5f;
		public float metallic { get; set; }
		public float normalScale { get; set; } = 1f;
	}

	public struct TreePrototype
	{
		public GameObject? prefab { get; set; }
		public float bendFactor { get; set; }
		public float navMeshLod { get; set; }
		public int prototypeIndex { get; set; }
	}

	public struct TreeInstance
	{
		public Vector3 position { get; set; }
		public float widthScale { get; set; }
		public float heightScale { get; set; }
		public Color color { get; set; }
		public Color lightmapColor { get; set; }
		public float rotation { get; set; }
		public int prototypeIndex { get; set; }
	}

	public class DetailPrototype
	{
		public GameObject? prototype { get; set; }
		public Texture2D? prototypeTexture { get; set; }
		public float minWidth { get; set; } = 1f;
		public float maxWidth { get; set; } = 2f;
		public float minHeight { get; set; } = 1f;
		public float maxHeight { get; set; } = 2f;
		public float noiseSpread { get; set; } = 0.1f;
		public Color healthyColor { get; set; } = Color.white;
		public Color dryColor { get; set; } = Color.white;
		public int renderMode { get; set; }
		public bool usePrototypeMesh { get; set; }
	}

	public class TerrainData : Object
	{
		private Vector3 _size = new Vector3(1000f, 600f, 1000f);
		private int _heightmapResolution = 513;
		private int _alphamapResolution = 512;
		private float[,]? _heights;
		private float[,,]? _alphamaps;
		private TerrainLayer[] _terrainLayers = Array.Empty<TerrainLayer>();
		private TreePrototype[] _treePrototypes = Array.Empty<TreePrototype>();
		private TreeInstance[] _treeInstances = Array.Empty<TreeInstance>();
		private DetailPrototype[] _detailPrototypes = Array.Empty<DetailPrototype>();

		public Vector3 size
		{
			get => _size;
			set => _size = value;
		}

		public int heightmapResolution
		{
			get => _heightmapResolution;
			set
			{
				_heightmapResolution = Mathf.Max(2, value);
				_heights = null;
			}
		}

		public int heightmapWidth => _heightmapResolution;
		public int heightmapHeight => _heightmapResolution;

		public int alphamapWidth => _alphamapResolution;
		public int alphamapHeight => _alphamapResolution;
		public int alphamapLayers => Mathf.Max(1, _terrainLayers.Length);

		public TerrainLayer[] terrainLayers
		{
			get => _terrainLayers;
			set => _terrainLayers = value ?? Array.Empty<TerrainLayer>();
		}

		public TreePrototype[] treePrototypes
		{
			get => _treePrototypes;
			set => _treePrototypes = value ?? Array.Empty<TreePrototype>();
		}

		public TreeInstance[] treeInstances
		{
			get => _treeInstances;
			set => _treeInstances = value ?? Array.Empty<TreeInstance>();
		}

		public DetailPrototype[] detailPrototypes
		{
			get => _detailPrototypes;
			set => _detailPrototypes = value ?? Array.Empty<DetailPrototype>();
		}

		public int treeInstanceCount => _treeInstances.Length;
		public int detailWidth => _alphamapResolution;
		public int detailHeight => _alphamapResolution;

		private float[,] EnsureHeights()
		{
			if (_heights == null || _heights.GetLength(0) != _heightmapResolution || _heights.GetLength(1) != _heightmapResolution)
			{
				_heights = new float[_heightmapResolution, _heightmapResolution];
			}
			return _heights;
		}

		private float[,,] EnsureAlphamaps()
		{
			int layers = Mathf.Max(1, _terrainLayers.Length);
)UNITYSRC"
R"UNITYSRC(			if (_alphamaps == null || _alphamaps.GetLength(0) != _alphamapResolution || _alphamaps.GetLength(1) != _alphamapResolution || _alphamaps.GetLength(2) != layers)
			{
				_alphamaps = new float[_alphamapResolution, _alphamapResolution, layers];
				for (int y = 0; y < _alphamapResolution; y++)
				{
					for (int x = 0; x < _alphamapResolution; x++)
					{
						_alphamaps[y, x, 0] = 1f;
					}
				}
			}
			return _alphamaps;
		}

		public float GetHeight(int x, int y)
		{
			float[,] heights = EnsureHeights();
			x = Mathf.Clamp(x, 0, _heightmapResolution - 1);
			y = Mathf.Clamp(y, 0, _heightmapResolution - 1);
			return heights[y, x] * _size.y;
		}

		public float GetInterpolatedHeight(float x, float y)
		{
			float[,] heights = EnsureHeights();
			x = Mathf.Clamp01(x) * (_heightmapResolution - 1);
			y = Mathf.Clamp01(y) * (_heightmapResolution - 1);
			int x0 = Mathf.FloorToInt(x);
			int y0 = Mathf.FloorToInt(y);
			int x1 = Mathf.Min(x0 + 1, _heightmapResolution - 1);
			int y1 = Mathf.Min(y0 + 1, _heightmapResolution - 1);
			float tx = x - x0;
			float ty = y - y0;
			float h00 = heights[y0, x0];
			float h10 = heights[y0, x1];
			float h01 = heights[y1, x0];
			float h11 = heights[y1, x1];
			float h0 = h00 + (h10 - h00) * tx;
			float h1 = h01 + (h11 - h01) * tx;
			return (h0 + (h1 - h0) * ty) * _size.y;
		}

		public Vector3 GetInterpolatedNormal(float x, float y)
		{
			float[,] heights = EnsureHeights();
			x = Mathf.Clamp01(x);
			y = Mathf.Clamp01(y);
			int ix = Mathf.Clamp(Mathf.RoundToInt(x * (_heightmapResolution - 1)), 1, _heightmapResolution - 2);
			int iy = Mathf.Clamp(Mathf.RoundToInt(y * (_heightmapResolution - 1)), 1, _heightmapResolution - 2);
			float stepX = _size.x / Mathf.Max(1, _heightmapResolution - 1);
			float stepZ = _size.z / Mathf.Max(1, _heightmapResolution - 1);
			float dx = (heights[iy, ix + 1] - heights[iy, ix - 1]) * _size.y / (2f * stepX);
			float dz = (heights[iy + 1, ix] - heights[iy - 1, ix]) * _size.y / (2f * stepZ);
			return new Vector3(-dx, 1f, -dz).normalized;
		}

		public float[,] GetHeights(int xBase, int yBase, int width, int height)
		{
			float[,] source = EnsureHeights();
			float[,] result = new float[height, width];
			for (int y = 0; y < height; y++)
			{
				for (int x = 0; x < width; x++)
				{
					int sx = Mathf.Clamp(xBase + x, 0, _heightmapResolution - 1);
					int sy = Mathf.Clamp(yBase + y, 0, _heightmapResolution - 1);
					result[y, x] = source[sy, sx];
				}
			}
			return result;
		}

		public void SetHeights(int xBase, int yBase, float[,] heights)
		{
			if (heights == null)
			{
				return;
			}
			float[,] destination = EnsureHeights();
			int height = heights.GetLength(0);
			int width = heights.GetLength(1);
			for (int y = 0; y < height; y++)
			{
				for (int x = 0; x < width; x++)
				{
					int dx = xBase + x;
					int dy = yBase + y;
					if (dx >= 0 && dx < _heightmapResolution && dy >= 0 && dy < _heightmapResolution)
					{
						destination[dy, dx] = Mathf.Clamp01(heights[y, x]);
					}
				}
			}
		}

		public float[,,] GetAlphamaps(int x, int y, int width, int height)
		{
			float[,,] source = EnsureAlphamaps();
			int layers = source.GetLength(2);
			float[,,] result = new float[height, width, layers];
			for (int ly = 0; ly < height; ly++)
			{
				for (int lx = 0; lx < width; lx++)
				{
					for (int l = 0; l < layers; l++)
					{
						int sx = Mathf.Clamp(x + lx, 0, _alphamapResolution - 1);
						int sy = Mathf.Clamp(y + ly, 0, _alphamapResolution - 1);
						result[ly, lx, l] = source[sy, sx, l];
					}
				}
			}
			return result;
		}

		public void SetAlphamaps(int x, int y, float[,,] maps)
		{
			if (maps == null)
			{
				return;
			}
			float[,,] destination = EnsureAlphamaps();
			int height = maps.GetLength(0);
			int width = maps.GetLength(1);
			int layers = Mathf.Min(maps.GetLength(2), destination.GetLength(2));
			for (int ly = 0; ly < height; ly++)
			{
				for (int lx = 0; lx < width; lx++)
				{
					for (int l = 0; l < layers; l++)
					{
						int dx = x + lx;
						int dy = y + ly;
						if (dx >= 0 && dx < _alphamapResolution && dy >= 0 && dy < _alphamapResolution)
						{
							destination[dy, dx, l] = maps[ly, lx, l];
						}
					}
				}
			}
		}

		public int[,] GetDetailLayer(int xBase, int yBase, int width, int height, int layer)
		{
			return new int[height, width];
		}

		public void SetDetailLayer(int xBase, int yBase, int layer, int[,] details) { }
		public float GetSteepness(float x, float y) => 0f;
		public Vector3 GetInterpolatedNormal(float x, float y, bool unused) => GetInterpolatedNormal(x, y);
	}

	public class TerrainCollider : Collider
	{
		public TerrainData? terrainData { get; set; }
	}

	public class Terrain : ComponentBase
	{
		private static readonly List<Terrain> _allTerrains = new List<Terrain>();

		private TerrainData _terrainData = new TerrainData();

		public TerrainData terrainData
		{
			get => _terrainData;
			set => _terrainData = value ?? new TerrainData();
		}

		public static Terrain? activeTerrain => _allTerrains.Count > 0 ? _allTerrains[0] : null;
		public static Terrain[] activeTerrains => _allTerrains.ToArray();

		public float basemapDistance { get; set; } = 1000f;
		public float heightmapPixelError { get; set; } = 5f;
		public int heightmapMaximumLOD { get; set; }
		public bool drawInstanced { get; set; }
		public bool drawHeightmap { get; set; } = true;
		public bool allowAutoConnect { get; set; } = true;
		public float treeDistance { get; set; } = 5000f;
		public float treeBillboardDistance { get; set; } = 250f;
		public float treeCrossFadeLength { get; set; } = 50f;
		public int treeMaximumFullLODCount { get; set; } = 50;
		public float detailObjectDistance { get; set; } = 80f;
		public float detailObjectDensity { get; set; } = 1f;
		public float collectDetailPatches { get; set; }
		public int preserveTreePrototypeLayers { get; set; }
		public Terrain? leftNeighbor { get; set; }
		public Terrain? rightNeighbor { get; set; }
		public Terrain? topNeighbor { get; set; }
		public Terrain? bottomNeighbor { get; set; }

		public override void Init()
		{
			if (!_allTerrains.Contains(this))
			{
				_allTerrains.Add(this);
			}
		}

		public void OnDestroy()
		{
			_allTerrains.Remove(this);
		}

		public float SampleHeight(Vector3 worldPosition)
		{
			Vector3 position = transform.position;
			Vector3 size = terrainData.size;
			float u = size.x > 0f ? (worldPosition.x - position.x) / size.x : 0f;
			float v = size.z > 0f ? (worldPosition.z - position.z) / size.z : 0f;
			return terrainData.GetInterpolatedHeight(u, v) + position.y;
		}

		public void SampleHeight(Vector3 worldPosition, out float height, out Vector3 normal)
		{
			height = SampleHeight(worldPosition);
			Vector3 position = transform.position;
			Vector3 size = terrainData.size;
			float u = size.x > 0f ? (worldPosition.x - position.x) / size.x : 0f;
			float v = size.z > 0f ? (worldPosition.z - position.z) / size.z : 0f;
			normal = terrainData.GetInterpolatedNormal(u, v);
		}

		public Vector3 GetPosition()
		{
			return transform.position;
		}

		public static GameObject CreateTerrainGameObject(TerrainData assignTerrain)
		{
			GameObject gameObject = new GameObject("Terrain");
			Terrain terrain = gameObject.AddComponent<Terrain>();
			terrain.terrainData = assignTerrain ?? new TerrainData();
			TerrainCollider collider = gameObject.AddComponent<TerrainCollider>();
			collider.terrainData = terrain.terrainData;
			return gameObject;
		}

		public void Flush() { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/Rigidbody.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Physics body wrapper around the Godot <see cref="RigidBody3D"/> created
	/// by the Unity importer for GameObjects with a Rigidbody component.
	/// </summary>
	public class Rigidbody : ComponentBase
	{
		private Vector3 _velocity = Vector3.zero;
		private Vector3 _angularVelocity = Vector3.zero;
		private float _mass = 1f;
		private float _drag = 0f;
		private float _angularDrag = 0.05f;
		private bool _useGravity = true;
		private bool _isKinematic = false;

		private RigidBody3D? GodotBody => gameObject?.godot as RigidBody3D;

		public Vector3 velocity
		{
			get => GodotBody != null ? Transform.FromGodotDirection(GodotBody.LinearVelocity) : _velocity;
			set
			{
				_velocity = value;
				if (GodotBody != null)
				{
					GodotBody.LinearVelocity = Transform.ToGodotDirection(value);
				}
			}
		}

		public Vector3 linearVelocity
		{
			get => velocity;
			set => velocity = value;
		}

		public float linearDamping
		{
			get => drag;
			set => drag = value;
		}

		public float angularDamping
		{
			get => angularDrag;
			set => angularDrag = value;
		}

		public Vector3 angularVelocity
		{
			get => GodotBody != null ? new Vector3(GodotBody.AngularVelocity.X, GodotBody.AngularVelocity.Y, GodotBody.AngularVelocity.Z) : _angularVelocity;
			set
			{
				_angularVelocity = value;
				if (GodotBody != null)
				{
					GodotBody.AngularVelocity = value;
				}
			}
		}

		public float mass
		{
			get => GodotBody != null ? GodotBody.Mass : _mass;
			set
			{
				_mass = value;
				if (GodotBody != null)
				{
					GodotBody.Mass = value;
				}
			}
		}

		public float drag
		{
			get => GodotBody != null ? GodotBody.LinearDamp : _drag;
			set
			{
				_drag = value;
				if (GodotBody != null)
				{
					GodotBody.LinearDamp = value;
				}
			}
		}

		public float angularDrag
		{
			get => GodotBody != null ? GodotBody.AngularDamp : _angularDrag;
			set
			{
				_angularDrag = value;
				if (GodotBody != null)
				{
					GodotBody.AngularDamp = value;
				}
			}
		}

		public bool useGravity
		{
			get => _useGravity;
			set
			{
				_useGravity = value;
				if (GodotBody != null)
				{
					GodotBody.GravityScale = value ? 1f : 0f;
				}
			}
		}

		public bool isKinematic
		{
			get => _isKinematic;
			set
			{
				_isKinematic = value;
				if (GodotBody != null)
				{
					GodotBody.Freeze = value;
				}
			}
		}

		public RigidbodyConstraints constraints { get; set; } = RigidbodyConstraints.None;
		public CollisionDetectionMode collisionDetectionMode { get; set; } = CollisionDetectionMode.Discrete;
		public RigidbodyInterpolation interpolation { get; set; } = RigidbodyInterpolation.None;
		public bool freezeRotation { get; set; }
		public bool freezePosition { get; set; }
		public Vector3 centerOfMass { get; set; } = Vector3.zero;
		public Vector3 worldCenterOfMass => transform.position;
		public bool detectCollisions { get; set; } = true;
		public float maxDepenetrationVelocity { get; set; } = 10f;
		public float sleepThreshold { get; set; } = 0.005f;

		public Vector3 position
		{
			get => transform.position;
			set => transform.position = value;
		}

		public Quaternion rotation
		{
			get => transform.rotation;
			set => transform.rotation = value;
		}

		public override void Init()
		{
			if (GodotBody != null)
			{
				GodotBody.Mass = _mass;
				GodotBody.LinearDamp = _drag;
				GodotBody.AngularDamp = _angularDrag;
				GodotBody.GravityScale = _useGravity ? 1f : 0f;
				GodotBody.Freeze = _isKinematic;
			}
		}

		private Vector3 ForceScale(ForceMode mode)
		{
			switch (mode)
			{
				case ForceMode.Acceleration:
				case ForceMode.VelocityChange:
					return Vector3.one;
				case ForceMode.Impulse:
					return Vector3.one * (1f / Mathf.Max(mass, 0.0001f));
				default:
					return Vector3.one * Time.deltaTime;
			}
		}

		public void AddForce(Vector3 force, ForceMode mode = ForceMode.Force)
		{
			velocity = velocity + force * ForceScale(mode) * (1f / Mathf.Max(mass, 0.0001f));
		}

		public void AddRelativeForce(Vector3 force, ForceMode mode = ForceMode.Force)
		{
			AddForce(rotation * force, mode);
		}

		public void AddRelativeForce(float x, float y, float z, ForceMode mode = ForceMode.Force)
		{
			AddRelativeForce(new Vector3(x, y, z), mode);
		}

		public void AddForce(float x, float y, float z, ForceMode mode = ForceMode.Force)
		{
			AddForce(new Vector3(x, y, z), mode);
		}

		public void AddForceAtPosition(Vector3 force, Vector3 position, ForceMode mode = ForceMode.Force)
		{
			AddForce(force, mode);
			AddTorque(Vector3.Cross(position - worldCenterOfMass, force), mode);
		}

		public void AddTorque(float x, float y, float z, ForceMode mode = ForceMode.Force)
		{
			AddTorque(new Vector3(x, y, z), mode);
		}

		public void AddTorque(Vector3 torque, ForceMode mode = ForceMode.Force)
		{
			angularVelocity = angularVelocity + torque * ForceScale(mode);
		}

		public void AddRelativeTorque(Vector3 torque, ForceMode mode = ForceMode.Force)
		{
			AddTorque(rotation * torque, mode);
		}

		public void AddExplosionForce(float explosionForce, Vector3 explosionPosition, float explosionRadius)
		{
			Vector3 delta = position - explosionPosition;
			float distance = delta.magnitude;
			if (distance >= explosionRadius || distance < 0.0001f)
			{
				return;
			}
			float falloff = 1f - distance / explosionRadius;
			AddForce(delta.normalized * explosionForce * falloff, ForceMode.Impulse);
		}

		public void AddExplosionForce(float explosionForce, Vector3 explosionPosition, float explosionRadius, float upwardsModifier, ForceMode mode = ForceMode.Force)
		{
			Vector3 delta = position - explosionPosition;
			delta.y += upwardsModifier;
			float distance = delta.magnitude;
			if (distance < 0.0001f)
			{
				return;
			}
			AddForce(delta.normalized * explosionForce * (1f - Mathf.Clamp01(distance / explosionRadius)), mode);
		}

		public void MovePosition(Vector3 position)
		{
			this.position = position;
			if (GodotBody != null)
			{
				GodotBody.LinearVelocity = Transform.ToGodotDirection((position - transform.position) / Mathf.Max(Time.fixedDeltaTime, 0.0001f));
			}
		}

		public void MoveRotation(Quaternion rotation)
		{
			this.rotation = rotation;
		}

		public void Sleep() { }
		public void WakeUp() { }
		public bool IsSleeping() => GodotBody != null && GodotBody.Sleeping;
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/Rigidbody2D.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	/// <summary>
	/// 2D physics body. Wraps a Godot RigidBody2D when the importer created one
	/// and otherwise keeps a lightweight velocity-based simulation state so
	/// scripts that use Rigidbody2D compile and run without throwing.
	/// </summary>
	public class Rigidbody2D : ComponentBase
	{
		private Vector2 _velocity = Vector2.zero;
		private float _angularVelocity = 0f;
		private float _mass = 1f;
		private float _gravityScale = 1f;
		private bool _isKinematic = false;
		private bool _simulated = true;

		private Godot.RigidBody2D? GodotBody => gameObject?.godot.GetNodeOrNull<Godot.RigidBody2D>("Rigidbody2D");

		public Vector2 velocity
		{
			get => GodotBody != null ? new Vector2(GodotBody.LinearVelocity.X, GodotBody.LinearVelocity.Y) : _velocity;
			set
			{
				_velocity = value;
				if (GodotBody != null)
				{
					GodotBody.LinearVelocity = new Godot.Vector2(value.x, value.y);
				}
			}
		}

		// Unity 6 renamed velocity to linearVelocity.
		public Vector2 linearVelocity
		{
			get => velocity;
			set => velocity = value;
		}

		public float angularVelocity
		{
			get => GodotBody != null ? GodotBody.AngularVelocity : _angularVelocity;
			set
			{
				_angularVelocity = value;
				if (GodotBody != null)
				{
					GodotBody.AngularVelocity = value;
				}
			}
		}

		public float mass
		{
			get => GodotBody != null ? GodotBody.Mass : _mass;
			set
			{
				_mass = value;
				if (GodotBody != null)
				{
					GodotBody.Mass = value;
				}
			}
		}

		public float gravityScale
		{
			get => GodotBody != null ? GodotBody.GravityScale : _gravityScale;
			set
			{
				_gravityScale = value;
				if (GodotBody != null)
				{
					GodotBody.GravityScale = value;
				}
			}
		}

		public float drag { get; set; } = 0f;
		public float linearDamping
		{
			get => drag;
			set => drag = value;
		}
		public float angularDrag { get; set; } = 0.05f;
		public float angularDamping
		{
			get => angularDrag;
			set => angularDrag = value;
		}

		public bool isKinematic
		{
			get => _isKinematic;
			set
			{
				_isKinematic = value;
				if (GodotBody != null)
				{
					GodotBody.Freeze = value;
				}
			}
		}

		public bool simulated
		{
			get => _simulated;
			set
			{
				_simulated = value;
				if (GodotBody != null)
				{
					GodotBody.Freeze = !value;
				}
			}
		}

		public RigidbodyType2D bodyType { get; set; } = RigidbodyType2D.Dynamic;
		public RigidbodyConstraints2D constraints { get; set; } = RigidbodyConstraints2D.None;
		public RigidbodyInterpolation2D interpolation { get; set; } = RigidbodyInterpolation2D.None;
		public RigidbodySleepMode2D sleepMode { get; set; } = RigidbodySleepMode2D.StartAwake;
		public CollisionDetectionMode2D collisionDetectionMode { get; set; } = CollisionDetectionMode2D.Discrete;
		public bool freezeRotation { get; set; } = false;
		public bool freezePositionX { get; set; } = false;
		public bool freezePositionY { get; set; } = false;
		public bool useAutoMass { get; set; } = false;
		public float linearDamping2D { get => drag; set => drag = value; }
		public PhysicsMaterial2D? sharedMaterial { get; set; }

		public Vector2 position
		{
			get => new Vector2(transform.position.x, transform.position.y);
			set => transform.position = new Vector3(value.x, value.y, transform.position.z);
		}

		public float rotation
		{
			get => transform.eulerAngles.z;
			set => transform.rotation = Quaternion.Euler(0f, 0f, value);
		}

		public Vector2 worldCenterOfMass => position;
		public Vector2 centerOfMass { get; set; } = Vector2.zero;

		private Vector2 ForceScale(ForceMode2D mode)
		{
			return mode == ForceMode2D.Impulse
				? Vector2.one * (1f / Mathf.Max(mass, 0.0001f))
				: Vector2.one * (Time.fixedDeltaTime / Mathf.Max(mass, 0.0001f));
		}

		public void AddForce(Vector2 force, ForceMode2D mode = ForceMode2D.Force)
		{
			velocity = velocity + force * ForceScale(mode);
		}

		public void AddForce(float x, float y, ForceMode2D mode = ForceMode2D.Force)
		{
			AddForce(new Vector2(x, y), mode);
		}

		public void AddRelativeForce(Vector2 force, ForceMode2D mode = ForceMode2D.Force)
		{
			AddForce(rotation * force, mode);
		}

		public void AddForceAtPosition(Vector2 force, Vector2 position, ForceMode2D mode = ForceMode2D.Force)
		{
			Vector2 offset = position - this.position;
			angularVelocity += (offset.x * force.y - offset.y * force.x) * ForceScale(mode).x;
			AddForce(force, mode);
		}

		public void AddTorque(float torque, ForceMode2D mode = ForceMode2D.Force)
		{
			angularVelocity += torque * (mode == ForceMode2D.Impulse ? 1f : Time.fixedDeltaTime);
		}

		public void MovePosition(Vector2 position)
		{
			this.position = position;
		}

		public void MoveRotation(float angle)
		{
			rotation = angle;
		}

		public void Sleep() { }
		public void WakeUp() { }
		public bool IsSleeping() => false;
		public bool IsAwake() => true;

		public override void Init()
		{
			if (GodotBody != null)
			{
				GodotBody.Mass = _mass;
				GodotBody.GravityScale = _gravityScale;
				GodotBody.Freeze = _isKinematic || !_simulated;
				GodotBody.LinearVelocity = new Godot.Vector2(_velocity.x, _velocity.y);
				GodotBody.AngularVelocity = _angularVelocity;
			}
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/SpriteRenderer.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Renders a 2D sprite. The importer represents Unity sprites as a child
	/// Sprite3D; this wrapper mirrors flip/color changes onto that node when
	/// present and otherwise stores the state on the component.
	/// </summary>
	public class SpriteRenderer : Renderer
	{
		private Sprite? _sprite;
		private Color _color = Color.white;
		private bool _flipX = false;
		private bool _flipY = false;
		private int _sortingOrder = 0;
		private string _sortingLayerName = "Default";
		private int _sortingLayerID = 0;
		private SpriteDrawMode _drawMode = SpriteDrawMode.Simple;
		private Vector2 _size = Vector2.one;
		private SpriteTileMode _tileMode = SpriteTileMode.Continuous;
		private SpriteMaskInteraction _maskInteraction = SpriteMaskInteraction.None;
		private bool _visible = true;

		private Godot.Sprite3D? GodotSprite
		{
			get
			{
				Node? node = gameObject?.godot;
				if (node == null)
				{
					return null;
				}
				if (node.GetChildCount() > 0)
				{
					foreach (Node child in node.GetChildren())
					{
						if (child is Godot.Sprite3D sprite)
						{
							return sprite;
						}
					}
				}
				return null;
			}
		}

		public Sprite? sprite
		{
			get => _sprite;
			set
			{
				_sprite = value;
				Godot.Sprite3D? spriteNode = GodotSprite;
				if (spriteNode != null)
				{
					Godot.Texture2D? texture = value?.texture?.godot;
					if (texture != null)
					{
						spriteNode.Texture = texture;
					}
				}
			}
		}

		public Color color
		{
			get => _color;
			set
			{
				_color = value;
				GodotSprite?.SetModulate(new Godot.Color(value.r, value.g, value.b, value.a));
			}
		}

		public bool flipX
		{
			get => _flipX;
			set
			{
				_flipX = value;
				Godot.Sprite3D? spriteNode = GodotSprite;
				if (spriteNode != null)
				{
					spriteNode.FlipH = value;
				}
			}
		}

		public bool flipY
		{
			get => _flipY;
			set
			{
				_flipY = value;
				Godot.Sprite3D? spriteNode = GodotSprite;
				if (spriteNode != null)
				{
					spriteNode.FlipV = value;
				}
			}
		}

		public bool enabled
		{
			get => _visible;
			set
			{
				_visible = value;
				Godot.Sprite3D? spriteNode = GodotSprite;
				if (spriteNode != null)
				{
					spriteNode.Visible = value;
				}
			}
		}

		public int sortingOrder
		{
			get => _sortingOrder;
			set
			{
				_sortingOrder = value;
				Godot.Sprite3D? spriteNode = GodotSprite;
				if (spriteNode != null)
				{
					spriteNode.RenderPriority = value;
				}
			}
		}

		public string sortingLayerName
		{
			get => _sortingLayerName;
			set => _sortingLayerName = value ?? "";
		}

		public int sortingLayerID
		{
			get => _sortingLayerID;
			set => _sortingLayerID = value;
		}

		public SpriteDrawMode drawMode
		{
			get => _drawMode;
			set => _drawMode = value;
		}

		public Vector2 size
		{
			get => _size;
			set => _size = value;
		}

		public SpriteTileMode tileMode
		{
			get => _tileMode;
			set => _tileMode = value;
		}

		public SpriteMaskInteraction maskInteraction
		{
			get => _maskInteraction;
			set => _maskInteraction = value;
		}

		public bool isVisible => _visible && gameObject != null;
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Components/TextMesh.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public enum TextAlignment
	{
		Left = 0,
		Center = 1,
		Right = 2
	}

	/// <summary>
	/// Legacy 3D text mesh component. Provides the common API surface and keeps
	/// its state so converted scripts can create and configure it safely.
	/// </summary>
	public class TextMesh : ComponentBase
	{
		public string text { get; set; } = "";
		public Font? font { get; set; }
		public int fontSize { get; set; } = 0;
		public FontStyle fontStyle { get; set; } = FontStyle.Normal;
		public TextAnchor anchor { get; set; } = TextAnchor.UpperLeft;
		public TextAlignment alignment { get; set; } = TextAlignment.Left;
		public float characterSize { get; set; } = 1f;
		public float lineSpacing { get; set; } = 1f;
		public float tabSize { get; set; } = 4f;
		public bool richText { get; set; } = false;
		public Color color { get; set; } = Color.white;
		public float offsetZ { get; set; } = 0f;
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/AnimationCurve.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections.Generic;

namespace UnityEngine
{
	/// <summary>
	/// Store a collection of Keyframes that can be evaluated over time.
	/// Stub implementation for API compatibility.
	/// </summary>
	[Serializable]
	public class AnimationCurve
	{
		private readonly List<Keyframe> _keys = new();

		public WrapMode preWrapMode { get; set; } = WrapMode.Default;
		public WrapMode postWrapMode { get; set; } = WrapMode.Default;

		public AnimationCurve() { }

		public AnimationCurve(params Keyframe[] keys)
		{
			_keys.AddRange(keys);
			_keys.Sort((a, b) => a.time.CompareTo(b.time));
		}

		public Keyframe[] keys
		{
			get => _keys.ToArray();
			set { _keys.Clear(); _keys.AddRange(value); _keys.Sort((a, b) => a.time.CompareTo(b.time)); }
		}

		public int length => _keys.Count;

		public float Evaluate(float time)
		{
			if (_keys.Count == 0) return 0f;
			if (_keys.Count == 1) return _keys[0].value;
			if (time <= _keys[0].time) return _keys[0].value;
			if (time >= _keys[_keys.Count - 1].time) return _keys[_keys.Count - 1].value;

			for (int i = 0; i < _keys.Count - 1; i++)
			{
				if (time >= _keys[i].time && time <= _keys[i + 1].time)
				{
					float t = (time - _keys[i].time) / (_keys[i + 1].time - _keys[i].time);
					// Simple hermite interpolation
					float t2 = t * t;
					float t3 = t2 * t;
					float h1 = 2f * t3 - 3f * t2 + 1f;
					float h2 = -2f * t3 + 3f * t2;
					return h1 * _keys[i].value + h2 * _keys[i + 1].value;
				}
			}
			return _keys[_keys.Count - 1].value;
		}

		public int AddKey(float time, float value)
		{
			var key = new Keyframe(time, value);
			_keys.Add(key);
			_keys.Sort((a, b) => a.time.CompareTo(b.time));
			return _keys.IndexOf(key);
		}

		public static AnimationCurve Linear(float timeStart, float valueStart, float timeEnd, float valueEnd)
		{
			return new AnimationCurve(new Keyframe(timeStart, valueStart), new Keyframe(timeEnd, valueEnd));
		}

		public static AnimationCurve EaseInOut(float timeStart, float valueStart, float timeEnd, float valueEnd)
		{
			return new AnimationCurve(
				new Keyframe(timeStart, valueStart, 0f, 0f),
				new Keyframe(timeEnd, valueEnd, 0f, 0f));
		}

		public static AnimationCurve Constant(float timeStart, float timeEnd, float value)
		{
			return new AnimationCurve(
				new Keyframe(timeStart, value, 0f, 0f),
				new Keyframe(timeEnd, value, 0f, 0f));
		}
	}

	/// <summary>
	/// A single keyframe that can be injected into an animation curve.
	/// </summary>
	[Serializable]
	public struct Keyframe
	{
		public float time;
		public float value;
		public float inTangent;
		public float outTangent;

		public Keyframe(float time, float value)
		{
			this.time = time;
			this.value = value;
			this.inTangent = 0f;
			this.outTangent = 0f;
		}

		public Keyframe(float time, float value, float inTangent, float outTangent)
		{
			this.time = time;
			this.value = value;
			this.inTangent = inTangent;
			this.outTangent = outTangent;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/Bounds.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	/// <summary>Axis-aligned bounding box.</summary>
	public struct Bounds
	{
		public Vector3 center;
		public Vector3 size;
		public Vector3 extents
		{
			get => size * 0.5f;
			set => size = value * 2f;
		}

		public Vector3 min
		{
			get => center - extents;
			set
			{
				Vector3 oldMax = max;
				center = (value + oldMax) * 0.5f;
				size = oldMax - value;
			}
		}

		public Vector3 max
		{
			get => center + extents;
			set
			{
				Vector3 oldMin = min;
				center = (oldMin + value) * 0.5f;
				size = value - oldMin;
			}
		}

		public Bounds(Vector3 center, Vector3 size)
		{
			this.center = center;
			this.size = size;
		}

		public bool Contains(Vector3 point)
		{
			return point.x >= min.x && point.x <= max.x &&
			       point.y >= min.y && point.y <= max.y &&
			       point.z >= min.z && point.z <= max.z;
		}

		public bool Intersects(Bounds other)
		{
			return min.x <= other.max.x && max.x >= other.min.x &&
			       min.y <= other.max.y && max.y >= other.min.y &&
			       min.z <= other.max.z && max.z >= other.min.z;
		}

		public float SqrDistance(Vector3 point) => Vector3.SqrMagnitude(Vector3.Max(min - point, Vector3.Max(Vector3.zero, point - max)));

		public Vector3 ClosestPoint(Vector3 point)
		{
			float cx = point.x < min.x ? min.x : (point.x > max.x ? max.x : point.x);
			float cy = point.y < min.y ? min.y : (point.y > max.y ? max.y : point.y);
			float cz = point.z < min.z ? min.z : (point.z > max.z ? max.z : point.z);
			return new Vector3(cx, cy, cz);
		}

		public void SetMinMax(Vector3 min, Vector3 max)
		{
			center = (min + max) * 0.5f;
			size = max - min;
		}

		public void Encapsulate(Vector3 point)
		{
			Vector3 lo = Vector3.Min(min, point);
			Vector3 hi = Vector3.Max(max, point);
			SetMinMax(lo, hi);
		}

		public void Encapsulate(Bounds bounds)
		{
			Encapsulate(bounds.center - bounds.extents);
			Encapsulate(bounds.center + bounds.extents);
		}

		public void Expand(float amount)
		{
			size += Vector3.one * (amount * 2f);
		}

		public void Expand(Vector3 amount)
		{
			size += amount * 2f;
		}

		public bool IntersectRay(Ray ray, out float distance)
		{
			distance = 0f;
			Vector3 dir = ray.direction;
			Vector3 origin = ray.origin;
			float tmin = float.NegativeInfinity;
			float tmax = float.PositiveInfinity;
			for (int axis = 0; axis < 3; axis++)
			{
				float o = origin[axis];
				float d = dir[axis];
				float lo = min[axis];
				float hi = max[axis];
				if (Mathf.Abs(d) < 1e-6f)
				{
					if (o < lo || o > hi)
					{
						return false;
					}
				}
				else
				{
					float t1 = (lo - o) / d;
					float t2 = (hi - o) / d;
					if (t1 > t2)
					{
						float tmp = t1;
						t1 = t2;
						t2 = tmp;
					}
					if (t1 > tmin) tmin = t1;
					if (t2 < tmax) tmax = t2;
					if (tmin > tmax) return false;
				}
			}
			if (tmax < 0f)
			{
				return false;
			}
			distance = tmin >= 0f ? tmin : tmax;
			return true;
		}

		public bool IntersectRay(Ray ray) => IntersectRay(ray, out _);

		public override string ToString() => $"Center: {center}, Extents: {extents}";
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/Color.cs)UNITYPATH", R"UNITYSRC(using System;
using UnityEngine.Scripting;

namespace UnityEngine
{
	[UsedByNativeCode]
	public struct Color
	{
		//
		// Fields
		//
		public float r;

		public float g;

		public float b;

		public float a;

		//
		// Static Properties
		//
		public static Color black {
			get {
				return new Color (0f, 0f, 0f, 1f);
			}
		}

		public static Color blue {
			get {
				return new Color (0f, 0f, 1f, 1f);
			}
		}

		public static Color clear {
			get {
				return new Color (0f, 0f, 0f, 0f);
			}
		}

		public static Color cyan {
			get {
				return new Color (0f, 1f, 1f, 1f);
			}
		}

		public static Color gray {
			get {
				return new Color (0.5f, 0.5f, 0.5f, 1f);
			}
		}

		public static Color green {
			get {
				return new Color (0f, 1f, 0f, 1f);
			}
		}

		public static Color grey {
			get {
				return new Color (0.5f, 0.5f, 0.5f, 1f);
			}
		}

		public static Color magenta {
			get {
				return new Color (1f, 0f, 1f, 1f);
			}
		}

		public static Color red {
			get {
				return new Color (1f, 0f, 0f, 1f);
			}
		}

		public static Color white {
			get {
				return new Color (1f, 1f, 1f, 1f);
			}
		}

		public static Color yellow {
			get {
				return new Color (1f, 0.921568632f, 0.0156862754f, 1f);
			}
		}

		//
		// Properties
		//
		public Color gamma {
			get {
				return new Color (Mathf.LinearToGammaSpace (this.r), Mathf.LinearToGammaSpace (this.g), Mathf.LinearToGammaSpace (this.b), this.a);
			}
		}

		public float grayscale {
			get {
				return 0.299f * this.r + 0.587f * this.g + 0.114f * this.b;
			}
		}

		public Color linear {
			get {
				return new Color (Mathf.GammaToLinearSpace (this.r), Mathf.GammaToLinearSpace (this.g), Mathf.GammaToLinearSpace (this.b), this.a);
			}
		}

		public float maxColorComponent {
			get {
				return Mathf.Max (Mathf.Max (this.r, this.g), this.b);
			}
		}

		//
		// Indexer
		//
		public float this [int index] {
			get {
				float result;
				switch (index) {
					case 0:
						result = this.r;
						break;
					case 1:
						result = this.g;
						break;
					case 2:
						result = this.b;
						break;
					case 3:
						result = this.a;
						break;
					default:
						throw new IndexOutOfRangeException ("Invalid Vector3 index!");
				}
				return result;
			}
			set {
				switch (index) {
					case 0:
						this.r = value;
						break;
					case 1:
						this.g = value;
						break;
					case 2:
						this.b = value;
						break;
					case 3:
						this.a = value;
						break;
					default:
						throw new IndexOutOfRangeException ("Invalid Vector3 index!");
				}
			}
		}

		//
		// Constructors
		//
		public Color (float r, float g, float b, float a)
		{
			this.r = r;
			this.g = g;
			this.b = b;
			this.a = a;
		}

		public Color (float r, float g, float b)
		{
			this.r = r;
			this.g = g;
			this.b = b;
			this.a = 1f;
		}

		//
		// Static Methods
		//
		public static Color HSVToRGB (float H, float S, float V, bool hdr)
		{
			Color white = Color.white;
			if (S == 0f) {
				white.r = V;
				white.g = V;
				white.b = V;
			} else if (V == 0f) {
				white.r = 0f;
				white.g = 0f;
				white.b = 0f;
			} else {
				white.r = 0f;
				white.g = 0f;
				white.b = 0f;
				float num = H * 6f;
				int num2 = (int)Mathf.Floor (num);
				float num3 = num - (float)num2;
				float num4 = V * (1f - S);
				float num5 = V * (1f - S * num3);
				float num6 = V * (1f - S * (1f - num3));
				switch (num2 + 1) {
					case 0:
						white.r = V;
						white.g = num4;
						white.b = num5;
						break;
					case 1:
						white.r = V;
						white.g = num6;
						white.b = num4;
						break;
					case 2:
						white.r = num5;
						white.g = V;
						white.b = num4;
						break;
					case 3:
						white.r = num4;
						white.g = V;
						white.b = num6;
						break;
					case 4:
						white.r = num4;
						white.g = num5;
						white.b = V;
						break;
					case 5:
						white.r = num6;
						white.g = num4;
						white.b = V;
						break;
					case 6:
						white.r = V;
						white.g = num4;
						white.b = num5;
						break;
					case 7:
						white.r = V;
						white.g = num6;
						white.b = num4;
						break;
				}
				if (!hdr) {
					white.r = Mathf.Clamp (white.r, 0f, 1f);
					white.g = Mathf.Clamp (white.g, 0f, 1f);
					white.b = Mathf.Clamp (white.b, 0f, 1f);
				}
			}
			return white;
		}

		public static Color HSVToRGB (float H, float S, float V)
		{
			return Color.HSVToRGB (H, S, V, true);
		}

		public static Color Lerp (Color a, Color b, float t)
		{
			t = Mathf.Clamp01 (t);
			return new Color (a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t);
		}

		public static Color LerpUnclamped (Color a, Color b, float t)
		{
			return new Color (a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t);
		}

		public static void RGBToHSV (Color rgbColor, out float H, out float S, out float V)
		{
			if (rgbColor.b > rgbColor.g && rgbColor.b > rgbColor.r) {
				Color.RGBToHSVHelper (4f, rgbColor.b, rgbColor.r, rgbColor.g, out H, out S, out V);
			} else if (rgbColor.g > rgbColor.r) {
				Color.RGBToHSVHelper (2f, rgbColor.g, rgbColor.b, rgbColor.r, out H, out S, out V);
			} else {
				Color.RGBToHSVHelper (0f, rgbColor.r, rgbColor.g, rgbColor.b, out H, out S, out V);
			}
		}

		private static void RGBToHSVHelper (float offset, float dominantcolor, float colorone, float colortwo, out float H, out float S, out float V)
		{
			V = dominantcolor;
			if (V != 0f) {
				float num;
				if (colorone > colortwo) {
					num = colortwo;
				} else {
					num = colorone;
				}
				float num2 = V - num;
				if (num2 != 0f) {
					S = num2 / V;
					H = offset + (colorone - colortwo) / num2;
				} else {
					S = 0f;
					H = offset + (colorone - colortwo);
				}
				H /= 6f;
				if (H < 0f) {
					H += 1f;
				}
			} else {
				S = 0f;
				H = 0f;
			}
		}

		//
		// Methods
		//
		internal Color AlphaMultiplied (float multiplier)
		{
			return new Color (this.r, this.g, this.b, this.a * multiplier);
		}

		public override bool Equals (object other)
		{
			bool result;
			if (!(other is Color)) {
				result = false;
			} else {
				Color color = (Color)other;
				result = (this.r.Equals (color.r) && this.g.Equals (color.g) && this.b.Equals (color.b) && this.a.Equals (color.a));
			}
			return result;
		}

		public override int GetHashCode ()
		{
			return this.r.GetHashCode () ^ (this.g.GetHashCode () << 2) ^ (this.b.GetHashCode () >> 2) ^ (this.a.GetHashCode () >> 1);
		}

		internal Color RGBMultiplied (Color multiplier)
		{
			return new Color (this.r * multiplier.r, this.g * multiplier.g, this.b * multiplier.b, this.a);
		}

		internal Color RGBMultiplied (float multiplier)
		{
			return new Color (this.r * multiplier, this.g * multiplier, this.b * multiplier, this.a);
		}

		public string ToString (string format)
		{
			return UnityString.Format ("RGBA({0}, {1}, {2}, {3})", new object[] {
				this.r.ToString (format),
				this.g.ToString (format),
				this.b.ToString (format),
				this.a.ToString (format)
			});
		}

		public override string ToString ()
		{
			return UnityString.Format ("RGBA({0:F3}, {1:F3}, {2:F3}, {3:F3})", new object[] {
				this.r,
				this.g,
				this.b,
				this.a
			});
		}

		//
		// Operators
		//
		public static Color operator + (Color a, Color b)
		{
			return new Color (a.r + b.r, a.g + b.g, a.b + b.b, a.a + b.a);
		}

		public static Color operator / (Color a, float b)
		{
			return new Color (a.r / b, a.g / b, a.b / b, a.a / b);
		}

		public static bool operator == (Color lhs, Color rhs)
		{
			return lhs.r == rhs.r && lhs.g == rhs.g && lhs.b == rhs.b && lhs.a == rhs.a;
		}

		public static implicit operator Vector4 (Color c)
		{
			return new Vector4 (c.r, c.g, c.b, c.a);
		}

		public static implicit operator Color (Vector4 v)
		{
			return new Color (v.x, v.y, v.z, v.w);
		}

		public static bool operator != (Color lhs, Color rhs)
		{
			return !(lhs == rhs);
		}

)UNITYSRC"
R"UNITYSRC(		public static Color operator * (float b, Color a)
		{
			return new Color (a.r * b, a.g * b, a.b * b, a.a * b);
		}

		public static Color operator * (Color a, float b)
		{
			return new Color (a.r * b, a.g * b, a.b * b, a.a * b);
		}

		public static Color operator * (Color a, Color b)
		{
			return new Color (a.r * b.r, a.g * b.g, a.b * b.b, a.a * b.a);
		}

		public static Color operator - (Color a, Color b)
		{
			return new Color (a.r - b.r, a.g - b.g, a.b - b.b, a.a - b.a);
		}

		public Godot.Color toGodot() => new Godot.Color(r, g, b, a);

		public static implicit operator Godot.Color(Color c) => new Godot.Color(c.r, c.g, c.b, c.a);
		public static implicit operator Color(Godot.Color c) => new Color(c.R, c.G, c.B, c.A);
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/Color32.cs)UNITYPATH", R"UNITYSRC(using System;
using UnityEngine.Scripting;

namespace UnityEngine
{
	[IL2CPPStructAlignment (Align = 4), UsedByNativeCode]
	public struct Color32
	{
		//
		// Fields
		//
		public byte r;

		public byte g;

		public byte b;

		public byte a;

		//
		// Constructors
		//
		public Color32 (byte r, byte g, byte b, byte a)
		{
			this.r = r;
			this.g = g;
			this.b = b;
			this.a = a;
		}

		//
		// Static Methods
		//
		public static Color32 Lerp (Color32 a, Color32 b, float t)
		{
			t = Mathf.Clamp01 (t);
			return new Color32 ((byte)((float)a.r + (float)(b.r - a.r) * t), (byte)((float)a.g + (float)(b.g - a.g) * t), (byte)((float)a.b + (float)(b.b - a.b) * t), (byte)((float)a.a + (float)(b.a - a.a) * t));
		}

		public static Color32 LerpUnclamped (Color32 a, Color32 b, float t)
		{
			return new Color32 ((byte)((float)a.r + (float)(b.r - a.r) * t), (byte)((float)a.g + (float)(b.g - a.g) * t), (byte)((float)a.b + (float)(b.b - a.b) * t), (byte)((float)a.a + (float)(b.a - a.a) * t));
		}

		//
		// Methods
		//
		public Color32 Tint (float tint)
		{
			return new Color32 ((byte)Mathf.Clamp ((float)r * tint, 0f, 255f), (byte)Mathf.Clamp ((float)g * tint, 0f, 255f), (byte)Mathf.Clamp ((float)b * tint, 0f, 255f), a);
		}

		public Color32 Tint (Color32 tint)
		{
			return new Color32 ((byte)((float)r * tint.r / 255f), (byte)((float)g * tint.g / 255f), (byte)((float)b * tint.b / 255f), (byte)((float)a * tint.a / 255f));
		}

		public override string ToString ()
		{
			return UnityString.Format ("RGBA({0}, {1}, {2}, {3})", new object[] {
				this.r,
				this.g,
				this.b,
				this.a
			});
		}

		public string ToString (string format)
		{
			return UnityString.Format ("RGBA({0}, {1}, {2}, {3})", new object[] {
				this.r.ToString (format),
				this.g.ToString (format),
				this.b.ToString (format),
				this.a.ToString (format)
			});
		}

		//
		// Operators
		//
		public static implicit operator Color32 (Color c)
		{
			return new Color32 ((byte)(Mathf.Clamp01 (c.r) * 255f), (byte)(Mathf.Clamp01 (c.g) * 255f), (byte)(Mathf.Clamp01 (c.b) * 255f), (byte)(Mathf.Clamp01 (c.a) * 255f));
		}

		public static implicit operator Color (Color32 c)
		{
			return new Color ((float)c.r / 255f, (float)c.g / 255f, (float)c.b / 255f, (float)c.a / 255f);
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/Gradient.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>
	/// Represents a color gradient. Stub for API compatibility.
	/// </summary>
	[Serializable]
	public class Gradient
	{
		private GradientColorKey[] _colorKeys = new GradientColorKey[]
		{
			new GradientColorKey(Color.white, 0f),
			new GradientColorKey(Color.white, 1f)
		};

		private GradientAlphaKey[] _alphaKeys = new GradientAlphaKey[]
		{
			new GradientAlphaKey(1f, 0f),
			new GradientAlphaKey(1f, 1f)
		};

		public GradientColorKey[] colorKeys
		{
			get => _colorKeys;
			set => _colorKeys = value;
		}

		public GradientAlphaKey[] alphaKeys
		{
			get => _alphaKeys;
			set => _alphaKeys = value;
		}

		public Color Evaluate(float time)
		{
			time = Mathf.Clamp01(time);

			// Find color
			Color color = Color.white;
			if (_colorKeys.Length >= 2)
			{
				for (int i = 0; i < _colorKeys.Length - 1; i++)
				{
					if (time >= _colorKeys[i].time && time <= _colorKeys[i + 1].time)
					{
						float t = (_colorKeys[i + 1].time - _colorKeys[i].time) > 0f
							? (time - _colorKeys[i].time) / (_colorKeys[i + 1].time - _colorKeys[i].time)
							: 0f;
						color = Color.Lerp(_colorKeys[i].color, _colorKeys[i + 1].color, t);
						break;
					}
				}
			}
			else if (_colorKeys.Length == 1)
			{
				color = _colorKeys[0].color;
			}

			// Find alpha
			float alpha = 1f;
			if (_alphaKeys.Length >= 2)
			{
				for (int i = 0; i < _alphaKeys.Length - 1; i++)
				{
					if (time >= _alphaKeys[i].time && time <= _alphaKeys[i + 1].time)
					{
						float t = (_alphaKeys[i + 1].time - _alphaKeys[i].time) > 0f
							? (time - _alphaKeys[i].time) / (_alphaKeys[i + 1].time - _alphaKeys[i].time)
							: 0f;
						alpha = Mathf.Lerp(_alphaKeys[i].alpha, _alphaKeys[i + 1].alpha, t);
						break;
					}
				}
			}
			else if (_alphaKeys.Length == 1)
			{
				alpha = _alphaKeys[0].alpha;
			}

			color.a = alpha;
			return color;
		}

		public void SetKeys(GradientColorKey[] colorKeys, GradientAlphaKey[] alphaKeys)
		{
			_colorKeys = colorKeys;
			_alphaKeys = alphaKeys;
		}
	}

	[Serializable]
	public struct GradientColorKey
	{
		public Color color;
		public float time;

		public GradientColorKey(Color col, float time)
		{
			this.color = col;
			this.time = time;
		}
	}

	[Serializable]
	public struct GradientAlphaKey
	{
		public float alpha;
		public float time;

		public GradientAlphaKey(float alpha, float time)
		{
			this.alpha = alpha;
			this.time = time;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/LayerMask.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	/// <summary>
	/// Specifies layers to use in Physics.Raycast and similar methods.
	/// </summary>
	public struct LayerMask
	{
		public int value;

		public static implicit operator int(LayerMask mask) => mask.value;
		public static implicit operator LayerMask(int val) => new LayerMask { value = val };

		public static int NameToLayer(string layerName)
		{
			// Godot doesn't use Unity's named layer system; return 0 as default
			Debug.LogWarning($"LayerMask.NameToLayer(\"{layerName}\"): not fully supported in Godot.");
			return 0;
		}

		public static string LayerToName(int layer)
		{
			Debug.LogWarning($"LayerMask.LayerToName({layer}): not fully supported in Godot.");
			return "";
		}

		public static int GetMask(params string[] layerNames)
		{
			int mask = 0;
			foreach (var name in layerNames)
				mask |= 1 << NameToLayer(name);
			return mask;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/MaterialPropertyBlock.cs)UNITYPATH", R"UNITYSRC(using System.Collections.Generic;

namespace UnityEngine
{
	public enum CubemapFace
	{
		Unknown = -1,
		PositiveX = 0,
		NegativeX = 1,
		PositiveY = 2,
		NegativeY = 3,
		PositiveZ = 4,
		NegativeZ = 5
	}

	public class MaterialPropertyBlock
	{
		private readonly Dictionary<string, object?> _values = new();

		public bool isEmpty => _values.Count == 0;

		internal IEnumerable<KeyValuePair<string, object?>> Values => _values;

		internal void CopyFrom(MaterialPropertyBlock? other)
		{
			_values.Clear();
			if (other == null)
			{
				return;
			}
			foreach (KeyValuePair<string, object?> pair in other._values)
			{
				_values[pair.Key] = pair.Value;
			}
		}

		private static string ResolveName(int nameID) => Shader.NameFromID(nameID) ?? nameID.ToString();

		public void Clear() => _values.Clear();
		public void SetFloat(string name, float value) => _values[name] = value;
		public void SetFloat(int nameID, float value) => _values[ResolveName(nameID)] = value;
		public void SetInt(string name, int value) => _values[name] = value;
		public void SetInt(int nameID, int value) => _values[ResolveName(nameID)] = value;
		public void SetColor(string name, Color value) => _values[name] = value;
		public void SetColor(int nameID, Color value) => _values[ResolveName(nameID)] = value;
		public void SetVector(string name, Vector4 value) => _values[name] = value;
		public void SetVector(int nameID, Vector4 value) => _values[ResolveName(nameID)] = value;
		public void SetTexture(string name, Texture? value) => _values[name] = value;
		public void SetTexture(int nameID, Texture? value) => _values[ResolveName(nameID)] = value;
		public float GetFloat(string name) => _values.TryGetValue(name, out object? value) && value is float f ? f : 0f;
		public float GetFloat(int nameID) => GetFloat(ResolveName(nameID));
		public Color GetColor(string name) => _values.TryGetValue(name, out object? value) && value is Color c ? c : Color.white;
		public Color GetColor(int nameID) => GetColor(ResolveName(nameID));
		public Vector4 GetVector(string name) => _values.TryGetValue(name, out object? value) && value is Vector4 v ? v : Vector4.zero;
		public Vector4 GetVector(int nameID) => GetVector(ResolveName(nameID));
		public Texture? GetTexture(string name) => _values.TryGetValue(name, out object? value) ? value as Texture : null;
		public Texture? GetTexture(int nameID) => GetTexture(ResolveName(nameID));
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/Matrix4x4.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>A 4x4 matrix for transformations.</summary>
	public struct Matrix4x4
	{
		public float m00, m01, m02, m03;
		public float m10, m11, m12, m13;
		public float m20, m21, m22, m23;
		public float m30, m31, m32, m33;

		public static readonly Matrix4x4 identity = new Matrix4x4
		{
			m00 = 1, m11 = 1, m22 = 1, m33 = 1
		};

		public static readonly Matrix4x4 zero = new Matrix4x4();

		public static Matrix4x4 Scale(Vector3 vector)
		{
			var m = zero;
			m.m00 = vector.x;
			m.m11 = vector.y;
			m.m22 = vector.z;
			m.m33 = 1f;
			return m;
		}

		public static Matrix4x4 Translate(Vector3 vector)
		{
			var m = identity;
			m.m03 = vector.x;
			m.m13 = vector.y;
			m.m23 = vector.z;
			return m;
		}

		public Matrix4x4 transpose
		{
			get
			{
				Matrix4x4 result = new Matrix4x4();
				result.m00 = m00; result.m01 = m10; result.m02 = m20; result.m03 = m30;
				result.m10 = m01; result.m11 = m11; result.m12 = m21; result.m13 = m31;
				result.m20 = m02; result.m21 = m12; result.m22 = m22; result.m23 = m32;
				result.m30 = m03; result.m31 = m13; result.m32 = m23; result.m33 = m33;
				return result;
			}
		}

		public float this[int row, int column]
		{
			get => this[row * 4 + column];
			set => this[row * 4 + column] = value;
		}

		public float this[int index]
		{
			get
			{
				return index switch
				{
					0 => m00, 1 => m01, 2 => m02, 3 => m03,
					4 => m10, 5 => m11, 6 => m12, 7 => m13,
					8 => m20, 9 => m21, 10 => m22, 11 => m23,
					12 => m30, 13 => m31, 14 => m32, 15 => m33,
					_ => throw new IndexOutOfRangeException()
				};
			}
			set
			{
				switch (index)
				{
					case 0: m00 = value; break; case 1: m01 = value; break; case 2: m02 = value; break; case 3: m03 = value; break;
					case 4: m10 = value; break; case 5: m11 = value; break; case 6: m12 = value; break; case 7: m13 = value; break;
					case 8: m20 = value; break; case 9: m21 = value; break; case 10: m22 = value; break; case 11: m23 = value; break;
					case 12: m30 = value; break; case 13: m31 = value; break; case 14: m32 = value; break; case 15: m33 = value; break;
					default: throw new IndexOutOfRangeException();
				}
			}
		}

		public Matrix4x4 inverse
		{
			get
			{
				double[,] a = new double[4, 8];
				for (int r = 0; r < 4; r++)
				{
					for (int c = 0; c < 4; c++)
					{
						a[r, c] = this[r, c];
					}
					a[r, r + 4] = 1.0;
				}
				for (int col = 0; col < 4; col++)
				{
					int pivot = col;
					double best = Math.Abs(a[col, col]);
					for (int r = col + 1; r < 4; r++)
					{
						double v = Math.Abs(a[r, col]);
						if (v > best) { best = v; pivot = r; }
					}
					if (best < 1e-12)
					{
						return zero;
					}
					if (pivot != col)
					{
						for (int c = 0; c < 8; c++)
						{
							(a[col, c], a[pivot, c]) = (a[pivot, c], a[col, c]);
						}
					}
					double div = a[col, col];
					for (int c = 0; c < 8; c++)
					{
						a[col, c] /= div;
					}
					for (int r = 0; r < 4; r++)
					{
						if (r == col) continue;
						double factor = a[r, col];
						if (Math.Abs(factor) < 1e-15) continue;
						for (int c = 0; c < 8; c++)
						{
							a[r, c] -= factor * a[col, c];
						}
					}
				}
				Matrix4x4 result = new Matrix4x4();
				for (int r = 0; r < 4; r++)
				{
					for (int c = 0; c < 4; c++)
					{
						result[r, c] = (float)a[r, c + 4];
					}
				}
				return result;
			}
		}

		public static Matrix4x4 Perspective(float fov, float aspect, float zNear, float zFar)
		{
			float radians = fov * Mathf.Deg2Rad;
			float f = 1f / Mathf.Tan(radians / 2f);
			Matrix4x4 m = zero;
			m.m00 = f / aspect;
			m.m11 = f;
			m.m22 = -(zFar + zNear) / (zFar - zNear);
			m.m23 = -2f * zFar * zNear / (zFar - zNear);
			m.m32 = -1f;
			return m;
		}

		public static bool operator ==(Matrix4x4 left, Matrix4x4 right)
		{
			for (int i = 0; i < 16; i++)
			{
				if (!Mathf.Approximately(left[i], right[i]))
				{
					return false;
				}
			}
			return true;
		}

		public static bool operator !=(Matrix4x4 left, Matrix4x4 right) => !(left == right);

		public override bool Equals(object? obj) => obj is Matrix4x4 other && this == other;

		public override int GetHashCode()
		{
			unchecked
			{
				int hash = 17;
				for (int i = 0; i < 16; i++)
				{
					hash = hash * 31 + this[i].GetHashCode();
				}
				return hash;
			}
		}

		public Vector4 GetColumn(int index)
		{
			return index switch
			{
				0 => new Vector4(m00, m10, m20, m30),
				1 => new Vector4(m01, m11, m21, m31),
				2 => new Vector4(m02, m12, m22, m32),
				3 => new Vector4(m03, m13, m23, m33),
				_ => throw new IndexOutOfRangeException()
			};
		}

		public Vector4 GetRow(int index)
		{
			return index switch
			{
				0 => new Vector4(m00, m01, m02, m03),
				1 => new Vector4(m10, m11, m12, m13),
				2 => new Vector4(m20, m21, m22, m23),
				3 => new Vector4(m30, m31, m32, m33),
				_ => throw new IndexOutOfRangeException()
			};
		}

		public Vector3 MultiplyPoint(Vector3 point)
		{
			float w = m30 * point.x + m31 * point.y + m32 * point.z + m33;
			if (Math.Abs(w) < float.Epsilon) return Vector3.zero;
			return new Vector3(
				(m00 * point.x + m01 * point.y + m02 * point.z + m03) / w,
				(m10 * point.x + m11 * point.y + m12 * point.z + m13) / w,
				(m20 * point.x + m21 * point.y + m22 * point.z + m23) / w);
		}

		public static Matrix4x4 TRS2(Vector3 pos, Quaternion q, Vector3 s) => TRS(pos, q, s);

		public Vector3 MultiplyVector(Vector3 vector)
			=> new Vector3(
				m00 * vector.x + m01 * vector.y + m02 * vector.z,
				m10 * vector.x + m11 * vector.y + m12 * vector.z,
				m20 * vector.x + m21 * vector.y + m22 * vector.z);

		public Vector3 MultiplyPoint3x4(Vector3 point)
			=> new Vector3(
				m00 * point.x + m01 * point.y + m02 * point.z + m03,
				m10 * point.x + m11 * point.y + m12 * point.z + m13,
				m20 * point.x + m21 * point.y + m22 * point.z + m23);

		public void SetTRS(Vector3 pos, Quaternion q, Vector3 s)
		{
			this = TRS(pos, q, s);
		}

		public static Matrix4x4 TRS(Vector3 pos, Quaternion rot, Vector3 scale)
		{
			var m = identity;
			// Rotation matrix from quaternion
			float x = rot.x, y = rot.y, z = rot.z, w = rot.w;
			m.m00 = (1 - 2 * (y * y + z * z)) * scale.x;
			m.m01 = 2 * (x * y - w * z) * scale.y;
			m.m02 = 2 * (x * z + w * y) * scale.z;
			m.m10 = 2 * (x * y + w * z) * scale.x;
			m.m11 = (1 - 2 * (x * x + z * z)) * scale.y;
			m.m12 = 2 * (y * z - w * x) * scale.z;
			m.m20 = 2 * (x * z - w * y) * scale.x;
			m.m21 = 2 * (y * z + w * x) * scale.y;
			m.m22 = (1 - 2 * (x * x + y * y)) * scale.z;
			m.m03 = pos.x; m.m13 = pos.y; m.m23 = pos.z; m.m33 = 1;
			return m;
		}

		public static Matrix4x4 operator *(Matrix4x4 a, Matrix4x4 b)
		{
			var m = new Matrix4x4();
			m.m00 = a.m00*b.m00 + a.m01*b.m10 + a.m02*b.m20 + a.m03*b.m30;
			m.m01 = a.m00*b.m01 + a.m01*b.m11 + a.m02*b.m21 + a.m03*b.m31;
			m.m02 = a.m00*b.m02 + a.m01*b.m12 + a.m02*b.m22 + a.m03*b.m32;
			m.m03 = a.m00*b.m03 + a.m01*b.m13 + a.m02*b.m23 + a.m03*b.m33;
			m.m10 = a.m10*b.m00 + a.m11*b.m10 + a.m12*b.m20 + a.m13*b.m30;
			m.m11 = a.m10*b.m01 + a.m11*b.m11 + a.m12*b.m21 + a.m13*b.m31;
			m.m12 = a.m10*b.m02 + a.m11*b.m12 + a.m12*b.m22 + a.m13*b.m32;
			m.m13 = a.m10*b.m03 + a.m11*b.m13 + a.m12*b.m23 + a.m13*b.m33;
			m.m20 = a.m20*b.m00 + a.m21*b.m10 + a.m22*b.m20 + a.m23*b.m30;
			m.m21 = a.m20*b.m01 + a.m21*b.m11 + a.m22*b.m21 + a.m23*b.m31;
			m.m22 = a.m20*b.m02 + a.m21*b.m12 + a.m22*b.m22 + a.m23*b.m32;
			m.m23 = a.m20*b.m03 + a.m21*b.m13 + a.m22*b.m23 + a.m23*b.m33;
			m.m30 = a.m30*b.m00 + a.m31*b.m10 + a.m32*b.m20 + a.m33*b.m30;
			m.m31 = a.m30*b.m01 + a.m31*b.m11 + a.m32*b.m21 + a.m33*b.m31;
			m.m32 = a.m30*b.m02 + a.m31*b.m12 + a.m32*b.m22 + a.m33*b.m32;
			m.m33 = a.m30*b.m03 + a.m31*b.m13 + a.m32*b.m23 + a.m33*b.m33;
			return m;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/Quaternion.cs)UNITYPATH", R"UNITYSRC(using System;
using Godot;

namespace UnityEngine
{
public struct Quaternion
{
private static readonly Quaternion identityQuaternion = new Quaternion(0f, 0f, 0f, 1f);

public const float kEpsilon = 1E-06f;

public float x;
public float y;
public float z;
public float w;

public static Quaternion identity => identityQuaternion;

public Vector3 eulerAngles
{
get
{
var v = Internal_ToEulerRad(this) * Mathf.Rad2Deg;
return Internal_MakePositive(v);
}
set => this = Internal_FromEulerRad(value * Mathf.Deg2Rad);
}

public Quaternion normalized => Normalize(this);

public Quaternion(float x, float y, float z, float w)
{
this.x = x; this.y = y; this.z = z; this.w = w;
}

public float this[int index]
{
get { return index switch { 0 => x, 1 => y, 2 => z, 3 => w, _ => throw new IndexOutOfRangeException() }; }
set { switch (index) { case 0: x = value; break; case 1: y = value; break; case 2: z = value; break; case 3: w = value; break; default: throw new IndexOutOfRangeException(); } }
}

// ---- Static Methods ----
public static float Angle(Quaternion a, Quaternion b)
{
float dot = Mathf.Abs(Dot(a, b));
return IsEqualUsingDot(dot) ? 0f : Mathf.Acos(Mathf.Min(dot, 1f)) * 2f * Mathf.Rad2Deg;
}

public static Quaternion AngleAxis(float angle, Vector3 axis)
{
var v = (Godot.Vector3)axis;
v = v.Normalized();
float rad = angle * Mathf.Deg2Rad * 0.5f;
float s = Mathf.Sin(rad);
return new Quaternion(v.X * s, v.Y * s, v.Z * s, Mathf.Cos(rad));
}

public static float Dot(Quaternion a, Quaternion b)
=> a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;

public static Quaternion Euler(float x, float y, float z)
=> Internal_FromEulerRad(new Vector3(x, y, z) * Mathf.Deg2Rad);

public static Quaternion Euler(Vector3 euler)
=> Euler(euler.x, euler.y, euler.z);

public static Quaternion FromToRotation(Vector3 fromDirection, Vector3 toDirection)
{
var from = ((Godot.Vector3)fromDirection).Normalized();
var to   = ((Godot.Vector3)toDirection).Normalized();
var axis = from.Cross(to);
float dot = from.Dot(to);
if (dot >= 1f) return identity;
if (dot <= -1f)
{
var perp = Mathf.Abs(from.X) < 0.9f ? new Godot.Vector3(1, 0, 0) : new Godot.Vector3(0, 1, 0);
axis = from.Cross(perp).Normalized();
return new Quaternion(axis.X, axis.Y, axis.Z, 0f);
}
float s = Mathf.Sqrt((1f + dot) * 2f);
axis /= s;
return new Quaternion(axis.X, axis.Y, axis.Z, s * 0.5f);
}

public static Quaternion Inverse(Quaternion rotation)
{
float n = rotation.x * rotation.x + rotation.y * rotation.y + rotation.z * rotation.z + rotation.w * rotation.w;
if (n == 0f) return identity;
return new Quaternion(-rotation.x / n, -rotation.y / n, -rotation.z / n, rotation.w / n);
}

public static Quaternion Lerp(Quaternion a, Quaternion b, float t)
{
t = Mathf.Clamp01(t);
return LerpUnclamped(a, b, t);
}

public static Quaternion LerpUnclamped(Quaternion a, Quaternion b, float t)
{
if (Dot(a, b) < 0f)
b = new Quaternion(-b.x, -b.y, -b.z, -b.w);
var result = new Quaternion(
a.x + (b.x - a.x) * t,
a.y + (b.y - a.y) * t,
a.z + (b.z - a.z) * t,
a.w + (b.w - a.w) * t);
return Normalize(result);
}

public static Quaternion LookRotation(Vector3 forward, Vector3 upwards = default)
{
if (upwards == default) upwards = Vector3.up;
var fwd = ((Godot.Vector3)forward).Normalized();
var up  = ((Godot.Vector3)upwards).Normalized();
var right = up.Cross(fwd).Normalized();
up = fwd.Cross(right);
var basis = new Godot.Basis(right, up, -fwd);
return new Quaternion() { godot = basis.GetRotationQuaternion() };
}

public static Quaternion Normalize(Quaternion q)
{
float mag = Mathf.Sqrt(Dot(q, q));
if (mag < kEpsilon) return identity;
return new Quaternion(q.x / mag, q.y / mag, q.z / mag, q.w / mag);
}

public static Quaternion RotateTowards(Quaternion from, Quaternion to, float maxDegreesDelta)
{
float angle = Angle(from, to);
if (angle == 0f) return to;
return SlerpUnclamped(from, to, Mathf.Min(1f, maxDegreesDelta / angle));
}

public static Quaternion Slerp(Quaternion a, Quaternion b, float t)
=> SlerpUnclamped(a, b, Mathf.Clamp01(t));

public static Quaternion SlerpUnclamped(Quaternion a, Quaternion b, float t)
{
float dot = Dot(a, b);
if (dot < 0f) { dot = -dot; b = new Quaternion(-b.x, -b.y, -b.z, -b.w); }
if (dot > 1f - kEpsilon) return LerpUnclamped(a, b, t);
float angle = Mathf.Acos(dot);
float sinAngle = Mathf.Sin(angle);
float ta = Mathf.Sin((1f - t) * angle) / sinAngle;
float tb = Mathf.Sin(t * angle) / sinAngle;
return new Quaternion(ta * a.x + tb * b.x, ta * a.y + tb * b.y, ta * a.z + tb * b.z, ta * a.w + tb * b.w);
}

// ---- Godot conversion ----
public Godot.Quaternion godot
{
get => new Godot.Quaternion(x, y, z, w);
set { x = value.X; y = value.Y; z = value.Z; w = value.W; }
}

public static implicit operator Godot.Quaternion(Quaternion q) => new Godot.Quaternion(q.x, q.y, q.z, q.w);
public static implicit operator Quaternion(Godot.Quaternion q) => new Quaternion(q.X, q.Y, q.Z, q.W);

// ---- Operators ----
public static Vector3 operator *(Quaternion rotation, Vector3 point)
{
var godotQ = new Godot.Quaternion(rotation.x, rotation.y, rotation.z, rotation.w);
var godotV = new Godot.Vector3(point.x, point.y, point.z);
var result = godotQ * godotV;
return new Vector3(result.X, result.Y, result.Z);
}

public static Quaternion operator *(Quaternion lhs, Quaternion rhs)
{
return new Quaternion(
lhs.w * rhs.x + lhs.x * rhs.w + lhs.y * rhs.z - lhs.z * rhs.y,
lhs.w * rhs.y + lhs.y * rhs.w + lhs.z * rhs.x - lhs.x * rhs.z,
lhs.w * rhs.z + lhs.z * rhs.w + lhs.x * rhs.y - lhs.y * rhs.x,
lhs.w * rhs.w - lhs.x * rhs.x - lhs.y * rhs.y - lhs.z * rhs.z);
}

public static bool operator ==(Quaternion lhs, Quaternion rhs) => Dot(lhs, rhs) > 1f - kEpsilon;
public static bool operator !=(Quaternion lhs, Quaternion rhs) => !(lhs == rhs);

// ---- Methods ----
public void Set(float newX, float newY, float newZ, float newW) { x = newX; y = newY; z = newZ; w = newW; }

public void SetFromToRotation(Vector3 fromDirection, Vector3 toDirection) => this = FromToRotation(fromDirection, toDirection);
public void SetLookRotation(Vector3 view, Vector3 up = default) => this = LookRotation(view, up);

public void ToAngleAxis(out float angle, out Vector3 axis)
{
var q = Normalize(this);
angle = 2f * Mathf.Acos(q.w) * Mathf.Rad2Deg;
float s = Mathf.Sqrt(1f - q.w * q.w);
if (s < kEpsilon) axis = new Vector3(1, 0, 0);
else axis = new Vector3(q.x / s, q.y / s, q.z / s);
}

public bool Compare(Quaternion other, float precision = 0.0001f)
{
float tolerance = precision > 0f ? 1f / precision : 0.0001f;
return Mathf.Abs(Dot(this, other)) > 1f - tolerance;
}

public override bool Equals(object? other) => other is Quaternion q && this == q;
public override int GetHashCode() => x.GetHashCode() ^ y.GetHashCode() << 2 ^ z.GetHashCode() >> 2 ^ w.GetHashCode() >> 1;
public override string ToString() => $"({x:F1}, {y:F1}, {z:F1}, {w:F1})";

// ---- Internal helpers ----
private static bool IsEqualUsingDot(float dot) => dot > 1f - kEpsilon;

internal static Vector3 Internal_ToEulerRad(Quaternion rotation)
{
// Godot quaternion to euler
var q = new Godot.Quaternion(rotation.x, rotation.y, rotation.z, rotation.w);
var euler = q.GetEuler();
return new Vector3(euler.X, euler.Y, euler.Z);
}

internal static Quaternion Internal_FromEulerRad(Vector3 euler)
{
var q = Godot.Quaternion.FromEuler(new Godot.Vector3(euler.x, euler.y, euler.z));
return new Quaternion(q.X, q.Y, q.Z, q.W);
}

internal static Vector3 Internal_MakePositive(Vector3 euler)
{
const float neg = -0.005729578f;
const float pos = 360f + neg;
if (euler.x < neg)       euler.x += 360f;
else if (euler.x > pos)  euler.x -= 360f;
if (euler.y < neg)       euler.y += 360f;
else if (euler.y > pos)  euler.y -= 360f;
if (euler.z < neg)       euler.z += 360f;
else if (euler.z > pos)  euler.z -= 360f;
return euler;
}
}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/Ray.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public struct Ray
	{
		private Vector3 _origin;
		private Vector3 _direction;

		public Ray(Vector3 origin, Vector3 direction)
		{
			_origin = origin;
			_direction = direction.normalized;
		}

		public Vector3 origin
		{
			get => _origin;
			set => _origin = value;
		}

		public Vector3 direction
		{
			get => _direction;
			set => _direction = value.normalized;
		}

		public Vector3 GetPoint(float distance) => _origin + _direction * distance;

		public override string ToString() => $"Origin: {_origin}, Dir: {_direction}";
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/RaycastHit.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	public struct RaycastHit
	{
		public Transform? transform { get; set; }
		public Vector3 point { get; set; }
		public Vector3 normal { get; set; }
		public Vector3 barycentricCoordinate { get; set; }
		public float distance { get; set; }
		public int triangleIndex { get; set; }
		public Vector2 textureCoord { get; set; }
		public Vector2 textureCoord2 { get; set; }
		public Vector2 lightmapCoord { get; set; }
		public Rigidbody? rigidbody { get; set; }
		public Collider? collider { get; set; }
		public int faceIndex { get; set; }
		public Vector2 uv { get; set; }
		public int colliderInstanceID { get; set; }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/RaycastHit2D.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public struct RaycastHit2D
	{
		public Collider2D? collider { get; set; }
		public Vector2 point { get; set; }
		public Vector2 normal { get; set; }
		public float distance { get; set; }
		public float fraction { get; set; }
		public Vector2 centroid { get; set; }
		public Rigidbody2D? rigidbody { get; set; }
		public Transform? transform => collider?.transform;

		public static implicit operator bool(RaycastHit2D hit)
		{
			return hit.collider != null;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/Rect.cs)UNITYPATH", R"UNITYSRC(using System;
using UnityEngine.Scripting;

namespace UnityEngine
{
	[UsedByNativeCode]
	public struct Rect
	{
		//
		// Fields
		//
		private float m_XMin;

		private float m_YMin;

		private float m_Width;

		private float m_Height;

		//
		// Static Properties
		//
		public static Rect zero {
			get {
				return new Rect (0f, 0f, 0f, 0f);
			}
		}

		//
		// Properties
		//
		[Obsolete ("use yMax")]
		public float bottom {
			get {
				return this.m_YMin + this.m_Height;
			}
		}

		public Vector2 center {
			get {
				return new Vector2 (this.x + this.m_Width / 2f, this.y + this.m_Height / 2f);
			}
			set {
				this.m_XMin = value.x - this.m_Width / 2f;
				this.m_YMin = value.y - this.m_Height / 2f;
			}
		}

		public float height {
			get {
				return this.m_Height;
			}
			set {
				this.m_Height = value;
			}
		}

		[Obsolete ("use xMin")]
		public float left {
			get {
				return this.m_XMin;
			}
		}

		public Vector2 max {
			get {
				return new Vector2 (this.xMax, this.yMax);
			}
			set {
				this.xMax = value.x;
				this.yMax = value.y;
			}
		}

		public Vector2 min {
			get {
				return new Vector2 (this.xMin, this.yMin);
			}
			set {
				this.xMin = value.x;
				this.yMin = value.y;
			}
		}

		public Vector2 position {
			get {
				return new Vector2 (this.m_XMin, this.m_YMin);
			}
			set {
				this.m_XMin = value.x;
				this.m_YMin = value.y;
			}
		}

		[Obsolete ("use xMax")]
		public float right {
			get {
				return this.m_XMin + this.m_Width;
			}
		}

		public Vector2 size {
			get {
				return new Vector2 (this.m_Width, this.m_Height);
			}
			set {
				this.m_Width = value.x;
				this.m_Height = value.y;
			}
		}

		[Obsolete ("use yMin")]
		public float top {
			get {
				return this.m_YMin;
			}
		}

		public float width {
			get {
				return this.m_Width;
			}
			set {
				this.m_Width = value;
			}
		}

		public float x {
			get {
				return this.m_XMin;
			}
			set {
				this.m_XMin = value;
			}
		}

		public float xMax {
			get {
				return this.m_Width + this.m_XMin;
			}
			set {
				this.m_Width = value - this.m_XMin;
			}
		}

		public float xMin {
			get {
				return this.m_XMin;
			}
			set {
				float xMax = this.xMax;
				this.m_XMin = value;
				this.m_Width = xMax - this.m_XMin;
			}
		}

		public float y {
			get {
				return this.m_YMin;
			}
			set {
				this.m_YMin = value;
			}
		}

		public float yMax {
			get {
				return this.m_Height + this.m_YMin;
			}
			set {
				this.m_Height = value - this.m_YMin;
			}
		}

		public float yMin {
			get {
				return this.m_YMin;
			}
			set {
				float yMax = this.yMax;
				this.m_YMin = value;
				this.m_Height = yMax - this.m_YMin;
			}
		}

		//
		// Constructors
		//
		public Rect (float x, float y, float width, float height)
		{
			this.m_XMin = x;
			this.m_YMin = y;
			this.m_Width = width;
			this.m_Height = height;
		}

		public Rect (Vector2 position, Vector2 size)
		{
			this.m_XMin = position.x;
			this.m_YMin = position.y;
			this.m_Width = size.x;
			this.m_Height = size.y;
		}

		public Rect (Rect source)
		{
			this.m_XMin = source.m_XMin;
			this.m_YMin = source.m_YMin;
			this.m_Width = source.m_Width;
			this.m_Height = source.m_Height;
		}

		//
		// Static Methods
		//
		public static Rect MinMaxRect (float xmin, float ymin, float xmax, float ymax)
		{
			return new Rect (xmin, ymin, xmax - xmin, ymax - ymin);
		}

		public static Vector2 NormalizedToPoint (Rect rectangle, Vector2 normalizedRectCoordinates)
		{
			return new Vector2 (Mathf.Lerp (rectangle.x, rectangle.xMax, normalizedRectCoordinates.x), Mathf.Lerp (rectangle.y, rectangle.yMax, normalizedRectCoordinates.y));
		}

		private static Rect OrderMinMax (Rect rect)
		{
			if (rect.xMin > rect.xMax) {
				float xMin = rect.xMin;
				rect.xMin = rect.xMax;
				rect.xMax = xMin;
			}
			if (rect.yMin > rect.yMax) {
				float yMin = rect.yMin;
				rect.yMin = rect.yMax;
				rect.yMax = yMin;
			}
			return rect;
		}

		public static Vector2 PointToNormalized (Rect rectangle, Vector2 point)
		{
			return new Vector2 (Mathf.InverseLerp (rectangle.x, rectangle.xMax, point.x), Mathf.InverseLerp (rectangle.y, rectangle.yMax, point.y));
		}

		//
		// Methods
		//
		public bool Contains (Vector2 point)
		{
			return point.x >= this.xMin && point.x < this.xMax && point.y >= this.yMin && point.y < this.yMax;
		}

		public bool Contains (Vector3 point)
		{
			return point.x >= this.xMin && point.x < this.xMax && point.y >= this.yMin && point.y < this.yMax;
		}

		public bool Contains (Vector3 point, bool allowInverse)
		{
			bool result;
			if (!allowInverse) {
				result = this.Contains (point);
			} else {
				bool flag = false;
				if ((this.width < 0f && point.x <= this.xMin && point.x > this.xMax) || (this.width >= 0f && point.x >= this.xMin && point.x < this.xMax)) {
					flag = true;
				}
				result = (flag && ((this.height < 0f && point.y <= this.yMin && point.y > this.yMax) || (this.height >= 0f && point.y >= this.yMin && point.y < this.yMax)));
			}
			return result;
		}

		public override bool Equals (object other)
		{
			bool result;
			if (!(other is Rect)) {
				result = false;
			} else {
				Rect rect = (Rect)other;
				result = (this.x.Equals (rect.x) && this.y.Equals (rect.y) && this.width.Equals (rect.width) && this.height.Equals (rect.height));
			}
			return result;
		}

		public override int GetHashCode ()
		{
			return this.x.GetHashCode () ^ this.width.GetHashCode () << 2 ^ this.y.GetHashCode () >> 2 ^ this.height.GetHashCode () >> 1;
		}

		public bool Overlaps (Rect other)
		{
			return other.xMax > this.xMin && other.xMin < this.xMax && other.yMax > this.yMin && other.yMin < this.yMax;
		}

		public bool Overlaps (Rect other, bool allowInverse)
		{
			Rect rect = this;
			if (allowInverse) {
				rect = Rect.OrderMinMax (rect);
				other = Rect.OrderMinMax (other);
			}
			return rect.Overlaps (other);
		}

		public void Set (float x, float y, float width, float height)
		{
			this.m_XMin = x;
			this.m_YMin = y;
			this.m_Width = width;
			this.m_Height = height;
		}

		public override string ToString ()
		{
			return UnityString.Format ("(x:{0:F2}, y:{1:F2}, width:{2:F2}, height:{3:F2})", new object[] {
				this.x,
				this.y,
				this.width,
				this.height
			});
		}

		public string ToString (string format)
		{
			return UnityString.Format ("(x:{0}, y:{1}, width:{2}, height:{3})", new object[] {
				this.x.ToString (format),
				this.y.ToString (format),
				this.width.ToString (format),
				this.height.ToString (format)
			});
		}

		//
		// Operators
		//
		public static bool operator == (Rect lhs, Rect rhs)
		{
			return lhs.x == rhs.x && lhs.y == rhs.y && lhs.width == rhs.width && lhs.height == rhs.height;
		}

		public static bool operator != (Rect lhs, Rect rhs)
		{
			return !(lhs == rhs);
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/Vector2.cs)UNITYPATH", R"UNITYSRC(using System;
using UnityEngine.Scripting;

namespace UnityEngine
{
	[UsedByNativeCode]
	public struct Vector2
	{
		//
		// Static Fields
		//
		private static readonly Vector2 positiveInfinityVector = new Vector2 (float.PositiveInfinity, float.PositiveInfinity);

		public const float kEpsilon = 1E-05f;

		private static readonly Vector2 zeroVector = new Vector2 (0f, 0f);

		private static readonly Vector2 oneVector = new Vector2 (1f, 1f);

		private static readonly Vector2 upVector = new Vector2 (0f, 1f);

		private static readonly Vector2 downVector = new Vector2 (0f, -1f);

		private static readonly Vector2 leftVector = new Vector2 (-1f, 0f);

		private static readonly Vector2 rightVector = new Vector2 (1f, 0f);

		private static readonly Vector2 negativeInfinityVector = new Vector2 (float.NegativeInfinity, float.NegativeInfinity);

		//
		// Fields
		//
		public float x;

		public float y;

		//
		// Static Properties
		//
		public static Vector2 down {
			get {
				return Vector2.downVector;
			}
		}

		public static Vector2 left {
			get {
				return Vector2.leftVector;
			}
		}

		public static Vector2 negativeInfinity {
			get {
				return Vector2.negativeInfinityVector;
			}
		}

		public static Vector2 one {
			get {
				return Vector2.oneVector;
			}
		}

		public static Vector2 positiveInfinity {
			get {
				return Vector2.positiveInfinityVector;
			}
		}

		public static Vector2 right {
			get {
				return Vector2.rightVector;
			}
		}

		public static Vector2 up {
			get {
				return Vector2.upVector;
			}
		}

		public static Vector2 zero {
			get {
				return Vector2.zeroVector;
			}
		}

		//
		// Properties
		//
		public float magnitude {
			get {
				return Mathf.Sqrt (this.x * this.x + this.y * this.y);
			}
		}

		public Vector2 normalized {
			get {
				Vector2 result = new Vector2 (this.x, this.y);
				result.Normalize ();
				return result;
			}
		}

		public float sqrMagnitude {
			get {
				return this.x * this.x + this.y * this.y;
			}
		}

		//
		// Indexer
		//
		public float this [int index] {
			get {
				float result;
				if (index != 0) {
					if (index != 1) {
						throw new IndexOutOfRangeException ("Invalid Vector2 index!");
					}
					result = this.y;
				} else {
					result = this.x;
				}
				return result;
			}
			set {
				if (index != 0) {
					if (index != 1) {
						throw new IndexOutOfRangeException ("Invalid Vector2 index!");
					}
					this.y = value;
				} else {
					this.x = value;
				}
			}
		}

		//
		// Constructors
		//
		public Vector2 (float x, float y)
		{
			this.x = x;
			this.y = y;
		}

		//
		// Static Methods
		//
		public static float Angle (Vector2 from, Vector2 to)
		{
			return Mathf.Acos (Mathf.Clamp (Vector2.Dot (from.normalized, to.normalized), -1f, 1f)) * 57.29578f;
		}

		public static Vector2 ClampMagnitude (Vector2 vector, float maxLength)
		{
			Vector2 result;
			if (vector.sqrMagnitude > maxLength * maxLength) {
				result = vector.normalized * maxLength;
			} else {
				result = vector;
			}
			return result;
		}

		public static float Distance (Vector2 a, Vector2 b)
		{
			return (a - b).magnitude;
		}

		public static float Dot (Vector2 lhs, Vector2 rhs)
		{
			return lhs.x * rhs.x + lhs.y * rhs.y;
		}

		public static Vector2 Lerp (Vector2 a, Vector2 b, float t)
		{
			t = Mathf.Clamp01 (t);
			return new Vector2 (a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t);
		}

		public static Vector2 LerpUnclamped (Vector2 a, Vector2 b, float t)
		{
			return new Vector2 (a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t);
		}

		public static Vector2 Max (Vector2 lhs, Vector2 rhs)
		{
			return new Vector2 (Mathf.Max (lhs.x, rhs.x), Mathf.Max (lhs.y, rhs.y));
		}

		public static Vector2 Min (Vector2 lhs, Vector2 rhs)
		{
			return new Vector2 (Mathf.Min (lhs.x, rhs.x), Mathf.Min (lhs.y, rhs.y));
		}

		public static Vector2 MoveTowards (Vector2 current, Vector2 target, float maxDistanceDelta)
		{
			Vector2 a = target - current;
			float magnitude = a.magnitude;
			Vector2 result;
			if (magnitude <= maxDistanceDelta || magnitude == 0f) {
				result = target;
			} else {
				result = current + a / magnitude * maxDistanceDelta;
			}
			return result;
		}

		public static Vector2 Reflect (Vector2 inDirection, Vector2 inNormal)
		{
			return -2f * Vector2.Dot (inNormal, inDirection) * inNormal + inDirection;
		}

		public static Vector2 Scale (Vector2 a, Vector2 b)
		{
			return new Vector2 (a.x * b.x, a.y * b.y);
		}

		public static float SignedAngle (Vector2 from, Vector2 to)
		{
			Vector2 normalized = from.normalized;
			Vector2 normalized2 = to.normalized;
			float num = Mathf.Acos (Mathf.Clamp (Vector2.Dot (normalized, normalized2), -1f, 1f)) * 57.29578f;
			float num2 = Mathf.Sign (normalized.x * normalized2.y - normalized.y * normalized2.x);
			return num * num2;
		}

		public static Vector2 SmoothDamp (Vector2 current, Vector2 target, ref Vector2 currentVelocity, float smoothTime, float maxSpeed, float deltaTime)
		{
			smoothTime = Mathf.Max (0.0001f, smoothTime);
			float num = 2f / smoothTime;
			float num2 = num * deltaTime;
			float d = 1f / (1f + num2 + 0.48f * num2 * num2 + 0.235f * num2 * num2 * num2);
			Vector2 vector = current - target;
			Vector2 vector2 = target;
			float maxLength = maxSpeed * smoothTime;
			vector = Vector2.ClampMagnitude (vector, maxLength);
			target = current - vector;
			Vector2 vector3 = (currentVelocity + num * vector) * deltaTime;
			currentVelocity = (currentVelocity - num * vector3) * d;
			Vector2 vector4 = target + (vector + vector3) * d;
			if (Vector2.Dot (vector2 - current, vector4 - vector2) > 0f) {
				vector4 = vector2;
				currentVelocity = (vector4 - vector2) / deltaTime;
			}
			return vector4;
		}

		public static float SqrMagnitude (Vector2 a)
		{
			return a.x * a.x + a.y * a.y;
		}

		//
		// Methods
		//
		public override bool Equals (object other)
		{
			bool result;
			if (!(other is Vector2)) {
				result = false;
			} else {
				Vector2 vector = (Vector2)other;
				result = (this.x.Equals (vector.x) && this.y.Equals (vector.y));
			}
			return result;
		}

		public override int GetHashCode ()
		{
			return this.x.GetHashCode () ^ this.y.GetHashCode () << 2;
		}

		public void Normalize ()
		{
			float magnitude = this.magnitude;
			if (magnitude > 1E-05f) {
				this /= magnitude;
			} else {
				this = Vector2.zero;
			}
		}

		public void Scale (Vector2 scale)
		{
			this.x *= scale.x;
			this.y *= scale.y;
		}

		public void Set (float newX, float newY)
		{
			this.x = newX;
			this.y = newY;
		}

		public float SqrMagnitude ()
		{
			return this.x * this.x + this.y * this.y;
		}

		public string ToString (string format)
		{
			return UnityString.Format ("({0}, {1})", new object[] {
				this.x.ToString (format),
				this.y.ToString (format)
			});
		}

		public override string ToString ()
		{
			return UnityString.Format ("({0:F1}, {1:F1})", new object[] {
				this.x,
				this.y
			});
		}

		//
		// Operators
		//
		public static Vector2 operator + (Vector2 a, Vector2 b)
		{
			return new Vector2 (a.x + b.x, a.y + b.y);
		}

		public static Vector2 operator / (Vector2 a, float d)
		{
			return new Vector2 (a.x / d, a.y / d);
		}

		public static bool operator == (Vector2 lhs, Vector2 rhs)
		{
			return (lhs - rhs).sqrMagnitude < 9.99999944E-11f;
		}

		public static implicit operator Vector2 (Vector3 v)
		{
			return new Vector2 (v.x, v.y);
		}

		public static implicit operator Vector3 (Vector2 v)
		{
			return new Vector3 (v.x, v.y, 0f);
		}

		public static bool operator != (Vector2 lhs, Vector2 rhs)
		{
			return !(lhs == rhs);
		}

		public static Vector2 operator * (Vector2 a, Vector2 b)
		{
			return new Vector2 (a.x * b.x, a.y * b.y);
		}

		public static Vector2 operator * (Vector2 a, float d)
		{
			return new Vector2 (a.x * d, a.y * d);
		}

		public static Vector2 operator * (float d, Vector2 a)
		{
			return new Vector2 (a.x * d, a.y * d);
		}

)UNITYSRC"
R"UNITYSRC(		public static Vector2 operator - (Vector2 a, Vector2 b)
		{
			return new Vector2 (a.x - b.x, a.y - b.y);
		}

		public static Vector2 operator - (Vector2 a)
		{
			return new Vector2 (-a.x, -a.y);
		}

		public static implicit operator Godot.Vector2 (Vector2 v)
		{
			return new Godot.Vector2(v.x, v.y);
		}

		public static implicit operator Vector2 (Godot.Vector2 v)
		{
			return new Vector2(v.X, v.Y);
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/Vector2Int.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>
	/// Representation of 2D vectors and points using integers.
	/// </summary>
	public struct Vector2Int : IEquatable<Vector2Int>
	{
		public int x;
		public int y;

		public static readonly Vector2Int zero  = new Vector2Int(0, 0);
		public static readonly Vector2Int one   = new Vector2Int(1, 1);
		public static readonly Vector2Int up    = new Vector2Int(0, 1);
		public static readonly Vector2Int down  = new Vector2Int(0, -1);
		public static readonly Vector2Int left  = new Vector2Int(-1, 0);
		public static readonly Vector2Int right = new Vector2Int(1, 0);

		public Vector2Int(int x, int y) { this.x = x; this.y = y; }

		public float magnitude => Mathf.Sqrt(x * x + y * y);
		public int sqrMagnitude => x * x + y * y;

		public int this[int index]
		{
			get => index switch { 0 => x, 1 => y, _ => throw new IndexOutOfRangeException() };
			set { switch (index) { case 0: x = value; break; case 1: y = value; break; default: throw new IndexOutOfRangeException(); } }
		}

		public void Set(int newX, int newY) { x = newX; y = newY; }
		public void Clamp(Vector2Int min, Vector2Int max)
		{
			x = Math.Max(min.x, Math.Min(max.x, x));
			y = Math.Max(min.y, Math.Min(max.y, y));
		}

		public static float Distance(Vector2Int a, Vector2Int b) => (a - b).magnitude;
		public static Vector2Int Min(Vector2Int a, Vector2Int b) => new Vector2Int(Math.Min(a.x, b.x), Math.Min(a.y, b.y));
		public static Vector2Int Max(Vector2Int a, Vector2Int b) => new Vector2Int(Math.Max(a.x, b.x), Math.Max(a.y, b.y));
		public static Vector2Int Scale(Vector2Int a, Vector2Int b) => new Vector2Int(a.x * b.x, a.y * b.y);

		public static Vector2Int FloorToInt(Vector2 v) => new Vector2Int(Mathf.FloorToInt(v.x), Mathf.FloorToInt(v.y));
		public static Vector2Int CeilToInt(Vector2 v)  => new Vector2Int(Mathf.CeilToInt(v.x),  Mathf.CeilToInt(v.y));
		public static Vector2Int RoundToInt(Vector2 v) => new Vector2Int(Mathf.RoundToInt(v.x), Mathf.RoundToInt(v.y));

		public static Vector2Int operator +(Vector2Int a, Vector2Int b) => new Vector2Int(a.x + b.x, a.y + b.y);
		public static Vector2Int operator -(Vector2Int a, Vector2Int b) => new Vector2Int(a.x - b.x, a.y - b.y);
		public static Vector2Int operator *(Vector2Int a, Vector2Int b) => new Vector2Int(a.x * b.x, a.y * b.y);
		public static Vector2Int operator *(Vector2Int a, int b) => new Vector2Int(a.x * b, a.y * b);
		public static Vector2Int operator *(int a, Vector2Int b) => new Vector2Int(a * b.x, a * b.y);
		public static Vector2Int operator /(Vector2Int a, int b) => new Vector2Int(a.x / b, a.y / b);
		public static Vector2Int operator -(Vector2Int a) => new Vector2Int(-a.x, -a.y);

		public static bool operator ==(Vector2Int a, Vector2Int b) => a.x == b.x && a.y == b.y;
		public static bool operator !=(Vector2Int a, Vector2Int b) => !(a == b);

		public static implicit operator Vector2(Vector2Int v) => new Vector2(v.x, v.y);
		public static explicit operator Vector2Int(Vector2 v) => new Vector2Int((int)v.x, (int)v.y);

		public bool Equals(Vector2Int other) => x == other.x && y == other.y;
		public override bool Equals(object? obj) => obj is Vector2Int v && Equals(v);
		public override int GetHashCode() => x.GetHashCode() ^ (y.GetHashCode() << 2);
		public override string ToString() => $"({x}, {y})";
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/Vector3.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
    public struct Vector3
    {
		Godot.Vector3 vec;

		public const float kEpsilon = 1E-05f;

		public static readonly Vector3 positiveInfinity = new Vector3 (float.PositiveInfinity, float.PositiveInfinity, float.PositiveInfinity);
		public static readonly Vector3 negativeInfinity = new Vector3 (float.NegativeInfinity, float.NegativeInfinity, float.NegativeInfinity);
		public static readonly Vector3 back = new Vector3 (0f, 0f, -1f);
		public static readonly Vector3 forward = new Vector3 (0f, 0f, 1f);
		public static readonly Vector3 right = new Vector3 (1f, 0f, 0f);
		public static readonly Vector3 left = new Vector3 (-1f, 0f, 0f);
		public static readonly Vector3 down = new Vector3 (0f, -1f, 0f);
		public static readonly Vector3 one = new Vector3 (1f, 1f, 1f);
		public static readonly Vector3 zero = new Vector3 (0f, 0f, 0f);
		public static readonly Vector3 up = new Vector3 (0f, 1f, 0f);


		public float x { get { return vec.X; } set { vec.X = value; } }
		public float y { get { return vec.Y; } set { vec.Y = value; } }
		public float z { get { return vec.Z; } set { vec.Z = value; } }


		//
		// Constructors
		//
		public Vector3 (float x, float y)
		{
			vec.X = x;
			vec.Y = y;
			vec.Z = 0f;
		}


		public Vector3(float x, float y, float z)
        {
            vec.X = x;
            vec.Y = y;
            vec.Z = z;
        }


		//
		// Conversion Methods
		//
		public static implicit operator Godot.Vector3 (Vector3 vec)
		{
			return new Godot.Vector3(vec.x, vec.y, vec.z);
		}


		public static implicit operator Vector3 (Godot.Vector3 vec)
		{
			return new Vector3(vec.X, vec.Y, vec.Z);
		}


		//
		// Indexer
		//
		public float this [int index] {
			get {
				float result;
				switch (index) {
					case 0:
						result = vec.X;
						break;
					case 1:
						result = vec.Y;
						break;
					case 2:
						result = vec.Z;
						break;
					default:
						throw new IndexOutOfRangeException ("Invalid Vector3 index!");
				}
				return result;
			}
			set {
				switch (index) {
					case 0:
						vec.X = value;
						break;
					case 1:
						vec.Y = value;
						break;
					case 2:
						vec.Z = value;
						break;
					default:
						throw new IndexOutOfRangeException ("Invalid Vector3 index!");
				}
			}
		}


		//
		// Operators
		//
		public static Vector3 operator + (Vector3 a, Vector3 b)
		{
			return new Vector3 (a.x + b.x, a.y + b.y, a.z + b.z);
		}

		public static Vector3 operator / (Vector3 a, float d)
		{
			return new Vector3 (a.x / d, a.y / d, a.z / d);
		}

		public static bool operator == (Vector3 lhs, Vector3 rhs)
		{
			return Vector3.SqrMagnitude (lhs - rhs) < 9.99999944E-11f;
		}

		public static bool operator != (Vector3 lhs, Vector3 rhs)
		{
			return !(lhs == rhs);
		}

		public static Vector3 operator * (Vector3 a, float d)
		{
			return new Vector3 (a.x * d, a.y * d, a.z * d);
		}

		public static Vector3 operator * (float d, Vector3 a)
		{
			return new Vector3 (a.x * d, a.y * d, a.z * d);
		}

		public static Vector3 operator * (Vector3 a, Vector3 b)
		{
			return new Vector3 (a.x * b.x, a.y * b.y, a.z * b.z);
		}

		public static Vector3 operator - (Vector3 a, Vector3 b)
		{
			return new Vector3 (a.x - b.x, a.y - b.y, a.z - b.z);
		}

		public static Vector3 operator - (Vector3 a)
		{
			return new Vector3 (-a.x, -a.y, -a.z);
		}


		//
		// Properties
		//
		public float magnitude
		{
			get
			{
				return Mathf.Sqrt (vec.X * vec.X + vec.Y * vec.Y + vec.Z * vec.Z);
			}
		}

		public Vector3 normalized
		{
			get
			{
				return Vector3.Normalize (this);
			}
		}

		public float sqrMagnitude
		{
			get
			{
				return vec.X * vec.X + vec.Y * vec.Y + vec.Z * vec.Z;
			}
		}


		//
		// Static Methods
		//
		public static float Angle (Vector3 from, Vector3 to)
		{
			return Mathf.Acos (Mathf.Clamp (Vector3.Dot (from.normalized, to.normalized), -1f, 1f)) * 57.29578f;
		}


		public static Vector3 ClampMagnitude (Vector3 vector, float maxLength)
		{
			Vector3 result;
			if (vector.sqrMagnitude > maxLength * maxLength) {
				result = vector.normalized * maxLength;
			} else {
				result = vector;
			}
			return result;
		}

		public static Vector3 Cross (Vector3 lhs, Vector3 rhs)
		{
			return new Vector3 (lhs.y * rhs.z - lhs.z * rhs.y, lhs.z * rhs.x - lhs.x * rhs.z, lhs.x * rhs.y - lhs.y * rhs.x);
		}

		public static float Distance (Vector3 a, Vector3 b)
		{
			Vector3 vector = new Vector3 (a.x - b.x, a.y - b.y, a.z - b.z);
			return Mathf.Sqrt (vector.x * vector.x + vector.y * vector.y + vector.z * vector.z);
		}

		public static float Dot (Vector3 lhs, Vector3 rhs)
		{
			return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
		}

		public static Vector3 Lerp (Vector3 a, Vector3 b, float t)
		{
			t = Mathf.Clamp01 (t);
			return new Vector3 (a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t);
		}

		public static Vector3 LerpUnclamped (Vector3 a, Vector3 b, float t)
		{
			return new Vector3 (a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t);
		}

		public static float Magnitude (Vector3 vector)
		{
			return Mathf.Sqrt (vector.x * vector.x + vector.y * vector.y + vector.z * vector.z);
		}

		public static Vector3 Max (Vector3 lhs, Vector3 rhs)
		{
			return new Vector3 (Mathf.Max (lhs.x, rhs.x), Mathf.Max (lhs.y, rhs.y), Mathf.Max (lhs.z, rhs.z));
		}

		public static Vector3 Min (Vector3 lhs, Vector3 rhs)
		{
			return new Vector3 (Mathf.Min (lhs.x, rhs.x), Mathf.Min (lhs.y, rhs.y), Mathf.Min (lhs.z, rhs.z));
		}

		public static Vector3 MoveTowards (Vector3 current, Vector3 target, float maxDistanceDelta)
		{
			Vector3 a = target - current;
			float magnitude = a.magnitude;
			Vector3 result;
			if (magnitude <= maxDistanceDelta || magnitude < 1.401298E-45f) {
				result = target;
			} else {
				result = current + a / magnitude * maxDistanceDelta;
			}
			return result;
		}

		public static Vector3 Normalize (Vector3 value)
		{
			float num = Vector3.Magnitude (value);
			Vector3 result;
			if (num > 1E-05f) {
				result = value / num;
			} else {
				result = Vector3.zero;
			}
			return result;
		}

		/*public static void OrthoNormalize (ref Vector3 normal, ref Vector3 tangent)
		{
			Vector3.Internal_OrthoNormalize2 (ref normal, ref tangent);
		}

		public static void OrthoNormalize (ref Vector3 normal, ref Vector3 tangent, ref Vector3 binormal)
		{
			Vector3.Internal_OrthoNormalize3 (ref normal, ref tangent, ref binormal);
		}*/

		public static Vector3 Project (Vector3 vector, Vector3 onNormal)
		{
			float num = Vector3.Dot (onNormal, onNormal);
			Vector3 result;
			if (num < Mathf.Epsilon) {
				result = Vector3.zero;
			} else {
				result = onNormal * Vector3.Dot (vector, onNormal) / num;
			}
			return result;
		}

		public static Vector3 ProjectOnPlane (Vector3 vector, Vector3 planeNormal)
		{
			return vector - Vector3.Project (vector, planeNormal);
		}

		public static Vector3 Reflect (Vector3 inDirection, Vector3 inNormal)
		{
			return -2f * Vector3.Dot (inNormal, inDirection) * inNormal + inDirection;
		}

		/*public static Vector3 RotateTowards (Vector3 current, Vector3 target, float maxRadiansDelta, float maxMagnitudeDelta)
		{
			Vector3 result;
			Vector3.INTERNAL_CALL_RotateTowards (ref current, ref target, maxRadiansDelta, maxMagnitudeDelta, out result);
			return result;
		}*/

		public static Vector3 Scale (Vector3 a, Vector3 b)
		{
			return new Vector3 (a.x * b.x, a.y * b.y, a.z * b.z);
		}

		public static float SignedAngle (Vector3 from, Vector3 to, Vector3 axis)
		{
			Vector3 normalized = from.normalized;
			Vector3 normalized2 = to.normalized;
			float num = Mathf.Acos (Mathf.Clamp (Vector3.Dot (normalized, normalized2), -1f, 1f)) * 57.29578f;
			float num2 = Mathf.Sign (Vector3.Dot (axis, Vector3.Cross (normalized, normalized2)));
			return num * num2;
		}


		public static Vector3 Slerp (Vector3 a, Vector3 b, float t)
		{
			return SlerpUnclamped (a, b, Mathf.Clamp01 (t));
		}

)UNITYSRC"
R"UNITYSRC(		public static Vector3 SlerpUnclamped (Vector3 a, Vector3 b, float t)
		{
			float ma = a.magnitude;
			float mb = b.magnitude;
			if (ma < 1e-6f || mb < 1e-6f)
			{
				return LerpUnclamped (a, b, t);
			}
			Vector3 na = a / ma;
			Vector3 nb = b / mb;
			float dot = Mathf.Clamp (Dot (na, nb), -1f, 1f);
			float angle = Mathf.Acos (dot);
			if (angle < 1e-6f)
			{
				return LerpUnclamped (a, b, t);
			}
			if (Mathf.Abs (angle - Mathf.PI) < 1e-5f)
			{
				Vector3 perp = Cross (na, Mathf.Abs (na.x) < 0.9f ? Vector3.right : Vector3.up).normalized;
				float sinAngle = Mathf.Sin (angle);
				Vector3 dir = na * Mathf.Cos ((1f - t) * angle) + perp * Mathf.Sin ((1f - t) * angle);
				Vector3 dirB = nb * Mathf.Cos (t * angle) + perp * Mathf.Sin (t * angle);
				return LerpUnclamped (a, b, t).normalized * Mathf.LerpUnclamped (ma, mb, t) * 0.5f
					+ (dir * ma * (1f - t) + dirB * mb * t) * 0.5f;
			}
			float invSin = 1f / Mathf.Sin (angle);
			float wa = Mathf.Sin ((1f - t) * angle) * invSin;
			float wb = Mathf.Sin (t * angle) * invSin;
			return (na * wa + nb * wb) * Mathf.LerpUnclamped (ma, mb, t);
		}

		public static Vector3 SmoothDamp (Vector3 current, Vector3 target, ref Vector3 currentVelocity, float smoothTime)
		{
			float deltaTime = Time.deltaTime;
			float maxSpeed = float.PositiveInfinity;
			return Vector3.SmoothDamp (current, target, ref currentVelocity, smoothTime, maxSpeed, deltaTime);
		}

		public static Vector3 SmoothDamp (Vector3 current, Vector3 target, ref Vector3 currentVelocity, float smoothTime, float maxSpeed)
		{
			float deltaTime = Time.deltaTime;
			return Vector3.SmoothDamp (current, target, ref currentVelocity, smoothTime, maxSpeed, deltaTime);
		}

		public static Vector3 SmoothDamp (Vector3 current, Vector3 target, ref Vector3 currentVelocity, float smoothTime, float maxSpeed, float deltaTime)
		{
			smoothTime = Mathf.Max (0.0001f, smoothTime);
			float num = 2f / smoothTime;
			float num2 = num * deltaTime;
			float d = 1f / (1f + num2 + 0.48f * num2 * num2 + 0.235f * num2 * num2 * num2);
			Vector3 vector = current - target;
			Vector3 vector2 = target;
			float maxLength = maxSpeed * smoothTime;
			vector = Vector3.ClampMagnitude (vector, maxLength);
			target = current - vector;
			Vector3 vector3 = (currentVelocity + num * vector) * deltaTime;
			currentVelocity = (currentVelocity - num * vector3) * d;
			Vector3 vector4 = target + (vector + vector3) * d;
			if (Vector3.Dot (vector2 - current, vector4 - vector2) > 0f) {
				vector4 = vector2;
				currentVelocity = (vector4 - vector2) / deltaTime;
			}
			return vector4;
		}

		public static float SqrMagnitude (Vector3 vector)
		{
			return vector.x * vector.x + vector.y * vector.y + vector.z * vector.z;
		}

		//
		// Methods
		//
		public override bool Equals (object other)
		{
			bool result;
			if (!(other is Vector3)) {
				result = false;
			} else {
				Vector3 vector = (Vector3)other;
				result = (vec.X.Equals (vector.x) && vec.Y.Equals (vector.y) && vec.Z.Equals (vector.z));
			}
			return result;
		}

		public override int GetHashCode ()
		{
			return vec.X.GetHashCode () ^ vec.Y.GetHashCode () << 2 ^ vec.Z.GetHashCode () >> 2;
		}

		public void Normalize ()
		{
			float num = Vector3.Magnitude (this);
			if (num > 1E-05f) {
				vec.X /= num;
				vec.Y /= num;
				vec.Z /= num;
			} else {
				vec = Godot.Vector3.Zero;
			}
		}

		public void Scale (Vector3 scale)
		{
			vec.X *= scale.x;
			vec.Y *= scale.y;
			vec.Z *= scale.z;
		}

		public void Set (float newX, float newY, float newZ)
		{
			vec.X = newX;
			vec.Y = newY;
			vec.Z = newZ;
		}

		public string ToString (string format)
		{
			return string.Format ("({0}, {1}, {2})", vec.X.ToString (format), vec.Y.ToString (format), vec.Z.ToString (format));
		}

		public bool Compare(Vector3 other, float precision = 0.0001f)
		{
			float tolerance = precision > 0f ? 1f / precision : 0.0001f;
			Vector3 delta = this - other;
			return delta.sqrMagnitude < tolerance * tolerance;
		}

		public override string ToString ()
		{
			return string.Format ("({0:F1}, {1:F1}, {2:F1})", vec.X, vec.Y, vec.Z);
		}
	}
}

namespace UnityEngine
{
	/// <summary>
	/// A mathematical plane in 3D space. Mirrors UnityEngine.Plane so geometry
	/// queries in converted scripts (camera collision, clipping, ray tests) work.
	/// </summary>
	public struct Plane
	{
		private Vector3 m_Normal;
		private float m_Distance;

		public Vector3 normal
		{
			get => m_Normal;
			set
			{
				m_Normal = value.normalized;
			}
		}

		public float distance
		{
			get => m_Distance;
			set => m_Distance = value;
		}

		public Plane(Vector3 inNormal, Vector3 inPoint)
		{
			m_Normal = inNormal.normalized;
			m_Distance = -Vector3.Dot(m_Normal, inPoint);
		}

		public Plane(Vector3 inNormal, float d)
		{
			m_Normal = inNormal.normalized;
			m_Distance = d;
		}

		public Plane(Vector3 a, Vector3 b, Vector3 c)
		{
			m_Normal = Vector3.Cross(b - a, c - a).normalized;
			m_Distance = -Vector3.Dot(m_Normal, a);
		}

		public void SetNormalAndPosition(Vector3 inNormal, Vector3 inPoint)
		{
			m_Normal = inNormal.normalized;
			m_Distance = -Vector3.Dot(m_Normal, inPoint);
		}

		public void Set3Points(Vector3 a, Vector3 b, Vector3 c)
		{
			m_Normal = Vector3.Cross(b - a, c - a).normalized;
			m_Distance = -Vector3.Dot(m_Normal, a);
		}

		public void Flip()
		{
			m_Normal = -m_Normal;
			m_Distance = -m_Distance;
		}

		public void Translate(Vector3 translation)
		{
			m_Distance += Vector3.Dot(m_Normal, translation);
		}

		public static Plane Translate(Plane plane, Vector3 translation)
		{
			plane.Translate(translation);
			return plane;
		}

		public Vector3 ClosestPointOnPlane(Vector3 point)
		{
			float dist = Vector3.Dot(m_Normal, point) + m_Distance;
			return point - m_Normal * dist;
		}

		public float GetDistanceToPoint(Vector3 point)
		{
			return Vector3.Dot(m_Normal, point) + m_Distance;
		}

		public bool GetSide(Vector3 point)
		{
			return GetDistanceToPoint(point) > 0f;
		}

		public bool SameSide(Vector3 inPt0, Vector3 inPt1)
		{
			float d0 = GetDistanceToPoint(inPt0);
			float d1 = GetDistanceToPoint(inPt1);
			return (d0 > 0f && d1 > 0f) || (d0 <= 0f && d1 <= 0f);
		}

		public bool Raycast(Ray ray, out float enter)
		{
			float vdot = Vector3.Dot(ray.direction, m_Normal);
			float ndot = -Vector3.Dot(ray.origin, m_Normal) - m_Distance;
			if (Mathf.Approximately(vdot, 0f))
			{
				enter = 0f;
				return false;
			}
			enter = ndot / vdot;
			return enter > 0f;
		}
	}
}

namespace UnityEngine
{
	public struct Pose
	{
		public Vector3 position;
		public Quaternion rotation;

		public Vector3 forward => rotation * Vector3.forward;
		public Vector3 up => rotation * Vector3.up;
		public Vector3 right => rotation * Vector3.right;

		public Pose(Vector3 position, Quaternion rotation)
		{
			this.position = position;
			this.rotation = rotation;
		}

		public Pose(Vector3 position)
			: this(position, Quaternion.identity) { }

		public Pose(Transform transform)
			: this(transform != null ? transform.position : Vector3.zero,
				transform != null ? transform.rotation : Quaternion.identity) { }

		public static Pose identity => new Pose(Vector3.zero, Quaternion.identity);

		public Vector3 GetTransformedBy(Pose lhs)
		{
			return lhs.position + lhs.rotation * position;
		}

		public static Pose operator *(Pose lhs, Pose rhs)
		{
			return new Pose(lhs.position + lhs.rotation * rhs.position, lhs.rotation * rhs.rotation);
		}

		public override string ToString() => $"Position: {position}, Rotation: {rotation}";
	}
}

namespace UnityEngine
{
	public struct RectInt : IEquatable<RectInt>
	{
		private int m_XMin;
		private int m_YMin;
		private int m_Width;
		private int m_Height;

		public int x
		{
			get => m_XMin;
			set => m_XMin = value;
		}

		public int y
		{
			get => m_YMin;
			set => m_YMin = value;
		}

		public int width
		{
			get => m_Width;
			set => m_Width = value;
		}

		public int height
		{
			get => m_Height;
)UNITYSRC"
R"UNITYSRC(			set => m_Height = value;
		}

		public int xMin
		{
			get => Math.Min(m_XMin, m_XMin + m_Width);
			set
			{
				int xMax = this.xMax;
				m_XMin = value;
				m_Width = xMax - m_XMin;
			}
		}

		public int yMin
		{
			get => Math.Min(m_YMin, m_YMin + m_Height);
			set
			{
				int yMax = this.yMax;
				m_YMin = value;
				m_Height = yMax - m_YMin;
			}
		}

		public int xMax
		{
			get => m_XMin + m_Width;
			set => m_Width = value - m_XMin;
		}

		public int yMax
		{
			get => m_YMin + m_Height;
			set => m_Height = value - m_YMin;
		}

		public Vector2Int position
		{
			get => new Vector2Int(m_XMin, m_YMin);
			set
			{
				m_XMin = value.x;
				m_YMin = value.y;
			}
		}

		public Vector2Int size
		{
			get => new Vector2Int(m_Width, m_Height);
			set
			{
				m_Width = value.x;
				m_Height = value.y;
			}
		}

		public Vector2Int min
		{
			get => new Vector2Int(xMin, yMin);
			set
			{
				xMin = value.x;
				yMin = value.y;
			}
		}

		public Vector2Int max
		{
			get => new Vector2Int(xMax, yMax);
			set
			{
				xMax = value.x;
				yMax = value.y;
			}
		}

		public Vector2 center => new Vector2(m_XMin + m_Width / 2f, m_YMin + m_Height / 2f);

		public RectInt(int xMin, int yMin, int width, int height)
		{
			m_XMin = xMin;
			m_YMin = yMin;
			m_Width = width;
			m_Height = height;
		}

		public RectInt(Vector2Int position, Vector2Int size)
		{
			m_XMin = position.x;
			m_YMin = position.y;
			m_Width = size.x;
			m_Height = size.y;
		}

		public void SetMinMax(Vector2Int minPosition, Vector2Int maxPosition)
		{
			min = minPosition;
			max = maxPosition;
		}

		public bool Contains(Vector2Int position) => position.x >= xMin && position.x < xMax && position.y >= yMin && position.y < yMax;

		public bool Overlaps(RectInt other) => other.xMin < xMax && other.xMax > xMin && other.yMin < yMax && other.yMax > yMin;

		public bool Equals(RectInt other) => m_XMin == other.m_XMin && m_YMin == other.m_YMin && m_Width == other.m_Width && m_Height == other.m_Height;

		public override bool Equals(object obj) => obj is RectInt other && Equals(other);

		public override int GetHashCode() => HashCode.Combine(m_XMin, m_YMin, m_Width, m_Height);

		public static bool operator ==(RectInt left, RectInt right) => left.Equals(right);

		public static bool operator !=(RectInt left, RectInt right) => !left.Equals(right);

		public override string ToString() => $"(x:{x}, y:{y}, width:{width}, height:{height})";

		public static RectInt zero => new RectInt(0, 0, 0, 0);
	}
}

namespace Unity.Mathematics
{
	public struct half
	{
		public float value;
		public half(float value) { this.value = value; }
		public static implicit operator float(half h) => h.value;
		public static implicit operator half(float f) => new half(f);
		public override string ToString() => value.ToString();
	}

	public struct bool2
	{
		public bool x, y;
		public bool2(bool x, bool y) { this.x = x; this.y = y; }
		public static bool2 operator &(bool2 a, bool2 b) => new bool2(a.x & b.x, a.y & b.y);
		public static bool2 operator |(bool2 a, bool2 b) => new bool2(a.x | b.x, a.y | b.y);
		public static implicit operator bool2(bool b) => new bool2(b, b);
	}

	public struct bool3
	{
		public bool x, y, z;
		public bool3(bool x, bool y, bool z) { this.x = x; this.y = y; this.z = z; }
		public static bool3 operator &(bool3 a, bool3 b) => new bool3(a.x & b.x, a.y & b.y, a.z & b.z);
		public static bool3 operator |(bool3 a, bool3 b) => new bool3(a.x | b.x, a.y | b.y, a.z | b.z);
	}

	public struct bool4
	{
		public bool x, y, z, w;
		public bool4(bool x, bool y, bool z, bool w) { this.x = x; this.y = y; this.z = z; this.w = w; }
		public static bool4 operator &(bool4 a, bool4 b) => new bool4(a.x & b.x, a.y & b.y, a.z & b.z, a.w & b.w);
		public static bool4 operator |(bool4 a, bool4 b) => new bool4(a.x | b.x, a.y | b.y, a.z | b.z, a.w | b.w);
	}

	public struct float2
	{
		public float x, y;
		public float2(float x, float y) { this.x = x; this.y = y; }
		public float2(float v) { x = v; y = v; }
		public static readonly float2 zero = new float2(0f, 0f);
		public static readonly float2 one = new float2(1f, 1f);
		public static readonly float2 up = new float2(0f, 1f);
		public static readonly float2 down = new float2(0f, -1f);
		public static readonly float2 left = new float2(-1f, 0f);
		public static readonly float2 right = new float2(1f, 0f);
		public static float2 operator +(float2 a, float2 b) => new float2(a.x + b.x, a.y + b.y);
		public static float2 operator -(float2 a, float2 b) => new float2(a.x - b.x, a.y - b.y);
		public static float2 operator -(float2 a) => new float2(-a.x, -a.y);
		public static float2 operator *(float2 a, float b) => new float2(a.x * b, a.y * b);
		public static float2 operator *(float a, float2 b) => new float2(a * b.x, a * b.y);
		public static float2 operator *(float2 a, float2 b) => new float2(a.x * b.x, a.y * b.y);
		public static float2 operator /(float2 a, float b) => new float2(a.x / b, a.y / b);
		public static float2 operator /(float2 a, float2 b) => new float2(a.x / b.x, a.y / b.y);
		public static implicit operator float2(UnityEngine.Vector2 v) => new float2(v.x, v.y);
		public static implicit operator UnityEngine.Vector2(float2 v) => new UnityEngine.Vector2(v.x, v.y);
		public static implicit operator float2(float v) => new float2(v, v);
		public override string ToString() => $"float2({x}, {y})";
	}

	public struct float3
	{
		public float x, y, z;
		public float3(float x, float y, float z) { this.x = x; this.y = y; this.z = z; }
		public float3(float v) { x = v; y = v; z = v; }
		public float3(float2 xy, float z) { x = xy.x; y = xy.y; this.z = z; }
		public static readonly float3 zero = new float3(0f, 0f, 0f);
		public static readonly float3 one = new float3(1f, 1f, 1f);
		public static readonly float3 up = new float3(0f, 1f, 0f);
		public static readonly float3 down = new float3(0f, -1f, 0f);
		public static readonly float3 forward = new float3(0f, 0f, 1f);
		public static readonly float3 back = new float3(0f, 0f, -1f);
		public static readonly float3 left = new float3(-1f, 0f, 0f);
		public static readonly float3 right = new float3(1f, 0f, 0f);
		public static float3 operator +(float3 a, float3 b) => new float3(a.x + b.x, a.y + b.y, a.z + b.z);
		public static float3 operator -(float3 a, float3 b) => new float3(a.x - b.x, a.y - b.y, a.z - b.z);
		public static float3 operator -(float3 a) => new float3(-a.x, -a.y, -a.z);
		public static float3 operator *(float3 a, float b) => new float3(a.x * b, a.y * b, a.z * b);
		public static float3 operator *(float a, float3 b) => new float3(a * b.x, a * b.y, a * b.z);
		public static float3 operator *(float3 a, float3 b) => new float3(a.x * b.x, a.y * b.y, a.z * b.z);
		public static float3 operator /(float3 a, float b) => new float3(a.x / b, a.y / b, a.z / b);
		public static float3 operator /(float3 a, float3 b) => new float3(a.x / b.x, a.y / b.y, a.z / b.z);
		public static implicit operator float3(UnityEngine.Vector3 v) => new float3(v.x, v.y, v.z);
		public static implicit operator UnityEngine.Vector3(float3 v) => new UnityEngine.Vector3(v.x, v.y, v.z);
		public static implicit operator float3(float v) => new float3(v, v, v);
		public override string ToString() => $"float3({x}, {y}, {z})";
	}

	public struct float4
	{
		public float x, y, z, w;
		public float4(float x, float y, float z, float w) { this.x = x; this.y = y; this.z = z; this.w = w; }
		public float4(float v) { x = v; y = v; z = v; w = v; }
		public float4(float3 xyz, float w) { x = xyz.x; y = xyz.y; z = xyz.z; this.w = w; }
		public float4(float2 xy, float2 zw) { x = xy.x; y = xy.y; z = zw.x; w = zw.y; }
		public static readonly float4 zero = new float4(0f);
		public static readonly float4 one = new float4(1f);
		public static float4 operator +(float4 a, float4 b) => new float4(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
		public static float4 operator -(float4 a, float4 b) => new float4(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
)UNITYSRC"
R"UNITYSRC(		public static float4 operator -(float4 a) => new float4(-a.x, -a.y, -a.z, -a.w);
		public static float4 operator *(float4 a, float b) => new float4(a.x * b, a.y * b, a.z * b, a.w * b);
		public static float4 operator *(float a, float4 b) => new float4(a * b.x, a * b.y, a * b.z, a * b.w);
		public static float4 operator *(float4 a, float4 b) => new float4(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w);
		public static float4 operator /(float4 a, float b) => new float4(a.x / b, a.y / b, a.z / b, a.w / b);
		public static float4 operator /(float4 a, float4 b) => new float4(a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w);
		public static implicit operator float4(UnityEngine.Vector4 v) => new float4(v.x, v.y, v.z, v.w);
		public static implicit operator UnityEngine.Vector4(float4 v) => new UnityEngine.Vector4(v.x, v.y, v.z, v.w);
		public static implicit operator float4(float v) => new float4(v);
		public static implicit operator float4(UnityEngine.Color c) => new float4(c.r, c.g, c.b, c.a);
		public static implicit operator UnityEngine.Color(float4 v) => new UnityEngine.Color(v.x, v.y, v.z, v.w);
		public override string ToString() => $"float4({x}, {y}, {z}, {w})";
	}

	public struct double2
	{
		public double x, y;
		public double2(double x, double y) { this.x = x; this.y = y; }
		public static implicit operator double2(UnityEngine.Vector2 v) => new double2(v.x, v.y);
	}

	public struct double3
	{
		public double x, y, z;
		public double3(double x, double y, double z) { this.x = x; this.y = y; this.z = z; }
		public static implicit operator double3(UnityEngine.Vector3 v) => new double3(v.x, v.y, v.z);
	}

	public struct double4
	{
		public double x, y, z, w;
		public double4(double x, double y, double z, double w) { this.x = x; this.y = y; this.z = z; this.w = w; }
	}

	public struct int2
	{
		public int x, y;
		public int2(int x, int y) { this.x = x; this.y = y; }
		public int2(int v) { x = v; y = v; }
		public static readonly int2 zero = new int2(0);
		public static int2 operator +(int2 a, int2 b) => new int2(a.x + b.x, a.y + b.y);
		public static int2 operator -(int2 a, int2 b) => new int2(a.x - b.x, a.y - b.y);
		public static int2 operator *(int2 a, int b) => new int2(a.x * b, a.y * b);
		public static implicit operator int2(UnityEngine.Vector2Int v) => new int2(v.x, v.y);
		public static implicit operator UnityEngine.Vector2Int(int2 v) => new UnityEngine.Vector2Int(v.x, v.y);
		public override string ToString() => $"int2({x}, {y})";
	}

	public struct int3
	{
		public int x, y, z;
		public int3(int x, int y, int z) { this.x = x; this.y = y; this.z = z; }
		public int3(int v) { x = v; y = v; z = v; }
		public static readonly int3 zero = new int3(0);
		public static int3 operator +(int3 a, int3 b) => new int3(a.x + b.x, a.y + b.y, a.z + b.z);
		public static int3 operator -(int3 a, int3 b) => new int3(a.x - b.x, a.y - b.y, a.z - b.z);
		public static int3 operator *(int3 a, int b) => new int3(a.x * b, a.y * b, a.z * b);
		public static implicit operator int3(UnityEngine.Vector3Int v) => new int3(v.x, v.y, v.z);
		public static implicit operator UnityEngine.Vector3Int(int3 v) => new UnityEngine.Vector3Int(v.x, v.y, v.z);
		public override string ToString() => $"int3({x}, {y}, {z})";
	}

	public struct int4
	{
		public int x, y, z, w;
		public int4(int x, int y, int z, int w) { this.x = x; this.y = y; this.z = z; this.w = w; }
		public int4(int v) { x = v; y = v; z = v; w = v; }
		public static readonly int4 zero = new int4(0);
		public static int4 operator +(int4 a, int4 b) => new int4(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
		public static int4 operator -(int4 a, int4 b) => new int4(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
	}

	public struct uint2
	{
		public uint x, y;
		public uint2(uint x, uint y) { this.x = x; this.y = y; }
		public uint2(uint v) { x = v; y = v; }
	}

	public struct uint3
	{
		public uint x, y, z;
		public uint3(uint x, uint y, uint z) { this.x = x; this.y = y; this.z = z; }
		public uint3(uint v) { x = v; y = v; z = v; }
	}

	public struct uint4
	{
		public uint x, y, z, w;
		public uint4(uint x, uint y, uint z, uint w) { this.x = x; this.y = y; this.z = z; this.w = w; }
		public uint4(uint v) { x = v; y = v; z = v; w = v; }
	}

	public struct quaternion
	{
		public float x, y, z, w;
		public quaternion(float x, float y, float z, float w) { this.x = x; this.y = y; this.z = z; this.w = w; }
		public static readonly quaternion identity = new quaternion(0f, 0f, 0f, 1f);
		public static quaternion operator *(quaternion a, quaternion b)
		{
			return new quaternion(
					a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
					a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
					a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
					a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z);
		}
		public static quaternion operator *(quaternion q, float s) => new quaternion(q.x * s, q.y * s, q.z * s, q.w * s);
		public static float3 operator *(quaternion q, float3 v)
		{
			float x2 = q.x * 2f, y2 = q.y * 2f, z2 = q.z * 2f;
			float xx = q.x * x2, yy = q.y * y2, zz = q.z * z2;
			float xy = q.x * y2, xz = q.x * z2, yz = q.y * z2;
			float wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;
			return new float3(
					(1f - (yy + zz)) * v.x + (xy - wz) * v.y + (xz + wy) * v.z,
					(xy + wz) * v.x + (1f - (xx + zz)) * v.y + (yz - wx) * v.z,
					(xz - wy) * v.x + (yz + wx) * v.y + (1f - (xx + yy)) * v.z);
		}
		public static implicit operator quaternion(UnityEngine.Quaternion q) => new quaternion(q.x, q.y, q.z, q.w);
		public static implicit operator UnityEngine.Quaternion(quaternion q) => new UnityEngine.Quaternion(q.x, q.y, q.z, q.w);
		public override string ToString() => $"quaternion({x}, {y}, {z}, {w})";
	}

	public struct float2x2
	{
		public float c0x, c0y, c1x, c1y;
		public float2x2(float m00, float m01, float m10, float m11) { c0x = m00; c0y = m10; c1x = m01; c1y = m11; }
		public static readonly float2x2 identity = new float2x2(1f, 0f, 0f, 1f);
	}

	public struct float3x3
	{
		public float3 c0, c1, c2;
		public float3x3(float3 c0, float3 c1, float3 c2) { this.c0 = c0; this.c1 = c1; this.c2 = c2; }
		public float3x3(float m00, float m01, float m02, float m10, float m11, float m12, float m20, float m21, float m22)
		{
			c0 = new float3(m00, m10, m20);
			c1 = new float3(m01, m11, m21);
			c2 = new float3(m02, m12, m22);
		}
		public static readonly float3x3 identity = new float3x3(1f, 0f, 0f, 0f, 1f, 0f, 0f, 0f, 1f);
		public static float3 operator *(float3x3 m, float3 v) => m.c0 * v.x + m.c1 * v.y + m.c2 * v.z;
	}

	public struct float4x4
	{
		public float4 c0, c1, c2, c3;
		public float4x4(float4 c0, float4 c1, float4 c2, float4 c3) { this.c0 = c0; this.c1 = c1; this.c2 = c2; this.c3 = c3; }
		public static readonly float4x4 identity = new float4x4(new float4(1f, 0f, 0f, 0f), new float4(0f, 1f, 0f, 0f), new float4(0f, 0f, 1f, 0f), new float4(0f, 0f, 0f, 1f));
	}

	public static class math
	{
		public const float PI = 3.14159265358979f;
		public const float TAU = 6.28318530717959f;
		public const float Infinity = float.PositiveInfinity;
		public const float NegativeInfinity = float.NegativeInfinity;
		public const float NaN = float.NaN;
		public const float Deg2Rad = PI / 180f;
		public const float Rad2Deg = 180f / PI;

		public static float clamp(float x, float a, float b) => x < a ? a : (x > b ? b : x);
		public static int clamp(int x, int a, int b) => x < a ? a : (x > b ? b : x);
		public static double clamp(double x, double a, double b) => x < a ? a : (x > b ? b : x);
		public static float2 clamp(float2 x, float2 a, float2 b) => new float2(clamp(x.x, a.x, b.x), clamp(x.y, a.y, b.y));
		public static float3 clamp(float3 x, float3 a, float3 b) => new float3(clamp(x.x, a.x, b.x), clamp(x.y, a.y, b.y), clamp(x.z, a.z, b.z));
		public static float4 clamp(float4 x, float4 a, float4 b) => new float4(clamp(x.x, a.x, b.x), clamp(x.y, a.y, b.y), clamp(x.z, a.z, b.z), clamp(x.w, a.w, b.w));
		public static float clamp01(float x) => clamp(x, 0f, 1f);

)UNITYSRC"
R"UNITYSRC(		public static float lerp(float a, float b, float t) => a + (b - a) * clamp01(t);
		public static float2 lerp(float2 a, float2 b, float t) => a + (b - a) * clamp01(t);
		public static float3 lerp(float3 a, float3 b, float t) => a + (b - a) * clamp01(t);
		public static float4 lerp(float4 a, float4 b, float t) => a + (b - a) * clamp01(t);
		public static float unlerp(float a, float b, float x) => Math.Abs(b - a) > 1e-12f ? (x - a) / (b - a) : 0f;
		public static float remap(float x, float a, float b, float c, float d) => lerp(c, d, unlerp(a, b, x));

		public static float min(float a, float b) => a < b ? a : b;
		public static float max(float a, float b) => a > b ? a : b;
		public static int min(int a, int b) => a < b ? a : b;
		public static int max(int a, int b) => a > b ? a : b;
		public static float2 min(float2 a, float2 b) => new float2(min(a.x, b.x), min(a.y, b.y));
		public static float3 min(float3 a, float3 b) => new float3(min(a.x, b.x), min(a.y, b.y), min(a.z, b.z));
		public static float4 min(float4 a, float4 b) => new float4(min(a.x, b.x), min(a.y, b.y), min(a.z, b.z), min(a.w, b.w));
		public static float2 max(float2 a, float2 b) => new float2(max(a.x, b.x), max(a.y, b.y));
		public static float3 max(float3 a, float3 b) => new float3(max(a.x, b.x), max(a.y, b.y), max(a.z, b.z));
		public static float4 max(float4 a, float4 b) => new float4(max(a.x, b.x), max(a.y, b.y), max(a.z, b.z), max(a.w, b.w));

		public static float abs(float x) => Math.Abs(x);
		public static int abs(int x) => Math.Abs(x);
		public static float2 abs(float2 x) => new float2(abs(x.x), abs(x.y));
		public static float3 abs(float3 x) => new float3(abs(x.x), abs(x.y), abs(x.z));
		public static float4 abs(float4 x) => new float4(abs(x.x), abs(x.y), abs(x.z), abs(x.w));
		public static float sign(float x) => x > 0f ? 1f : (x < 0f ? -1f : 0f);
		public static float sin(float x) => (float)Math.Sin(x);
		public static float cos(float x) => (float)Math.Cos(x);
		public static float tan(float x) => (float)Math.Tan(x);
		public static float asin(float x) => (float)Math.Asin(x);
		public static float acos(float x) => (float)Math.Acos(x);
		public static float atan(float x) => (float)Math.Atan(x);
		public static float atan2(float y, float x) => (float)Math.Atan2(y, x);
		public static float sqrt(float x) => (float)Math.Sqrt(x);
		public static float rsqrt(float x) => 1f / (float)Math.Sqrt(x);
		public static float pow(float x, float y) => (float)Math.Pow(x, y);
		public static float exp(float x) => (float)Math.Exp(x);
		public static float log(float x) => (float)Math.Log(x);
		public static float log2(float x) => (float)Math.Log(x, 2);
		public static float log10(float x) => (float)Math.Log10(x);
		public static float floor(float x) => (float)Math.Floor(x);
		public static float ceil(float x) => (float)Math.Ceiling(x);
		public static float round(float x) => (float)Math.Round(x);
		public static float trunc(float x) => (float)Math.Truncate(x);
		public static float frac(float x) => x - floor(x);
		public static float fmod(float x, float y) => x % y;
		public static float saturate(float x) => clamp01(x);
		public static float radians(float x) => x * Deg2Rad;
		public static float degrees(float x) => x * Rad2Deg;
		public static float step(float y, float x) => x >= y ? 1f : 0f;
		public static float smoothstep(float a, float b, float x)
		{
			float t = clamp01((x - a) / (b - a));
			return t * t * (3f - 2f * t);
		}
		public static bool isfinite(float x) => !float.IsNaN(x) && !float.IsInfinity(x);
		public static bool isinf(float x) => float.IsInfinity(x);
		public static bool isnan(float x) => float.IsNaN(x);
		public static float dot(float2 a, float2 b) => a.x * b.x + a.y * b.y;
		public static float dot(float3 a, float3 b) => a.x * b.x + a.y * b.y + a.z * b.z;
		public static float dot(float4 a, float4 b) => a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
		public static float3 cross(float3 a, float3 b) => new float3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
		public static float length(float2 v) => sqrt(dot(v, v));
		public static float length(float3 v) => sqrt(dot(v, v));
		public static float length(float4 v) => sqrt(dot(v, v));
		public static float length(float v) => abs(v);
		public static float lengthsq(float2 v) => dot(v, v);
		public static float lengthsq(float3 v) => dot(v, v);
		public static float lengthsq(float4 v) => dot(v, v);
		public static float distance(float2 a, float2 b) => length(a - b);
		public static float distance(float3 a, float3 b) => length(a - b);
		public static float distance(float4 a, float4 b) => length(a - b);
		public static float2 normalize(float2 v) { float l = length(v); return l > 1e-12f ? v / l : float2.zero; }
		public static float3 normalize(float3 v) { float l = length(v); return l > 1e-12f ? v / l : float3.zero; }
		public static float4 normalize(float4 v) { float l = length(v); return l > 1e-12f ? v / l : float4.zero; }
		public static float3 mul(float3x3 m, float3 v) => m * v;
		public static float4 mul(float4x4 m, float4 v) => m.c0 * v.x + m.c1 * v.y + m.c2 * v.z + m.c3 * v.w;
		public static float3 mul(quaternion q, float3 v) => q * v;
		public static bool any(bool2 v) => v.x || v.y;
		public static bool any(bool3 v) => v.x || v.y || v.z;
		public static bool any(bool4 v) => v.x || v.y || v.z || v.w;
		public static bool all(bool2 v) => v.x && v.y;
		public static bool all(bool3 v) => v.x && v.y && v.z;
		public static bool all(bool4 v) => v.x && v.y && v.z && v.w;
		public static float3 forward(float3 v) => normalize(v);
		public static float select(float a, float b, bool c) => c ? b : a;
		public static float3 select(float3 a, float3 b, bool3 c) => new float3(c.x ? b.x : a.x, c.y ? b.y : a.y, c.z ? b.z : a.z);
		public static float3 project(float3 a, float3 b)
		{
			float denom = dot(b, b);
			return denom > 1e-12f ? b * (dot(a, b) / denom) : float3.zero;
		}
		public static float3 reflect(float3 i, float3 n) => i - 2f * dot(n, i) * n;
		public static float3 rotate(float3 v, quaternion q) => q * v;
		public static quaternion normalize(quaternion q)
		{
			float l = sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
			return l > 1e-12f ? new quaternion(q.x / l, q.y / l, q.z / l, q.w / l) : quaternion.identity;
		}
	}

	public struct Random
	{
		private uint _state;

		public Random(uint seed) { _state = seed == 0 ? 1u : seed; }

		private uint NextUInt()
		{
			_state = _state * 747796405u + 2891336453u;
			uint result = ((_state >> ((int)((_state >> 28) + 4u))) ^ _state) * 277803737u;
			return (result >> 22) ^ result;
		}

		public float NextFloat() => (NextUInt() & 0x00FFFFFFu) / 16777216f;
		public float NextFloat(float min, float max) => min + NextFloat() * (max - min);
		public int NextInt() => (int)(NextUInt() & 0x7FFFFFFFu);
		public int NextInt(int min, int max) => min + (int)(NextUInt() % (uint)Math.Max(1, max - min));
		public float2 NextFloat2() => new float2(NextFloat(), NextFloat());
		public float3 NextFloat3() => new float3(NextFloat(), NextFloat(), NextFloat());
		public float4 NextFloat4() => new float4(NextFloat(), NextFloat(), NextFloat(), NextFloat());
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/Vector3Int.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>
	/// Representation of 3D vectors and points using integers.
	/// </summary>
	public struct Vector3Int : IEquatable<Vector3Int>
	{
		public int x;
		public int y;
		public int z;

		public static readonly Vector3Int zero    = new Vector3Int(0, 0, 0);
		public static readonly Vector3Int one     = new Vector3Int(1, 1, 1);
		public static readonly Vector3Int up      = new Vector3Int(0, 1, 0);
		public static readonly Vector3Int down    = new Vector3Int(0, -1, 0);
		public static readonly Vector3Int left    = new Vector3Int(-1, 0, 0);
		public static readonly Vector3Int right   = new Vector3Int(1, 0, 0);
		public static readonly Vector3Int forward = new Vector3Int(0, 0, 1);
		public static readonly Vector3Int back    = new Vector3Int(0, 0, -1);

		public Vector3Int(int x, int y, int z) { this.x = x; this.y = y; this.z = z; }

		public float magnitude => Mathf.Sqrt(x * x + y * y + z * z);
		public int sqrMagnitude => x * x + y * y + z * z;

		public int this[int index]
		{
			get => index switch { 0 => x, 1 => y, 2 => z, _ => throw new IndexOutOfRangeException() };
			set { switch (index) { case 0: x = value; break; case 1: y = value; break; case 2: z = value; break; default: throw new IndexOutOfRangeException(); } }
		}

		public void Set(int newX, int newY, int newZ) { x = newX; y = newY; z = newZ; }
		public void Clamp(Vector3Int min, Vector3Int max)
		{
			x = Math.Max(min.x, Math.Min(max.x, x));
			y = Math.Max(min.y, Math.Min(max.y, y));
			z = Math.Max(min.z, Math.Min(max.z, z));
		}

		public static float Distance(Vector3Int a, Vector3Int b) => (a - b).magnitude;
		public static Vector3Int Min(Vector3Int a, Vector3Int b) => new Vector3Int(Math.Min(a.x, b.x), Math.Min(a.y, b.y), Math.Min(a.z, b.z));
		public static Vector3Int Max(Vector3Int a, Vector3Int b) => new Vector3Int(Math.Max(a.x, b.x), Math.Max(a.y, b.y), Math.Max(a.z, b.z));
		public static Vector3Int Scale(Vector3Int a, Vector3Int b) => new Vector3Int(a.x * b.x, a.y * b.y, a.z * b.z);

		public static Vector3Int FloorToInt(Vector3 v) => new Vector3Int(Mathf.FloorToInt(v.x), Mathf.FloorToInt(v.y), Mathf.FloorToInt(v.z));
		public static Vector3Int CeilToInt(Vector3 v)  => new Vector3Int(Mathf.CeilToInt(v.x),  Mathf.CeilToInt(v.y),  Mathf.CeilToInt(v.z));
		public static Vector3Int RoundToInt(Vector3 v) => new Vector3Int(Mathf.RoundToInt(v.x), Mathf.RoundToInt(v.y), Mathf.RoundToInt(v.z));

		public static Vector3Int operator +(Vector3Int a, Vector3Int b) => new Vector3Int(a.x + b.x, a.y + b.y, a.z + b.z);
		public static Vector3Int operator -(Vector3Int a, Vector3Int b) => new Vector3Int(a.x - b.x, a.y - b.y, a.z - b.z);
		public static Vector3Int operator *(Vector3Int a, Vector3Int b) => new Vector3Int(a.x * b.x, a.y * b.y, a.z * b.z);
		public static Vector3Int operator *(Vector3Int a, int b) => new Vector3Int(a.x * b, a.y * b, a.z * b);
		public static Vector3Int operator *(int a, Vector3Int b) => new Vector3Int(a * b.x, a * b.y, a * b.z);
		public static Vector3Int operator /(Vector3Int a, int b) => new Vector3Int(a.x / b, a.y / b, a.z / b);
		public static Vector3Int operator -(Vector3Int a) => new Vector3Int(-a.x, -a.y, -a.z);

		public static bool operator ==(Vector3Int a, Vector3Int b) => a.x == b.x && a.y == b.y && a.z == b.z;
		public static bool operator !=(Vector3Int a, Vector3Int b) => !(a == b);

		public static implicit operator Vector3(Vector3Int v) => new Vector3(v.x, v.y, v.z);
		public static explicit operator Vector3Int(Vector3 v) => new Vector3Int((int)v.x, (int)v.y, (int)v.z);

		public bool Equals(Vector3Int other) => x == other.x && y == other.y && z == other.z;
		public override bool Equals(object? obj) => obj is Vector3Int v && Equals(v);
		public override int GetHashCode() => x.GetHashCode() ^ (y.GetHashCode() << 2) ^ (z.GetHashCode() >> 2);
		public override string ToString() => $"({x}, {y}, {z})";
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Data/Vector4.cs)UNITYPATH", R"UNITYSRC(using System;
using UnityEngine.Scripting;

namespace UnityEngine
{
	[UsedByNativeCode]
	public struct Vector4
	{
		//
		// Static Fields
		//
		public const float kEpsilon = 1E-05f;

		private static readonly Vector4 positiveInfinityVector = new Vector4 (float.PositiveInfinity, float.PositiveInfinity, float.PositiveInfinity, float.PositiveInfinity);

		private static readonly Vector4 oneVector = new Vector4 (1f, 1f, 1f, 1f);

		private static readonly Vector4 zeroVector = new Vector4 (0f, 0f, 0f, 0f);

		private static readonly Vector4 negativeInfinityVector = new Vector4 (float.NegativeInfinity, float.NegativeInfinity, float.NegativeInfinity, float.NegativeInfinity);

		//
		// Fields
		//
		public float z;

		public float y;

		public float x;

		public float w;

		//
		// Static Properties
		//
		public static Vector4 negativeInfinity {
			get {
				return Vector4.negativeInfinityVector;
			}
		}

		public static Vector4 one {
			get {
				return Vector4.oneVector;
			}
		}

		public static Vector4 positiveInfinity {
			get {
				return Vector4.positiveInfinityVector;
			}
		}

		public static Vector4 zero {
			get {
				return Vector4.zeroVector;
			}
		}

		//
		// Properties
		//
		public float magnitude {
			get {
				return Mathf.Sqrt (Vector4.Dot (this, this));
			}
		}

		public Vector4 normalized {
			get {
				return Vector4.Normalize (this);
			}
		}

		public float sqrMagnitude {
			get {
				return Vector4.Dot (this, this);
			}
		}

		//
		// Indexer
		//
		public float this [int index] {
			get {
				float result;
				switch (index) {
					case 0:
						result = this.x;
						break;
					case 1:
						result = this.y;
						break;
					case 2:
						result = this.z;
						break;
					case 3:
						result = this.w;
						break;
					default:
						throw new IndexOutOfRangeException ("Invalid Vector4 index!");
				}
				return result;
			}
			set {
				switch (index) {
					case 0:
						this.x = value;
						break;
					case 1:
						this.y = value;
						break;
					case 2:
						this.z = value;
						break;
					case 3:
						this.w = value;
						break;
					default:
						throw new IndexOutOfRangeException ("Invalid Vector4 index!");
				}
			}
		}

		//
		// Constructors
		//
		public Vector4 (float x, float y)
		{
			this.x = x;
			this.y = y;
			this.z = 0f;
			this.w = 0f;
		}

		public Vector4 (float x, float y, float z, float w)
		{
			this.x = x;
			this.y = y;
			this.z = z;
			this.w = w;
		}

		public Vector4 (float x, float y, float z)
		{
			this.x = x;
			this.y = y;
			this.z = z;
			this.w = 0f;
		}

		//
		// Static Methods
		//
		public static float Distance (Vector4 a, Vector4 b)
		{
			return Vector4.Magnitude (a - b);
		}

		public static float Dot (Vector4 a, Vector4 b)
		{
			return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
		}

		public static Vector4 Lerp (Vector4 a, Vector4 b, float t)
		{
			t = Mathf.Clamp01 (t);
			return new Vector4 (a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
		}

		public static Vector4 LerpUnclamped (Vector4 a, Vector4 b, float t)
		{
			return new Vector4 (a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
		}

		public static float Magnitude (Vector4 a)
		{
			return Mathf.Sqrt (Vector4.Dot (a, a));
		}

		public static Vector4 Max (Vector4 lhs, Vector4 rhs)
		{
			return new Vector4 (Mathf.Max (lhs.x, rhs.x), Mathf.Max (lhs.y, rhs.y), Mathf.Max (lhs.z, rhs.z), Mathf.Max (lhs.w, rhs.w));
		}

		public static Vector4 Min (Vector4 lhs, Vector4 rhs)
		{
			return new Vector4 (Mathf.Min (lhs.x, rhs.x), Mathf.Min (lhs.y, rhs.y), Mathf.Min (lhs.z, rhs.z), Mathf.Min (lhs.w, rhs.w));
		}

		public static Vector4 MoveTowards (Vector4 current, Vector4 target, float maxDistanceDelta)
		{
			Vector4 a = target - current;
			float magnitude = a.magnitude;
			Vector4 result;
			if (magnitude <= maxDistanceDelta || magnitude == 0f) {
				result = target;
			} else {
				result = current + a / magnitude * maxDistanceDelta;
			}
			return result;
		}

		public static Vector4 Normalize (Vector4 a)
		{
			float num = Vector4.Magnitude (a);
			Vector4 result;
			if (num > 1E-05f) {
				result = a / num;
			} else {
				result = Vector4.zero;
			}
			return result;
		}

		public static Vector4 Project (Vector4 a, Vector4 b)
		{
			return b * Vector4.Dot (a, b) / Vector4.Dot (b, b);
		}

		public static Vector4 Scale (Vector4 a, Vector4 b)
		{
			return new Vector4 (a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w);
		}

		public static float SqrMagnitude (Vector4 a)
		{
			return Vector4.Dot (a, a);
		}

		//
		// Methods
		//
		public override bool Equals (object other)
		{
			bool result;
			if (!(other is Vector4)) {
				result = false;
			} else {
				Vector4 vector = (Vector4)other;
				result = (this.x.Equals (vector.x) && this.y.Equals (vector.y) && this.z.Equals (vector.z) && this.w.Equals (vector.w));
			}
			return result;
		}

		public override int GetHashCode ()
		{
			return this.x.GetHashCode () ^ this.y.GetHashCode () << 2 ^ this.z.GetHashCode () >> 2 ^ this.w.GetHashCode () >> 1;
		}

		public void Normalize ()
		{
			float num = Vector4.Magnitude (this);
			if (num > 1E-05f) {
				this /= num;
			} else {
				this = Vector4.zero;
			}
		}

		public void Scale (Vector4 scale)
		{
			this.x *= scale.x;
			this.y *= scale.y;
			this.z *= scale.z;
			this.w *= scale.w;
		}

		public void Set (float newX, float newY, float newZ, float newW)
		{
			this.x = newX;
			this.y = newY;
			this.z = newZ;
			this.w = newW;
		}

		public float SqrMagnitude ()
		{
			return Vector4.Dot (this, this);
		}

		public override string ToString ()
		{
			return UnityString.Format ("({0:F1}, {1:F1}, {2:F1}, {3:F1})", new object[] {
				this.x,
				this.y,
				this.z,
				this.w
			});
		}

		public string ToString (string format)
		{
			return UnityString.Format ("({0}, {1}, {2}, {3})", new object[] {
				this.x.ToString (format),
				this.y.ToString (format),
				this.z.ToString (format),
				this.w.ToString (format)
			});
		}

		//
		// Operators
		//
		public static Vector4 operator + (Vector4 a, Vector4 b)
		{
			return new Vector4 (a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
		}

		public static Vector4 operator / (Vector4 a, float d)
		{
			return new Vector4 (a.x / d, a.y / d, a.z / d, a.w / d);
		}

		public static bool operator == (Vector4 lhs, Vector4 rhs)
		{
			return Vector4.SqrMagnitude (lhs - rhs) < 9.99999944E-11f;
		}

		public static implicit operator Vector4 (Vector3 v)
		{
			return new Vector4 (v.x, v.y, v.z, 0f);
		}

		public static implicit operator Vector3 (Vector4 v)
		{
			return new Vector3 (v.x, v.y, v.z);
		}

		public static implicit operator Vector4 (Vector2 v)
		{
			return new Vector4 (v.x, v.y, 0f, 0f);
		}

		public static implicit operator Vector2 (Vector4 v)
		{
			return new Vector2 (v.x, v.y);
		}

		public static bool operator != (Vector4 lhs, Vector4 rhs)
		{
			return !(lhs == rhs);
		}

		public static Vector4 operator * (Vector4 a, float d)
		{
			return new Vector4 (a.x * d, a.y * d, a.z * d, a.w * d);
		}

		public static Vector4 operator * (float d, Vector4 a)
		{
			return new Vector4 (a.x * d, a.y * d, a.z * d, a.w * d);
		}

		public static Vector4 operator - (Vector4 a, Vector4 b)
		{
			return new Vector4 (a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
		}

		public static Vector4 operator - (Vector4 a)
		{
			return new Vector4 (-a.x, -a.y, -a.z, -a.w);
		}

		public static implicit operator Godot.Vector4 (Vector4 v)
		{
			return new Godot.Vector4(v.x, v.y, v.z, v.w);
		}

		public static implicit operator Vector4 (Godot.Vector4 v)
		{
			return new Vector4(v.X, v.Y, v.Z, v.W);
		}

		public Godot.Vector4 toGodot() => new Godot.Vector4(x, y, z, w);
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Enumerations/AnisotropicFiltering.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	public enum AnisotropicFiltering
	{
		Disable,
		Enable,
		ForceEnable
	}
})UNITYSRC" },
	{ R"UNITYPATH(Enumerations/AudioClipLoadType.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public enum AudioClipLoadType
	{
		DecompressOnLoad,
		CompressedInMemory,
		Streaming
	}
})UNITYSRC" },
	{ R"UNITYPATH(Enumerations/AudioDataLoadState.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public enum AudioDataLoadState
	{
		Unloaded,
		Loading,
		Loaded,
		Failed
	}
})UNITYSRC" },
	{ R"UNITYPATH(Enumerations/AudioType.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public enum AudioType
	{
		UNKNOWN,
		ACC,
		AIFF,
		IT = 10,
		MOD = 12,
		MPEG,
		OGGVORBIS,
		S3M = 17,
		WAV = 20,
		XM,
		XMA,
		VAG,
		AUDIOQUEUE
	}
})UNITYSRC" },
	{ R"UNITYPATH(Enumerations/CommonEnums.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	/// <summary>
	/// Enumeration of common event types for use with Event.
	/// </summary>
	public enum EventType
	{
		MouseDown = 0,
		MouseUp = 1,
		MouseMove = 2,
		MouseDrag = 3,
		KeyDown = 4,
		KeyUp = 5,
		ScrollWheel = 6,
		Repaint = 7,
		Layout = 8,
		DragUpdated = 9,
		DragPerform = 10,
		DragExited = 15,
		Ignore = 11,
		Used = 12,
		ValidateCommand = 13,
		ExecuteCommand = 14,
		ContextClick = 16,
		MouseEnterWindow = 20,
		MouseLeaveWindow = 21,
		TouchDown = 30,
		TouchUp = 31,
		TouchMove = 32,
		TouchEnter = 33,
		TouchLeave = 34,
		TouchStationary = 35
	}

	/// <summary>
	/// Enumeration for the cursor lock state.
	/// </summary>
	public enum CursorLockMode
	{
		None = 0,
		Locked = 1,
		Confined = 2
	}

	/// <summary>
	/// Describes whether a touch is a direct, indirect, or stylus.
	/// </summary>
	public enum TouchType
	{
		Direct = 0,
		Indirect = 1,
		Stylus = 2
	}

	/// <summary>
	/// Describes the phase of a touch event.
	/// </summary>
	public enum TouchPhase
	{
		Began = 0,
		Moved = 1,
		Stationary = 2,
		Ended = 3,
		Canceled = 4
	}

	/// <summary>
	/// Structure describing the status of a finger touching the screen.
	/// </summary>
	public struct Touch
	{
		public int fingerId;
		public Vector2 position;
		public Vector2 rawPosition;
		public Vector2 deltaPosition;
		public float deltaTime;
		public int tapCount;
		public TouchPhase phase;
		public TouchType type;
	}

	/// <summary>
	/// Render mode for a camera.
	/// </summary>
	public enum RenderMode
	{
		ScreenSpaceOverlay = 0,
		ScreenSpaceCamera = 1,
		WorldSpace = 2
	}

	/// <summary>
	/// Describes the hiding state of a renderer.
	/// </summary>
	public enum HideFlags
	{
		None = 0,
		HideInHierarchy = 1,
		HideInInspector = 2,
		DontSaveInEditor = 4,
		NotEditable = 8,
		DontSaveInBuild = 16,
		DontUnloadUnusedAsset = 32,
		DontSave = 52,
		HideAndDontSave = 61
	}

	/// <summary>
	/// How the material interacts with lightmaps.
	/// </summary>
	public enum LightmapBakeType
	{
		Realtime = 4,
		Baked = 2,
		Mixed = 1
	}

	/// <summary>
	/// A selection of force modes for ForceMode on Rigidbody.
	/// </summary>
	public enum ForceMode
	{
		Force = 0,
		Acceleration = 5,
		Impulse = 1,
		VelocityChange = 2
	}

	/// <summary>
	/// 2D force mode for Rigidbody2D.
	/// </summary>
	public enum ForceMode2D
	{
		Force = 0,
		Impulse = 1
	}

	/// <summary>
	/// Determines how collisions are detected.
	/// </summary>
	public enum CollisionDetectionMode
	{
		Discrete = 0,
		Continuous = 1,
		ContinuousDynamic = 2,
		ContinuousSpeculative = 3
	}

	/// <summary>
	/// Send message options for SendMessage.
	/// </summary>
	public enum SendMessageOptions
	{
		RequireReceiver = 0,
		DontRequireReceiver = 1
	}

	public enum WrapMode
	{
		Default = 0,
		Once = 1,
		Loop = 2,
		PingPong = 4,
		ClampForever = 8,
		Clamp = 1
	}

	public enum HorizontalWrapMode
	{
		Wrap = 0,
		Overflow = 1
	}

	public enum VerticalWrapMode
	{
		Truncate = 0,
		Overflow = 1
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Enumerations/FilterMode.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	public enum FilterMode
	{
		Point,
		Bilinear,
		Trilinear
	}
})UNITYSRC" },
	{ R"UNITYPATH(Enumerations/FontStyle.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public enum FontStyle
	{
		Normal,
		Bold,
		Italic,
		BoldAndItalic
	}
})UNITYSRC" },
	{ R"UNITYPATH(Enumerations/GraphicsFormat.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public enum GraphicsFormat
	{
		None = 0,
		R8_UNorm = 1,
		R8_SNorm = 2,
		R8_UInt = 3,
		R8_SInt = 4,
		R8_SRGB = 5,
		R8G8_UNorm = 6,
		R8G8_SNorm = 7,
		R8G8_UInt = 8,
		R8G8_SInt = 9,
		R8G8_SRGB = 10,
		R8G8B8_UNorm = 11,
		R8G8B8_SRGB = 12,
		R8G8B8A8_UNorm = 13,
		R8G8B8A8_SNorm = 14,
		R8G8B8A8_UInt = 15,
		R8G8B8A8_SInt = 16,
		R8G8B8A8_SRGB = 17,
		R16_UNorm = 18,
		R16_SNorm = 19,
		R16_UInt = 20,
		R16_SInt = 21,
		R16_SFloat = 22,
		R16G16_UNorm = 23,
		R16G16_SNorm = 24,
		R16G16_UInt = 25,
		R16G16_SInt = 26,
		R16G16_SFloat = 27,
		R16G16B16_UNorm = 28,
		R16G16B16_SNorm = 29,
		R16G16B16_UInt = 30,
		R16G16B16_SInt = 31,
		R16G16B16_SFloat = 32,
		R16G16B16A16_UNorm = 33,
		R16G16B16A16_SNorm = 34,
		R16G16B16A16_UInt = 35,
		R16G16B16A16_SInt = 36,
		R16G16B16A16_SFloat = 37,
		R32_UInt = 38,
		R32_SInt = 39,
		R32_SFloat = 40,
		R32G32_UInt = 41,
		R32G32_SInt = 42,
		R32G32_SFloat = 43,
		R32G32B32_UInt = 44,
		R32G32B32_SInt = 45,
		R32G32B32_SFloat = 46,
		R32G32B32A32_UInt = 47,
		R32G32B32A32_SInt = 48,
		R32G32B32A32_SFloat = 49,
		RGBA32_SRGB = R8G8B8A8_SRGB,
		RGBA32_UNorm = R8G8B8A8_UNorm,
		RGB24_SRGB = R8G8B8_SRGB,
		RGB24_UNorm = R8G8B8_UNorm,
		Default = 0,
		D16_UNorm = 50,
		D24_UNorm_S8_UInt = 51,
		D32_SFloat = 52,
		D32_SFloat_S8_UInt = 53,
		B8G8R8A8_UNorm = 54,
		B8G8R8A8_SRGB = 55
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Enumerations/KeyCode.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public enum KeyCode
	{
		None,
		Backspace = 8,
		Delete = 127,
		Tab = 9,
		Clear = 12,
		Return,
		Pause = 19,
		Escape = 27,
		Space = 32,
		Keypad0 = 256,
		Keypad1,
		Keypad2,
		Keypad3,
		Keypad4,
		Keypad5,
		Keypad6,
		Keypad7,
		Keypad8,
		Keypad9,
		KeypadPeriod,
		KeypadDivide,
		KeypadMultiply,
		KeypadMinus,
		KeypadPlus,
		KeypadEnter,
		KeypadEquals,
		UpArrow,
		DownArrow,
		RightArrow,
		LeftArrow,
		Insert,
		Home,
		End,
		PageUp,
		PageDown,
		F1,
		F2,
		F3,
		F4,
		F5,
		F6,
		F7,
		F8,
		F9,
		F10,
		F11,
		F12,
		F13,
		F14,
		F15,
		Alpha0 = 48,
		Alpha1,
		Alpha2,
		Alpha3,
		Alpha4,
		Alpha5,
		Alpha6,
		Alpha7,
		Alpha8,
		Alpha9,
		Exclaim = 33,
		DoubleQuote,
		Hash,
		Dollar,
		Ampersand = 38,
		Quote,
		LeftParen,
		RightParen,
		Asterisk,
		Plus,
		Comma,
		Minus,
		Period,
		Slash,
		Colon = 58,
		Semicolon,
		Less,
		Equals,
		Greater,
		Question,
		At,
		LeftBracket = 91,
		Backslash,
		RightBracket,
		Caret,
		Underscore,
		BackQuote,
		A,
		B,
		C,
		D,
		E,
		F,
		G,
		H,
		I,
		J,
		K,
		L,
		M,
		N,
		O,
		P,
		Q,
		R,
		S,
		T,
		U,
		V,
		W,
		X,
		Y,
		Z,
		Numlock = 300,
		CapsLock,
		ScrollLock,
		RightShift,
		LeftShift,
		RightControl,
		LeftControl,
		RightAlt,
		LeftAlt,
		LeftCommand = 310,
		LeftApple = 310,
		LeftWindows,
		RightCommand = 309,
		RightApple = 309,
		RightWindows = 312,
		AltGr,
		Help = 315,
		Print,
		SysReq,
		Break,
		Menu,
		Mouse0 = 323,
		Mouse1,
		Mouse2,
		Mouse3,
		Mouse4,
		Mouse5,
		Mouse6,
		JoystickButton0,
		JoystickButton1,
		JoystickButton2,
		JoystickButton3,
		JoystickButton4,
		JoystickButton5,
		JoystickButton6,
		JoystickButton7,
		JoystickButton8,
		JoystickButton9,
		JoystickButton10,
		JoystickButton11,
		JoystickButton12,
		JoystickButton13,
		JoystickButton14,
		JoystickButton15,
		JoystickButton16,
		JoystickButton17,
		JoystickButton18,
		JoystickButton19,
		Joystick1Button0,
		Joystick1Button1,
		Joystick1Button2,
		Joystick1Button3,
		Joystick1Button4,
		Joystick1Button5,
		Joystick1Button6,
		Joystick1Button7,
		Joystick1Button8,
		Joystick1Button9,
		Joystick1Button10,
		Joystick1Button11,
		Joystick1Button12,
		Joystick1Button13,
		Joystick1Button14,
		Joystick1Button15,
		Joystick1Button16,
		Joystick1Button17,
		Joystick1Button18,
		Joystick1Button19,
		Joystick2Button0,
		Joystick2Button1,
		Joystick2Button2,
		Joystick2Button3,
		Joystick2Button4,
		Joystick2Button5,
		Joystick2Button6,
		Joystick2Button7,
		Joystick2Button8,
		Joystick2Button9,
		Joystick2Button10,
		Joystick2Button11,
		Joystick2Button12,
		Joystick2Button13,
		Joystick2Button14,
		Joystick2Button15,
		Joystick2Button16,
		Joystick2Button17,
		Joystick2Button18,
		Joystick2Button19,
		Joystick3Button0,
		Joystick3Button1,
		Joystick3Button2,
		Joystick3Button3,
		Joystick3Button4,
		Joystick3Button5,
		Joystick3Button6,
		Joystick3Button7,
		Joystick3Button8,
		Joystick3Button9,
		Joystick3Button10,
		Joystick3Button11,
		Joystick3Button12,
		Joystick3Button13,
		Joystick3Button14,
		Joystick3Button15,
		Joystick3Button16,
		Joystick3Button17,
		Joystick3Button18,
		Joystick3Button19,
		Joystick4Button0,
		Joystick4Button1,
		Joystick4Button2,
		Joystick4Button3,
		Joystick4Button4,
		Joystick4Button5,
		Joystick4Button6,
		Joystick4Button7,
		Joystick4Button8,
		Joystick4Button9,
		Joystick4Button10,
		Joystick4Button11,
		Joystick4Button12,
		Joystick4Button13,
		Joystick4Button14,
		Joystick4Button15,
		Joystick4Button16,
		Joystick4Button17,
		Joystick4Button18,
		Joystick4Button19,
		Joystick5Button0,
		Joystick5Button1,
		Joystick5Button2,
		Joystick5Button3,
		Joystick5Button4,
		Joystick5Button5,
		Joystick5Button6,
		Joystick5Button7,
		Joystick5Button8,
		Joystick5Button9,
		Joystick5Button10,
		Joystick5Button11,
		Joystick5Button12,
		Joystick5Button13,
		Joystick5Button14,
		Joystick5Button15,
		Joystick5Button16,
		Joystick5Button17,
		Joystick5Button18,
		Joystick5Button19,
		Joystick6Button0,
		Joystick6Button1,
		Joystick6Button2,
		Joystick6Button3,
		Joystick6Button4,
		Joystick6Button5,
		Joystick6Button6,
		Joystick6Button7,
		Joystick6Button8,
		Joystick6Button9,
		Joystick6Button10,
		Joystick6Button11,
		Joystick6Button12,
		Joystick6Button13,
		Joystick6Button14,
		Joystick6Button15,
		Joystick6Button16,
		Joystick6Button17,
		Joystick6Button18,
		Joystick6Button19,
		Joystick7Button0,
		Joystick7Button1,
		Joystick7Button2,
		Joystick7Button3,
		Joystick7Button4,
		Joystick7Button5,
		Joystick7Button6,
		Joystick7Button7,
		Joystick7Button8,
		Joystick7Button9,
		Joystick7Button10,
		Joystick7Button11,
		Joystick7Button12,
		Joystick7Button13,
		Joystick7Button14,
		Joystick7Button15,
		Joystick7Button16,
		Joystick7Button17,
		Joystick7Button18,
		Joystick7Button19,
		Joystick8Button0,
		Joystick8Button1,
		Joystick8Button2,
		Joystick8Button3,
		Joystick8Button4,
		Joystick8Button5,
		Joystick8Button6,
		Joystick8Button7,
		Joystick8Button8,
		Joystick8Button9,
		Joystick8Button10,
		Joystick8Button11,
		Joystick8Button12,
		Joystick8Button13,
		Joystick8Button14,
		Joystick8Button15,
		Joystick8Button16,
		Joystick8Button17,
		Joystick8Button18,
		Joystick8Button19
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Enumerations/LogType.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public enum LogType
	{
		Error,
		Assert,
		Warning,
		Log,
		Exception
	}
})UNITYSRC" },
	{ R"UNITYPATH(Enumerations/Physics2DEnums.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	public enum RigidbodyType2D
	{
		Dynamic = 0,
		Kinematic = 1,
		Static = 2
	}

	public enum RigidbodyInterpolation2D
	{
		None = 0,
		Interpolate = 1,
		Extrapolate = 2
	}

	public enum RigidbodySleepMode2D
	{
		NeverSleep = 0,
		StartAwake = 1,
		StartAsleep = 2
	}

	public enum CapsuleDirection2D
	{
		Vertical = 0,
		Horizontal = 1
	}

	public enum CollisionDetectionMode2D
	{
		Discrete = 0,
		Continuous = 1
	}

	[Flags]
	public enum RigidbodyConstraints2D
	{
		None = 0,
		FreezePositionX = 1,
		FreezePositionY = 2,
		FreezeRotation = 4,
		FreezePosition = FreezePositionX | FreezePositionY,
		FreezeAll = FreezePosition | FreezeRotation
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Enumerations/PhysicsEnums.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	public enum CollisionFlags
	{
		None = 0,
		Sides = 1,
		Above = 2,
		Below = 4
	}

	[Flags]
	public enum RigidbodyConstraints
	{
		None = 0,
		FreezePositionX = 2,
		FreezePositionY = 4,
		FreezePositionZ = 8,
		FreezeRotationX = 16,
		FreezeRotationY = 32,
		FreezeRotationZ = 64,
		FreezePosition = FreezePositionX | FreezePositionY | FreezePositionZ,
		FreezeRotation = FreezeRotationX | FreezeRotationY | FreezeRotationZ,
		FreezeAll = FreezePosition | FreezeRotation
	}

	public enum RigidbodyInterpolation
	{
		None = 0,
		Interpolate = 1,
		Extrapolate = 2
	}

	public enum CameraClearFlags
	{
		Skybox = 1,
		Color = 2,
		SolidColor = 2,
		Depth = 3,
		Nothing = 4
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Enumerations/RectOffset.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	[Serializable]
	public class RectOffset
	{
		public int left;
		public int right;
		public int top;
		public int bottom;

		public RectOffset() { }

		public RectOffset(int left, int right, int top, int bottom)
		{
			this.left = left;
			this.right = right;
			this.top = top;
			this.bottom = bottom;
		}

		public int horizontal => left + right;
		public int vertical => top + bottom;
		public RectOffset Add(RectOffset rhs) => new RectOffset(left + rhs.left, right + rhs.right, top + rhs.top, bottom + rhs.bottom);
		public RectOffset Remove(RectOffset rhs) => new RectOffset(left - rhs.left, right - rhs.right, top - rhs.top, bottom - rhs.bottom);
		public override string ToString() => $"RectOffset(left={left}, right={right}, top={top}, bottom={bottom})";
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Enumerations/RenderingEnums.cs)UNITYPATH", R"UNITYSRC(using System;
using UnityEngine;
using UnityEngine.Rendering;
using System.Collections.Generic;
namespace UnityEngine.Rendering
{
	public enum ShadowCastingMode
	{
		Off = 0,
		On = 1,
		TwoSided = 2,
		ShadowsOnly = 3
	}

	public enum AmbientMode
	{
		Skybox = 0,
		Trilight = 1,
		Flat = 3,
		Custom = 4
	}

	public enum BlendMode
	{
		Zero = 0,
		One = 1,
		DstColor = 2,
		SrcColor = 3,
		OneMinusDstColor = 4,
		SrcAlpha = 5,
		OneMinusSrcColor = 6,
		DstAlpha = 7,
		OneMinusDstAlpha = 8,
		SrcAlphaSaturate = 9,
		OneMinusSrcAlpha = 10
	}

	public enum RenderQueue
	{
		Background = 1000,
		Geometry = 2000,
		AlphaTest = 2450,
		GeometryLast = 2500,
		Transparent = 3000,
		Overlay = 4000
	}

	public enum CompareFunction
	{
		Disabled = 0,
		Never = 1,
		Less = 2,
		Equal = 3,
		LessEqual = 4,
		Greater = 5,
		NotEqual = 6,
		GreaterEqual = 7,
		Always = 8
	}

	public enum CullMode
	{
		Off = 0,
		Front = 1,
		Back = 2
	}

	public enum LightProbeUsage
	{
		Off = 0,
		BlendProbes = 1,
		UseProxyVolume = 2,
		CustomProvided = 4
	}

	public enum ReflectionProbeUsage
	{
		Off = 0,
		BlendProbes = 1,
		BlendProbesAndSkybox = 2,
		Simple = 3
	}

	public enum IndexFormat
	{
		UInt16 = 0,
		UInt32 = 1
	}

	public enum DefaultReflectionMode
	{
		Skybox = 0,
		Custom = 1
	}

	public enum ReflectionMode
	{
		Baked = 0,
		Realtime = 1
	}
}

namespace UnityEngine.Rendering
{
	public enum GraphicsDeviceType
	{
		OpenGL2 = 0,
		Direct3D9 = 1,
		Direct3D11 = 2,
		PlayStation3 = 3,
		Null = 4,
		Xbox360 = 6,
		OpenGLES2 = 8,
		OpenGLES3 = 11,
		PlayStationVita = 12,
		PlayStation4 = 13,
		XboxOne = 14,
		Metal = 16,
		OpenGLCore = 17,
		Direct3D12 = 18,
		PlayStation5 = 22,
		Vulkan = 21,
		WebGL2 = 24
	}

	public partial class RenderPipelineAsset : ScriptableObject
	{
	}

	public static class GraphicsSettings
	{
		public static RenderPipelineAsset? currentRenderPipeline { get; set; }
		public static RenderPipelineAsset? renderPipelineAsset { get; set; }
		public static RenderPipelineAsset? defaultRenderPipeline { get; set; }
		public static bool lightsUseLinearIntensity { get; set; } = false;
		public static bool useScriptableRenderPipelineBatching { get; set; } = false;
		public static bool TryGetCurrentRenderPipeline(out RenderPipelineAsset pipelineAsset)
		{
			pipelineAsset = currentRenderPipeline ?? renderPipelineAsset ?? defaultRenderPipeline!;
			return pipelineAsset != null;
		}
	}

	public static class RenderPipelineManager
	{
		public static event Action<ScriptableRenderContext, Camera>? beginCameraRendering;
		public static event Action<ScriptableRenderContext, Camera>? endCameraRendering;
		public static event Action<ScriptableRenderContext, Camera[]>? beginFrameRendering;
		public static event Action<ScriptableRenderContext, Camera[]>? endFrameRendering;

		internal static void InvokeBeginCameraRendering(ScriptableRenderContext context, Camera camera) => beginCameraRendering?.Invoke(context, camera);
		internal static void InvokeEndCameraRendering(ScriptableRenderContext context, Camera camera) => endCameraRendering?.Invoke(context, camera);
		internal static void InvokeBeginFrameRendering(ScriptableRenderContext context, Camera[] cameras) => beginFrameRendering?.Invoke(context, cameras);
		internal static void InvokeEndFrameRendering(ScriptableRenderContext context, Camera[] cameras) => endFrameRendering?.Invoke(context, cameras);
	}

	/// <summary>
	/// Minimal scriptable render context stub so scripts that declare URP/SRP
	/// callbacks compile. Redot drives rendering through its own renderer.
	/// </summary>
	public struct ScriptableRenderContext
	{
		public void Submit() { }
		public void BeginSample(string name) { }
		public void EndSample(string name) { }
		public void DrawGizmos() { }
	}
}

namespace UnityEngine.Rendering.HighDefinition
{
	public enum SkyType
	{
		Gradient = 0,
		HDRI = 1,
		PhysicallyBased = 2,
		Skybox = 3
	}

	public enum SkyAmbientMode
	{
		Static = 0,
		Dynamic = 1
	}

	public enum SkyIntensityMode
	{
		Exposure = 0,
		Multiplier = 1
	}

	public enum ExposureMode
	{
		Automatic = 0,
		Fixed = 1,
		Curve = 2,
		UsePhysicalCamera = 3
	}

	public enum FilmGrainLookup
	{
		Thin1 = 0,
		Thin2 = 1,
		Medium1 = 2,
		Medium2 = 3,
		Medium3 = 4,
		Medium4 = 5,
		Medium5 = 6,
		Medium6 = 7,
		Large01 = 8,
		Large02 = 9,
		Custom = 10
	}

	public enum FogColorMode
	{
		SkyColor = 0,
		ConstantColor = 1
	}

	public enum FogControlMode
	{
		Manual = 0,
		Automatic = 1
	}

	public partial class VisualEnvironment : VolumeComponent
	{
		public VolumeParameter<int> skyType = new VolumeParameter<int>();
		public VolumeParameter<int> skyAmbientMode = new VolumeParameter<int>();
		public VolumeParameter<float> windOrientation = new VolumeParameter<float>();
		public VolumeParameter<float> windSpeed = new VolumeParameter<float>();
	}

	public partial class GradientSky : VolumeComponent
	{
		public VolumeParameter<Color> top = new VolumeParameter<Color>(Color.gray);
		public VolumeParameter<Color> middle = new VolumeParameter<Color>(Color.gray);
		public VolumeParameter<Color> bottom = new VolumeParameter<Color>(Color.gray);
		public VolumeParameter<float> gradientDiffusion = new VolumeParameter<float>(1f);
		public VolumeParameter<SkyIntensityMode> skyIntensityMode = new VolumeParameter<SkyIntensityMode>(SkyIntensityMode.Exposure);
		public VolumeParameter<float> exposure = new VolumeParameter<float>(0f);
		public VolumeParameter<float> multiplier = new VolumeParameter<float>(1f);
		public VolumeParameter<float> rotation = new VolumeParameter<float>(0f);
		public VolumeParameter<bool> updateMode = new VolumeParameter<bool>(true);
	}

	public partial class Exposure : VolumeComponent
	{
		public VolumeParameter<ExposureMode> mode = new VolumeParameter<ExposureMode>(ExposureMode.Automatic);
		public VolumeParameter<float> fixedExposure = new VolumeParameter<float>(0f);
		public VolumeParameter<float> compensation = new VolumeParameter<float>(0f);
		public VolumeParameter<float> limitMin = new VolumeParameter<float>(-10f);
		public VolumeParameter<float> limitMax = new VolumeParameter<float>(20f);
		public VolumeParameter<float> adaptationSpeedDarkToLight = new VolumeParameter<float>(3f);
		public VolumeParameter<float> adaptationSpeedLightToDark = new VolumeParameter<float>(1f);
		public VolumeParameter<float> curveRemap = new VolumeParameter<float>(0f);
	}

	public partial class ColorAdjustments : VolumeComponent
	{
		public VolumeParameter<float> postExposure = new VolumeParameter<float>(0f);
		public VolumeParameter<float> contrast = new VolumeParameter<float>(0f);
		public VolumeParameter<Color> colorFilter = new VolumeParameter<Color>(Color.white);
		public VolumeParameter<float> hueShift = new VolumeParameter<float>(0f);
		public VolumeParameter<float> saturation = new VolumeParameter<float>(0f);
	}

	public partial class LensDistortion : VolumeComponent
	{
		public VolumeParameter<float> intensity = new VolumeParameter<float>(0f);
		public VolumeParameter<float> xMultiplier = new VolumeParameter<float>(1f);
		public VolumeParameter<float> yMultiplier = new VolumeParameter<float>(1f);
		public VolumeParameter<Vector2> center = new VolumeParameter<Vector2>(new Vector2(0.5f, 0.5f));
		public VolumeParameter<float> scale = new VolumeParameter<float>(1f);
	}

	public partial class FilmGrain : VolumeComponent
	{
		public VolumeParameter<FilmGrainLookup> type = new VolumeParameter<FilmGrainLookup>(FilmGrainLookup.Thin1);
		public VolumeParameter<float> intensity = new VolumeParameter<float>(0f);
		public VolumeParameter<float> response = new VolumeParameter<float>(0.8f);
		public VolumeParameter<Texture?> texture = new VolumeParameter<Texture?>(null);
	}

	public partial class ChromaticAberration : VolumeComponent
	{
		public VolumeParameter<float> intensity = new VolumeParameter<float>(0f);
		public VolumeParameter<int> quality = new VolumeParameter<int>(1);
	}

	public partial class Vignette : VolumeComponent
	{
)UNITYSRC"
R"UNITYSRC(		public VolumeParameter<Color> color = new VolumeParameter<Color>(Color.black);
		public VolumeParameter<Vector2> center = new VolumeParameter<Vector2>(new Vector2(0.5f, 0.5f));
		public VolumeParameter<float> intensity = new VolumeParameter<float>(0f);
		public VolumeParameter<float> smoothness = new VolumeParameter<float>(0.2f);
		public VolumeParameter<bool> rounded = new VolumeParameter<bool>(false);
	}

	public partial class Fog : VolumeComponent
	{
		public VolumeParameter<bool> enabled = new VolumeParameter<bool>(true);
		public VolumeParameter<FogColorMode> colorMode = new VolumeParameter<FogColorMode>(FogColorMode.SkyColor);
		public VolumeParameter<Color> color = new VolumeParameter<Color>(Color.gray);
		public VolumeParameter<Color> tint = new VolumeParameter<Color>(Color.white);
		public VolumeParameter<float> density = new VolumeParameter<float>(0.02f);
		public VolumeParameter<float> meanFreePath = new VolumeParameter<float>(400f);
		public VolumeParameter<float> baseHeight = new VolumeParameter<float>(0f);
		public VolumeParameter<float> maximumHeight = new VolumeParameter<float>(0f);
		public VolumeParameter<float> maxFogDistance = new VolumeParameter<float>(5000f);
		public VolumeParameter<bool> enableVolumetricFog = new VolumeParameter<bool>(false);
		public VolumeParameter<int> quality = new VolumeParameter<int>(1);
		public VolumeParameter<Color> albedo = new VolumeParameter<Color>(Color.white);
		public VolumeParameter<float> anisotropy = new VolumeParameter<float>(0f);
		public VolumeParameter<float> depthExtent = new VolumeParameter<float>(64f);
		public VolumeParameter<float> globalLightProbeDimmer = new VolumeParameter<float>(1f);
	}

	public partial class Bloom : VolumeComponent
	{
		public VolumeParameter<float> intensity = new VolumeParameter<float>(0f);
		public VolumeParameter<float> threshold = new VolumeParameter<float>(0f);
		public VolumeParameter<float> scatter = new VolumeParameter<float>(0.7f);
		public VolumeParameter<Color> tint = new VolumeParameter<Color>(Color.white);
		public VolumeParameter<Texture?> dirtTexture = new VolumeParameter<Texture?>(null);
		public VolumeParameter<float> dirtIntensity = new VolumeParameter<float>(0f);
		public VolumeParameter<int> quality = new VolumeParameter<int>(1);
		public VolumeParameter<bool> anamorphic = new VolumeParameter<bool>(false);
	}

	public partial class HDAdditionalCameraData : MonoBehaviour
	{
		public Color backgroundColorHDR { get; set; } = Color.black;
		public LayerMask volumeLayerMask { get; set; } = ~0;
		public bool allowDynamicResolution { get; set; }
		public bool dithering { get; set; } = true;
		public bool stopNaNs { get; set; }
		public bool allowDeepLearningSuperSampling { get; set; }
		public bool allowTemporalAntialiasing { get; set; }
		public bool volumetricFrameSettings { get; set; } = true;
		public int antialiasing { get; set; }
		public int clearColorMode { get; set; }
		public int volumeAnchorOverride { get; set; }
		public int probeLayerMask { get; set; }
	}

	public partial class HDAdditionalLightData : MonoBehaviour
	{
		public float lightDimmer { get; set; } = 1f;
		public float volumetricDimmer { get; set; } = 1f;
		public float shadowDimmer { get; set; } = 1f;
		public bool affectsVolumetric { get; set; } = true;
		public bool useContactShadow { get; set; }
		public float fadeDistance { get; set; }
		public float range { get; set; }
		public float shapeRadius { get; set; }
	}

	public partial class LocalVolumetricFog : MonoBehaviour
	{
		public struct Parameters
		{
			public Color albedo;
			public Color tint;
			public Vector3 size;
			public float meanFreePath;
			public Texture? volumeMask;
			public float positiveFade;
			public float negativeFade;
			public float textureScrollingSpeed;
			public Vector3 textureTiling;
			public int seed;
			public float anisotropy;

			public static Parameters @default => new Parameters
			{
				albedo = Color.white,
				tint = Color.white,
				size = Vector3.one,
				meanFreePath = 100f,
				volumeMask = null,
				positiveFade = 0.5f,
				negativeFade = 0.5f,
				textureScrollingSpeed = 0f,
				textureTiling = Vector3.one,
				seed = 0,
				anisotropy = 0f
			};
		}

		public Parameters parameters = Parameters.@default;
		public Color albedo { get; set; } = Color.white;
		public Color tint { get; set; } = Color.white;
		public float density { get; set; } = 1f;
		public float maxFogDistance { get; set; } = 5000f;
		public float distanceFadeStart { get; set; }
		public float distanceFadeEnd { get; set; } = 5000f;
		public LayerMask volumeLayerMask { get; set; } = ~0;
	}
}

namespace UnityEngine.Rendering
{
	public enum DynamicResScalePolicyType
	{
		ReturnsPercentage = 0,
		ReturnsMinMaxScalar = 1
	}

	public enum LightUnit
	{
		Lumen = 0,
		Lux = 1,
		Candela = 2,
		Nits = 3,
		Ev100 = 4
	}

	public static class DynamicResolutionHandler
	{
		private static Func<float>? _scaler;
		private static DynamicResScalePolicyType _policy = DynamicResScalePolicyType.ReturnsPercentage;
		public static float currentScale { get; set; } = 1f;

		public static void SetDynamicResScaler(Func<float>? scaler, DynamicResScalePolicyType policy = DynamicResScalePolicyType.ReturnsPercentage)
		{
			_scaler = scaler;
			_policy = policy;
		}

		public static void SetDynamicResScaler(Func<float>? scaler)
		{
			SetDynamicResScaler(scaler, DynamicResScalePolicyType.ReturnsPercentage);
		}

		public static float GetDynamicResScaler()
		{
			if (_scaler == null)
			{
				return 1f;
			}
			float value = _scaler();
			return _policy == DynamicResScalePolicyType.ReturnsPercentage ? value / 100f : value;
		}

		public static void ResetDynamicResScaler()
		{
			_scaler = null;
			currentScale = 1f;
		}
	}
}

namespace UnityEngine.Rendering
{
	public class VolumeParameter<T>
	{
		private T _value;

		public virtual T value
		{
			get => _value;
			set => _value = value;
		}

		public bool overrideState { get; set; }

		public VolumeParameter()
		{
			_value = default!;
		}

		public VolumeParameter(T value, bool overrideState = false)
		{
			_value = value;
			this.overrideState = overrideState;
		}

		public virtual void Override(T x)
		{
			value = x;
			overrideState = true;
		}

		public virtual void SetValue(T x)
		{
			value = x;
		}

		public static implicit operator T(VolumeParameter<T> parameter) => parameter == null ? default! : parameter.value;
		public static implicit operator VolumeParameter<T>(T value) => new VolumeParameter<T>(value);
	}

	public class VolumeParameter
	{
		public static VolumeParameter<T> Create<T>(T value, bool overrideState = false) => new VolumeParameter<T>(value, overrideState);
	}

	public partial class VolumeComponent : ScriptableObject
	{
		public bool active { get; set; } = true;
		public int parameters { get; set; }

		public virtual void SetAllOverridesTo(bool state) { }
		public virtual bool IsActive() => active;
	}

	public partial class VolumeProfile : ScriptableObject
	{
		private readonly Dictionary<Type, VolumeComponent> _components = new Dictionary<Type, VolumeComponent>();

		public List<VolumeComponent> components => new List<VolumeComponent>(_components.Values);
		public bool isDirty { get; set; }

		public T Add<T>(bool overrides = false) where T : VolumeComponent, new()
		{
			var component = new T();
			_components[typeof(T)] = component;
			return component;
		}

		public void Add(VolumeComponent component, bool overrides = false)
		{
			if (component != null)
			{
				_components[component.GetType()] = component;
			}
		}

		public bool TryGet<T>(out T component) where T : VolumeComponent
		{
			if (_components.TryGetValue(typeof(T), out VolumeComponent? found) && found is T typed)
			{
				component = typed;
				return true;
			}
			component = null!;
			return false;
		}

		public bool Has<T>() where T : VolumeComponent
		{
			return _components.ContainsKey(typeof(T));
		}

		public bool TryGetSubclassOf<T>(Type type, out T component) where T : VolumeComponent
		{
)UNITYSRC"
R"UNITYSRC(			foreach (VolumeComponent value in _components.Values)
			{
				if (type.IsInstanceOfType(value) && value is T typed)
				{
					component = typed;
					return true;
				}
			}
			component = null!;
			return false;
		}

		public bool Remove<T>() where T : VolumeComponent
		{
			return _components.Remove(typeof(T));
		}
	}

	public partial class Volume : MonoBehaviour
	{
		public bool isGlobal { get; set; } = true;
		public float priority { get; set; } = 0f;
		public float weight { get; set; } = 1f;
		public float blendDistance { get; set; } = 0f;
		public LayerMask layerMask { get; set; } = ~0;
		public VolumeProfile? profile { get; set; }
		public VolumeProfile? sharedProfile
		{
			get => profile;
			set => profile = value;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Enumerations/SpriteEnums.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public enum SpriteDrawMode
	{
		Simple = 0,
		Sliced = 1,
		Tiled = 2
	}

	public enum SpriteTileMode
	{
		Continuous = 0,
		Adaptive = 1
	}

	public enum SpriteMaskInteraction
	{
		None = 0,
		VisibleInsideMask = 1,
		VisibleOutsideMask = 2
	}

	public enum SpriteSortPoint
	{
		Center = 0,
		Pivot = 1
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Enumerations/SystemLanguage.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	/// <summary>
	/// The language the user's operating system is running in.
	/// </summary>
	public enum SystemLanguage
	{
		Afrikaans, Arabic, Basque, Belarusian, Bulgarian, Catalan,
		Chinese, Czech, Danish, Dutch, English, Estonian, Faroese,
		Finnish, French, German, Greek, Hebrew, Hungarian, Icelandic,
		Indonesian, Italian, Japanese, Korean, Latvian, Lithuanian,
		Norwegian, Polish, Portuguese, Romanian, Russian,
		SerboCroatian, Slovak, Slovenian, Spanish, Swedish,
		Thai, Turkish, Ukrainian, Vietnamese, ChineseSimplified,
		ChineseTraditional, Unknown
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Enumerations/TextAnchor.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public enum TextAnchor
	{
		UpperLeft,
		UpperCenter,
		UpperRight,
		MiddleLeft,
		MiddleCenter,
		MiddleRight,
		LowerLeft,
		LowerCenter,
		LowerRight
	}
})UNITYSRC" },
	{ R"UNITYPATH(Enumerations/TextureDimension.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine.Rendering
{
	public enum TextureDimension
	{
		Unknown = -1,
		None,
		Any,
		Tex2D,
		Tex3D,
		Cube,
		Tex2DArray,
		CubeArray
	}
})UNITYSRC" },
	{ R"UNITYPATH(Enumerations/TextureFormat.cs)UNITYPATH", R"UNITYSRC(using System;
using System.ComponentModel;

namespace UnityEngine
{
	public enum TextureFormat
	{
		Alpha8 = 1,
		ARGB4444,
		RGB24,
		RGBA32,
		ARGB32,
		RGB565 = 7,
		R16 = 9,
		DXT1,
		DXT5 = 12,
		RGBA4444,
		BGRA32,
		RHalf,
		RGHalf,
		RGBAHalf,
		RFloat,
		RGFloat,
		RGBAFloat,
		YUY2,
		RGB9e5Float,
		BC4 = 26,
		BC5,
		BC6H = 24,
		BC7,
		DXT1Crunched = 28,
		DXT5Crunched,
		PVRTC_RGB2,
		PVRTC_RGBA2,
		PVRTC_RGB4,
		PVRTC_RGBA4,
		ETC_RGB4,
		ATC_RGB4,
		ATC_RGBA8,
		EAC_R = 41,
		EAC_R_SIGNED,
		EAC_RG,
		EAC_RG_SIGNED,
		ETC2_RGB,
		ETC2_RGBA1,
		ETC2_RGBA8,
		ASTC_RGB_4x4,
		ASTC_RGB_5x5,
		ASTC_RGB_6x6,
		ASTC_RGB_8x8,
		ASTC_RGB_10x10,
		ASTC_RGB_12x12,
		ASTC_RGBA_4x4,
		ASTC_RGBA_5x5,
		ASTC_RGBA_6x6,
		ASTC_RGBA_8x8,
		ASTC_RGBA_10x10,
		ASTC_RGBA_12x12,
		ETC_RGB4_3DS,
		ETC_RGBA8_3DS,
		RG16,
		R8,
		[EditorBrowsable (EditorBrowsableState.Never), Obsolete ("Enum member TextureFormat.PVRTC_2BPP_RGB has been deprecated. Use PVRTC_RGB2 instead (UnityUpgradable) -> PVRTC_RGB2", true)]
		PVRTC_2BPP_RGB = -127,
		[EditorBrowsable (EditorBrowsableState.Never), Obsolete ("Enum member TextureFormat.PVRTC_2BPP_RGBA has been deprecated. Use PVRTC_RGBA2 instead (UnityUpgradable) -> PVRTC_RGBA2", true)]
		PVRTC_2BPP_RGBA = -127,
		[EditorBrowsable (EditorBrowsableState.Never), Obsolete ("Enum member TextureFormat.PVRTC_4BPP_RGB has been deprecated. Use PVRTC_RGB4 instead (UnityUpgradable) -> PVRTC_RGB4", true)]
		PVRTC_4BPP_RGB = -127,
		[EditorBrowsable (EditorBrowsableState.Never), Obsolete ("Enum member TextureFormat.PVRTC_4BPP_RGBA has been deprecated. Use PVRTC_RGBA4 instead (UnityUpgradable) -> PVRTC_RGBA4", true)]
		PVRTC_4BPP_RGBA = -127
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Enumerations/TextureWrapMode.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	public enum TextureWrapMode
	{
		Repeat,
		Clamp,
		Mirror,
		MirrorOnce
	}
})UNITYSRC" },
	{ R"UNITYPATH(EventSystems/EventSystems.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections.Generic;

namespace UnityEngine.EventSystems
{
	public abstract class AbstractEventData
	{
		protected bool m_Used;
		public virtual void Reset() { m_Used = false; }
		public virtual void Use() { m_Used = true; }
		public virtual bool used => m_Used;
	}

	public class BaseEventData : AbstractEventData
	{
		public BaseEventData(EventSystem? eventSystem)
		{
			currentInputModule = null;
			selectedObject = null;
		}

		public BaseInputModule? currentInputModule { get; set; }
		public GameObject? selectedObject { get; set; }
	}

	public class PointerEventData : BaseEventData
	{
		public enum InputButton
		{
			Left = 0,
			Right = 1,
			Middle = 2
		}

		public PointerEventData(EventSystem? eventSystem) : base(eventSystem) { }

		public GameObject? pointerEnter { get; set; }
		public GameObject? lastPress { get; set; }
		public GameObject? pointerDrag { get; set; }
		public GameObject? pointerPress { get; set; }
		public GameObject? pointerClick { get; set; }
		public GameObject? rawPointerPress { get; set; }
		public GameObject? pointerCurrentRaycastObject { get; set; }
		public RaycastResult pointerCurrentRaycast { get; set; }
		public RaycastResult pointerPressRaycast { get; set; }
		public List<GameObject> hovered = new List<GameObject>();
		public int pointerId { get; set; } = -1;
		public Vector2 position { get; set; }
		public Vector2 delta { get; set; }
		public Vector2 pressPosition { get; set; }
		public Vector2 scrollDelta { get; set; }
		public float clickTime { get; set; }
		public int clickCount { get; set; }
		public bool eligibleForClick { get; set; }
		public bool dragging { get; set; }
		public bool useDragThreshold { get; set; } = true;
		public InputButton button { get; set; } = InputButton.Left;
		public Camera? enterEventCamera => null;
		public Camera? pressEventCamera => null;
		public bool IsPointerMoving() => false;
		public bool IsScrolling() => false;
	}

	public class AxisEventData : BaseEventData
	{
		public AxisEventData(EventSystem? eventSystem) : base(eventSystem) { }
		public Vector2 moveVector { get; set; }
		public MoveDirection moveDir { get; set; }
	}

	public enum MoveDirection
	{
		Left = 0,
		Up = 1,
		Right = 2,
		Down = 3,
		None = 4
	}

	public struct RaycastResult
	{
		public GameObject? gameObject;
		public BaseRaycaster? module;
		public float distance;
		public float index;
		public int depth;
		public int sortingLayer;
		public int sortingOrder;
		public Vector3 worldPosition;
		public Vector3 worldNormal;
		public Vector2 screenPosition;
		public bool isValid => gameObject != null;
		public void Clear() { gameObject = null; }
	}

	public abstract partial class UIBehaviour : ComponentBase
	{
		protected virtual void Awake() { }
		protected virtual void OnEnable() { }
		protected virtual void Start() { }
		protected virtual void OnDisable() { }
		protected virtual void OnDestroy() { }
		public virtual bool IsActive() => true;
		protected virtual void OnRectTransformDimensionsChange() { }
		protected virtual void OnBeforeTransformParentChanged() { }
		protected virtual void OnTransformParentChanged() { }
		protected virtual void OnDidApplyAnimationProperties() { }
		protected virtual void OnCanvasGroupChanged() { }
		protected virtual void OnCanvasHierarchyChanged() { }
		public bool IsDestroyed() => false;
	}

	public abstract partial class BaseRaycaster : UIBehaviour
	{
		public abstract Camera? eventCamera { get; }
		public virtual int sortOrderPriority => 0;
		public virtual int renderOrderPriority => 0;
		public abstract void Raycast(PointerEventData eventData, List<RaycastResult> resultAppendList);
	}

	public abstract partial class BaseInputModule : UIBehaviour
	{
		public EventSystem? eventSystem { get; set; }
		public abstract void Process();
		public virtual bool IsPointerOverGameObject(int pointerId) => false;
		public virtual bool ShouldActivateModule() => true;
		public virtual void ActivateModule() { }
		public virtual void DeactivateModule() { }
		public virtual void UpdateModule() { }
		public virtual bool IsModuleSupported() => true;
	}

	public partial class EventSystem : UIBehaviour
	{
		private GameObject? _currentSelected;

		public static EventSystem? current { get; set; }
		public bool sendNavigationEvents { get; set; } = true;
		public int pixelDragThreshold { get; set; } = 10;
		public BaseInputModule? currentInputModule { get; set; }
		public GameObject? firstSelectedGameObject { get; set; }
		public GameObject? currentSelectedGameObject => _currentSelected;
		public bool alreadySelecting => false;

		public void SetSelectedGameObject(GameObject? selected)
		{
			SetSelectedGameObject(selected, null);
		}

		public void SetSelectedGameObject(GameObject? selected, BaseEventData? pointer)
		{
			_currentSelected = selected;
		}

		public bool IsPointerOverGameObject() => false;
		public bool IsPointerOverGameObject(int pointerId) => false;

		public void RaycastAll(PointerEventData eventData, List<RaycastResult> raycastResults)
		{
			raycastResults.Clear();
		}

		public void UpdateModules() { }
	}

	public static class ExecuteEvents
	{
		public delegate void EventFunction<T1>(T1 handler, BaseEventData eventData);

		public static T? ValidateEventData<T>(BaseEventData data) where T : class
		{
			return data as T;
		}

		public static bool Execute<T>(GameObject target, BaseEventData eventData, EventFunction<T> functor) where T : class
		{
			return false;
		}

		public static GameObject? ExecuteHierarchy<T>(GameObject root, BaseEventData eventData, EventFunction<T> callbackFunction) where T : class
		{
			return null;
		}

		public static GameObject? GetEventHandler<T>(GameObject root)
		{
			return root;
		}

		public static bool CanHandleEvent<T>(GameObject go) => false;

		public static EventFunction<IPointerClickHandler> pointerClickHandler = (handler, data) => handler.OnPointerClick((PointerEventData)data);
		public static EventFunction<IPointerDownHandler> pointerDownHandler = (handler, data) => handler.OnPointerDown((PointerEventData)data);
		public static EventFunction<IPointerUpHandler> pointerUpHandler = (handler, data) => handler.OnPointerUp((PointerEventData)data);
		public static EventFunction<IPointerEnterHandler> pointerEnterHandler = (handler, data) => handler.OnPointerEnter((PointerEventData)data);
		public static EventFunction<IPointerExitHandler> pointerExitHandler = (handler, data) => handler.OnPointerExit((PointerEventData)data);
		public static EventFunction<IBeginDragHandler> beginDragHandler = (handler, data) => handler.OnBeginDrag((PointerEventData)data);
		public static EventFunction<IDragHandler> dragHandler = (handler, data) => handler.OnDrag((PointerEventData)data);
		public static EventFunction<IEndDragHandler> endDragHandler = (handler, data) => handler.OnEndDrag((PointerEventData)data);
		public static EventFunction<IDropHandler> dropHandler = (handler, data) => handler.OnDrop((PointerEventData)data);
		public static EventFunction<IScrollHandler> scrollHandler = (handler, data) => handler.OnScroll((PointerEventData)data);
		public static EventFunction<ISelectHandler> selectHandler = (handler, data) => handler.OnSelect((BaseEventData)data);
		public static EventFunction<IDeselectHandler> deselectHandler = (handler, data) => handler.OnDeselect((BaseEventData)data);
		public static EventFunction<ISubmitHandler> submitHandler = (handler, data) => handler.OnSubmit((BaseEventData)data);
		public static EventFunction<ICancelHandler> cancelHandler = (handler, data) => handler.OnCancel((BaseEventData)data);
		public static EventFunction<IUpdateSelectedHandler> updateSelectedHandler = (handler, data) => handler.OnUpdateSelected((BaseEventData)data);
		public static EventFunction<IInitializePotentialDragHandler> initializePotentialDrag = (handler, data) => handler.OnInitializePotentialDrag((PointerEventData)data);
)UNITYSRC"
R"UNITYSRC(		public static EventFunction<IMoveHandler> moveHandler = (handler, data) => handler.OnMove((AxisEventData)data);
	}

	public interface IEventSystemHandler { }
	public interface IPointerEnterHandler : IEventSystemHandler { void OnPointerEnter(PointerEventData eventData); }
	public interface IPointerExitHandler : IEventSystemHandler { void OnPointerExit(PointerEventData eventData); }
	public interface IPointerDownHandler : IEventSystemHandler { void OnPointerDown(PointerEventData eventData); }
	public interface IPointerUpHandler : IEventSystemHandler { void OnPointerUp(PointerEventData eventData); }
	public interface IPointerClickHandler : IEventSystemHandler { void OnPointerClick(PointerEventData eventData); }
	public interface IBeginDragHandler : IEventSystemHandler { void OnBeginDrag(PointerEventData eventData); }
	public interface IInitializePotentialDragHandler : IEventSystemHandler { void OnInitializePotentialDrag(PointerEventData eventData); }
	public interface IDragHandler : IEventSystemHandler { void OnDrag(PointerEventData eventData); }
	public interface IEndDragHandler : IEventSystemHandler { void OnEndDrag(PointerEventData eventData); }
	public interface IDropHandler : IEventSystemHandler { void OnDrop(PointerEventData eventData); }
	public interface IScrollHandler : IEventSystemHandler { void OnScroll(PointerEventData eventData); }
	public interface IUpdateSelectedHandler : IEventSystemHandler { void OnUpdateSelected(BaseEventData eventData); }
	public interface ISelectHandler : IEventSystemHandler { void OnSelect(BaseEventData eventData); }
	public interface IDeselectHandler : IEventSystemHandler { void OnDeselect(BaseEventData eventData); }
	public interface IMoveHandler : IEventSystemHandler { void OnMove(AxisEventData eventData); }
	public interface ISubmitHandler : IEventSystemHandler { void OnSubmit(BaseEventData eventData); }
	public interface ICancelHandler : IEventSystemHandler { void OnCancel(BaseEventData eventData); }

	public partial class EventTrigger : ComponentBase
	{
		[Serializable]
		public class TriggerEvent : UnityEngine.Events.UnityEvent<BaseEventData> { }

		[Serializable]
		public class Entry
		{
			public EventTriggerType eventID = EventTriggerType.PointerClick;
			public TriggerEvent callback = new TriggerEvent();
		}

		public List<Entry> triggers = new List<Entry>();

		public void OnPointerEnter(PointerEventData eventData) { }
		public void OnPointerExit(PointerEventData eventData) { }
		public void OnPointerDown(PointerEventData eventData) { }
		public void OnPointerUp(PointerEventData eventData) { }
		public void OnPointerClick(PointerEventData eventData) { }
		public void OnDrag(PointerEventData eventData) { }
		public void OnDrop(PointerEventData eventData) { }
		public void OnScroll(PointerEventData eventData) { }
		public void OnSelect(BaseEventData eventData) { }
		public void OnDeselect(BaseEventData eventData) { }
		public void OnSubmit(BaseEventData eventData) { }
	}

	public enum EventTriggerType
	{
		PointerEnter = 0,
		PointerExit = 1,
		PointerDown = 2,
		PointerUp = 3,
		PointerClick = 4,
		Drag = 5,
		Drop = 6,
		Scroll = 7,
		UpdateSelected = 8,
		Select = 9,
		Deselect = 10,
		InitializePotentialDrag = 11,
		BeginDrag = 12,
		EndDrag = 13,
		Submit = 14,
		Cancel = 15
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Events/UnityEvent.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections.Generic;

namespace UnityEngine.Events
{
	public delegate void UnityAction();
	public delegate void UnityAction<T0>(T0 arg0);
	public delegate void UnityAction<T0, T1>(T0 arg0, T1 arg1);
	public delegate void UnityAction<T0, T1, T2>(T0 arg0, T1 arg1, T2 arg2);
	public delegate void UnityAction<T0, T1, T2, T3>(T0 arg0, T1 arg1, T2 arg2, T3 arg3);

	public enum UnityEventCallState
	{
		Off = 0,
		EditorAndRuntime = 1,
		RuntimeOnly = 2
	}

	[Serializable]
	public abstract class UnityEventBase
	{
		public virtual int GetPersistentEventCount() => 0;
		public virtual string GetPersistentTarget(int index) => "";
		public virtual string GetPersistentMethodName(int index) => "";
		public virtual void SetPersistentListenerState(int index, UnityEventCallState state) { }
		public virtual void RemoveAllListeners() { }
		public virtual void SetPersistentListenerState(int index, bool state) { }
		public virtual int GetPersistentEventCount(bool dummy = false) => 0;
	}

	[Serializable]
	public class UnityEvent : UnityEventBase
	{
		private readonly List<UnityAction> _listeners = new List<UnityAction>();

		public void AddListener(UnityAction call)
		{
			if (call != null)
			{
				_listeners.Add(call);
			}
		}

		public void RemoveListener(UnityAction call)
		{
			if (call != null)
			{
				_listeners.Remove(call);
			}
		}

		public override void RemoveAllListeners()
		{
			_listeners.Clear();
		}

		public void Invoke()
		{
			foreach (UnityAction listener in _listeners.ToArray())
			{
				listener?.Invoke();
			}
		}

		public int GetPersistentEventCountInternal() => _listeners.Count;
	}

	[Serializable]
	public class UnityEvent<T0> : UnityEventBase
	{
		private readonly List<UnityAction<T0>> _listeners = new List<UnityAction<T0>>();

		public void AddListener(UnityAction<T0> call)
		{
			if (call != null)
			{
				_listeners.Add(call);
			}
		}

		public void RemoveListener(UnityAction<T0> call)
		{
			if (call != null)
			{
				_listeners.Remove(call);
			}
		}

		public override void RemoveAllListeners()
		{
			_listeners.Clear();
		}

		public void Invoke(T0 arg0)
		{
			foreach (UnityAction<T0> listener in _listeners.ToArray())
			{
				listener?.Invoke(arg0);
			}
		}
	}

	[Serializable]
	public class UnityEvent<T0, T1> : UnityEventBase
	{
		private readonly List<UnityAction<T0, T1>> _listeners = new List<UnityAction<T0, T1>>();

		public void AddListener(UnityAction<T0, T1> call)
		{
			if (call != null)
			{
				_listeners.Add(call);
			}
		}

		public void RemoveListener(UnityAction<T0, T1> call)
		{
			if (call != null)
			{
				_listeners.Remove(call);
			}
		}

		public override void RemoveAllListeners()
		{
			_listeners.Clear();
		}

		public void Invoke(T0 arg0, T1 arg1)
		{
			foreach (UnityAction<T0, T1> listener in _listeners.ToArray())
			{
				listener?.Invoke(arg0, arg1);
			}
		}
	}

	[Serializable]
	public class UnityEvent<T0, T1, T2> : UnityEventBase
	{
		private readonly List<UnityAction<T0, T1, T2>> _listeners = new List<UnityAction<T0, T1, T2>>();

		public void AddListener(UnityAction<T0, T1, T2> call)
		{
			if (call != null)
			{
				_listeners.Add(call);
			}
		}

		public void RemoveListener(UnityAction<T0, T1, T2> call)
		{
			if (call != null)
			{
				_listeners.Remove(call);
			}
		}

		public override void RemoveAllListeners()
		{
			_listeners.Clear();
		}

		public void Invoke(T0 arg0, T1 arg1, T2 arg2)
		{
			foreach (UnityAction<T0, T1, T2> listener in _listeners.ToArray())
			{
				listener?.Invoke(arg0, arg1, arg2);
			}
		}
	}

	[Serializable]
	public class UnityEvent<T0, T1, T2, T3> : UnityEventBase
	{
		private readonly List<UnityAction<T0, T1, T2, T3>> _listeners = new List<UnityAction<T0, T1, T2, T3>>();

		public void AddListener(UnityAction<T0, T1, T2, T3> call)
		{
			if (call != null)
			{
				_listeners.Add(call);
			}
		}

		public void RemoveListener(UnityAction<T0, T1, T2, T3> call)
		{
			if (call != null)
			{
				_listeners.Remove(call);
			}
		}

		public override void RemoveAllListeners()
		{
			_listeners.Clear();
		}

		public void Invoke(T0 arg0, T1 arg1, T2 arg2, T3 arg3)
		{
			foreach (UnityAction<T0, T1, T2, T3> listener in _listeners.ToArray())
			{
				listener?.Invoke(arg0, arg1, arg2, arg3);
			}
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Extensions/ComponentExtensions.cs)UNITYPATH", R"UNITYSRC(using Godot;
using System.Collections;
using System.Collections.Generic;


namespace UnityEngine
{
	public static class ComponentExtensions
	{
		public static T AddComponent<T>(this Node node) where T : Node, new()
		{
			T newNode = new T();

			node.AddChild(newNode);

			return newNode;
		}


		public static T GetComponent<T> (this Node node) where T : Node
		{
			return node as T;
		}


		public static T GetComponentInParent<T> (this Node node) where T : Node
		{
			Node curNode = node;

			do
			{
				if ( node is T )
				{
					return node as T;
				}

				node = node.GetParent();
			}
			while ( node != null );

			return null;
		}


		public static T[] GetComponentsInParent<T> (this Node node) where T : Node
		{
			Node curNode = node;
			List<T> components = new List<T>();

			do
			{
				if ( node is T )
				{
					components.Add(node as T);
				}

				node = node.GetParent();
			}
			while ( node != null );

			return components.ToArray();
		}


		public static T GetComponentInChildren<T> (this Node node) where T : Node
		{
			return FindChild<T>(node);
		}


		static T FindChild<T>(Node parent) where T : Node
		{
			int childCount = parent.GetChildCount();

			if ( parent is T )
			{
				return parent as T;
			}

			if ( childCount > 0 )
			{
				for ( int i = 0; i < childCount; i++ )
				{
					T node = FindChild<T>(parent.GetChild(i));

					if ( node != null )
					{
						return node;
					}
				}
			}

			return null;
		}


		public static T[] GetComponentsInChildren<T> (this Node node) where T : Node
		{
			List<T> components = new List<T>();
			CollectChildComponents<T>(node, components);
			return components.ToArray();
		}


		static void CollectChildComponents<T>(Node parent, List<T> components) where T : Node
		{
			int childCount = parent.GetChildCount();

			if ( parent is T )
			{
				components.Add(parent as T);
			}

			if ( childCount > 0 )
			{
				for ( int i = 0; i < childCount; i++ )
				{
					CollectChildComponents<T>(parent.GetChild(i), components);
				}
			}
		}


		public static Coroutine StartCoroutine(this Node node, IEnumerator routine)
		{
			if (node is MonoBehaviour mb)
			{
				return mb.StartCoroutine(routine);
			}

			return new Coroutine(routine);
		}


		public static void Destroy (this Object obj)
		{
			Object.Destroy(obj);
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(Extensions/ImageConversion.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Runtime.CompilerServices;
using UnityEngine.Internal;
using UnityEngine.Scripting;

namespace UnityEngine
{
	public static class ImageConversion
	{
		//
		// Static Methods
		//
		[GeneratedByOldBindingsGenerator]
		[MethodImpl (MethodImplOptions.InternalCall)]
		public static extern byte[] EncodeToEXR (this Texture2D tex, [DefaultValue ("Texture2D.EXRFlags.None")] Texture2D.EXRFlags flags);

		[ExcludeFromDocs]
		public static byte[] EncodeToEXR (this Texture2D tex)
		{
			Texture2D.EXRFlags flags = Texture2D.EXRFlags.None;
			return tex.EncodeToEXR (flags);
		}

		[GeneratedByOldBindingsGenerator]
		[MethodImpl (MethodImplOptions.InternalCall)]
		public static extern byte[] EncodeToJPG (this Texture2D tex, int quality);

		public static byte[] EncodeToJPG (this Texture2D tex)
		{
			return tex.EncodeToJPG (75);
		}

		[GeneratedByOldBindingsGenerator]
		[MethodImpl (MethodImplOptions.InternalCall)]
		public static extern byte[] EncodeToPNG (this Texture2D tex);


		public static bool LoadImage (this Texture2D tex, byte[] data, [DefaultValue ("false")] bool markNonReadable)
		{
			try
			{
				tex.LoadRawTextureData(data);
				return true;
			}
			catch
			{
				return false;
			}
		}


		public static bool LoadImage (this Texture2D tex, byte[] data)
		{
			bool markNonReadable = false;
			return tex.LoadImage (data, markNonReadable);
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(GodotCompatibility/CompatTypes.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	/// <summary>
	/// Identifies compatibility-layer wrapper components and decides whether a
	/// given Godot scene node can logically host them. Converted Unity scripts
	/// can then call GetComponent/FindObjectsOfType on the same node structures
	/// the importer produces.
	/// </summary>
	internal static class CompatTypes
	{
		public static bool IsCompatWrapper(Type type)
		{
			string? ns = type.Namespace;
			if (ns == null)
			{
				return false;
			}
			return ns == "UnityEngine" || ns.StartsWith("UnityEngine.", StringComparison.Ordinal)
				|| ns == "TMPro" || ns.StartsWith("TMPro.", StringComparison.Ordinal);
		}

		public static bool NodeSupportsWrapper(Type type, Godot.Node? node)
		{
			if (node == null)
			{
				return false;
			}
			if (type == typeof(AudioSource))
			{
				return HasSelfOrChild<Godot.AudioStreamPlayer>(node) || HasSelfOrChild<Godot.AudioStreamPlayer3D>(node);
			}
			if (type == typeof(Animator))
			{
				return HasSelfOrChild<Godot.AnimationPlayer>(node);
			}
			if (type == typeof(SpriteRenderer))
			{
				return node is Godot.Sprite3D || HasChild<Godot.Sprite3D>(node);
			}
			if (type == typeof(UnityEngine.Canvas) || type == typeof(UnityEngine.UI.CanvasScaler)
				|| type == typeof(UnityEngine.UI.GraphicRaycaster) || type == typeof(UnityEngine.CanvasGroup))
			{
				return node is Godot.CanvasLayer || node is Godot.Control;
			}
			if (type == typeof(UnityEngine.UI.Button) || type == typeof(UnityEngine.UI.Toggle)
				|| type == typeof(TMPro.TMP_Dropdown) || type == typeof(TMPro.TMP_InputField))
			{
				return node is Godot.BaseButton || node is Godot.OptionButton || node is Godot.LineEdit;
			}
			if (type == typeof(UnityEngine.UI.Slider) || type == typeof(UnityEngine.UI.Scrollbar))
			{
				return node is Godot.Range;
			}
			if (type == typeof(UnityEngine.UI.Dropdown))
			{
				return node is Godot.OptionButton;
			}
			if (type == typeof(UnityEngine.UI.InputField))
			{
				return node is Godot.LineEdit;
			}
			if (type == typeof(UnityEngine.UI.ScrollRect))
			{
				return node is Godot.ScrollContainer || node is Godot.Control;
			}
			if (type == typeof(TMPro.TextMeshProUGUI) || type == typeof(TMPro.TextMeshPro))
			{
				return node is Godot.Label || node is Godot.Control;
			}
			if (typeof(UnityEngine.UI.Graphic).IsAssignableFrom(type)
				|| typeof(UnityEngine.UI.Selectable).IsAssignableFrom(type)
				|| type == typeof(UnityEngine.UI.ToggleGroup)
				|| type == typeof(TMPro.TMP_Text))
			{
				return node is Godot.Control;
			}
			// Unknown wrapper type: allow on any Node so user scripts can use
			// components that are not tied to a specific Godot node type.
			return node is Godot.Node;
		}

		private static bool HasSelfOrChild<T>(Godot.Node node) where T : Godot.Node
		{
			return node is T || HasChild<T>(node);
		}

		private static bool HasChild<T>(Godot.Node node) where T : Godot.Node
		{
			foreach (Godot.Node child in node.GetChildren())
			{
				if (child is T)
				{
					return true;
				}
				if (HasChild<T>(child))
				{
					return true;
				}
			}
			return false;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(GodotCompatibility/UGGameObject.cs)UNITYPATH", R"UNITYSRC(#if !UNITY_2017_1_OR_NEWER

using Godot;

namespace UnitedGodot
{
	/// <summary>
	/// Compatibility helper kept for projects originally ported with
	/// united-godot. Converted Redot scenes attach MonoBehaviours directly to
	/// their GameObject node, so this wrapper simply forwards to that node.
	/// </summary>
	public partial class UGGameObject : Node3D
	{
		private UnityEngine.GameObject? _innerGameObject;

		public static UnityEngine.GameObject FromNode3D(Node3D node3D)
		{
			return UnityEngine.GameObject.ForNode(node3D)!;
		}

		public UnityEngine.GameObject InnerGameObject
		{
			get => _innerGameObject ??= UnityEngine.GameObject.ForNode(this)!;
		}
	}
}

#endif
)UNITYSRC" },
	{ R"UNITYPATH(GodotCompatibility/UnitedGodotGlobal.cs)UNITYPATH", R"UNITYSRC(namespace UnitedGodot
{
	/// <summary>
	/// Global flags for detecting the runtime environment.
	/// Provides compatibility with the UnitedGodot reference project.
	/// </summary>
	public static class Global
	{
		/// <summary>
		/// True when running under Godot, false when running under Unity.
		/// </summary>
		public const bool isGodot = true;
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(GodotCompatibility/UnityEngineAutoLoad.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Autoload that drives global Unity timing (Time.time / Time.deltaTime)
	/// for converted projects. Register it as "UnityEngineAutoLoad" in
	/// project.godot, or rely on the static Instance accessor which creates the
	/// node lazily.
	/// </summary>
	public partial class UnityEngineAutoLoad : Node
	{
		private static UnityEngineAutoLoad? _instance;

		public static UnityEngineAutoLoad? Instance
		{
			get
			{
				if (_instance == null || !GodotObject.IsInstanceValid(_instance))
				{
					_instance = new UnityEngineAutoLoad();
					Engine.GetMainLoop()?.CallDeferred(Node.MethodName.AddChild, _instance);
				}
				return _instance;
			}
		}

		public UnityEngineAutoLoad()
		{
			_instance = this;
		}

		public override void _Ready()
		{
			// Keep this node alive across scene changes like Unity's DontDestroyOnLoad.
			// (No-op when loaded through autoload; kept simple for standalone use.)
		}

		public override void _Process(double delta)
		{
			Time.time += (float)delta;
			Time.deltaTime = (float)delta;
			Time.unscaledTime += (float)delta;
			Time.unscaledDeltaTime = (float)delta;
		}

		public override void _PhysicsProcess(double delta)
		{
			Time.fixedDeltaTime = (float)delta;
		}

		public void Quit()
		{
			GetTree()?.Quit();
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(GodotCompatibility/UnityObjectOps.cs)UNITYPATH", R"UNITYSRC(using System;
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
)UNITYSRC"
R"UNITYSRC(			Godot.SceneTree? tree = Godot.Engine.GetMainLoop() as Godot.SceneTree;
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
)UNITYSRC" },
	{ R"UNITYPATH(GodotCompatibility/UnityRuntime.cs)UNITYPATH", R"UNITYSRC(using System;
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
)UNITYSRC" },
	{ R"UNITYPATH(GodotCompatibility/Visibility/CanvasItemVisibilityHandler.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	class CanvasItemVisibilityHandler : VisibilityHandler
	{
		public override bool IsVisible
		{
			get
			{
				return CanvasItem.Visible;
			}
		}

		CanvasItem CanvasItem;


		public CanvasItemVisibilityHandler(CanvasItem canvasItem)
		{
			this.CanvasItem = canvasItem;
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(GodotCompatibility/Visibility/SpatialVisibilityHandler.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	class SpatialVisibilityHandler : VisibilityHandler
	{
		public override bool IsVisible => node3D.Visible;

		Node3D node3D;

		public SpatialVisibilityHandler(Node3D node)
		{
			this.node3D = node;
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(GodotCompatibility/Visibility/VisibilityHandler.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	class VisibilityHandler
	{
		public virtual bool IsVisible { get { return true; } }
	}
})UNITYSRC" },
	{ R"UNITYPATH(InputSystem/InputSystem.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections.Generic;
using UnityEngine.InputSystem.Utilities;
using System.Collections;

namespace UnityEngine.InputSystem
{
	public enum Key
	{
		None = 0,
		Space = 1,
		Enter = 2,
		Tab = 3,
		Backquote = 4,
		Quote = 5,
		Semicolon = 6,
		Comma = 7,
		Period = 8,
		Slash = 9,
		Backslash = 10,
		LeftBracket = 11,
		RightBracket = 12,
		Minus = 13,
		Equals = 14,
		A = 15,
		B = 16,
		C = 17,
		D = 18,
		E = 19,
		F = 20,
		G = 21,
		H = 22,
		I = 23,
		J = 24,
		K = 25,
		L = 26,
		M = 27,
		N = 28,
		O = 29,
		P = 30,
		Q = 31,
		R = 32,
		S = 33,
		T = 34,
		U = 35,
		V = 36,
		W = 37,
		X = 38,
		Y = 39,
		Z = 40,
		Digit1 = 41,
		Digit2 = 42,
		Digit3 = 43,
		Digit4 = 44,
		Digit5 = 45,
		Digit6 = 46,
		Digit7 = 47,
		Digit8 = 48,
		Digit9 = 49,
		Digit0 = 50,
		LeftShift = 51,
		RightShift = 52,
		LeftAlt = 53,
		RightAlt = 54,
		LeftCtrl = 55,
		RightCtrl = 56,
		Escape = 57,
		LeftArrow = 58,
		RightArrow = 59,
		UpArrow = 60,
		DownArrow = 61,
		Backspace = 62,
		Delete = 63,
		F1 = 64,
		F2 = 65,
		F3 = 66,
		F4 = 67,
		F5 = 68,
		F6 = 69,
		F7 = 70,
		F8 = 71,
		F9 = 72,
		F10 = 73,
		F11 = 74,
		F12 = 75,
		PageUp = 76,
		PageDown = 77,
		Home = 78,
		End = 79,
		Insert = 80,
		CapsLock = 81,
		NumLock = 82,
		PrintScreen = 83,
		ScrollLock = 84,
		Pause = 85,
		ContextMenu = 86
	}

	public enum InputActionType
	{
		Value = 0,
		Button = 1,
		PassThrough = 2
	}

	public enum InputActionPhase
	{
		Disabled = 0,
		Waiting = 1,
		Started = 2,
		Performed = 3,
		Canceled = 4
	}

	public class InputControl
	{
		public string name { get; set; } = "";
		public string displayName { get; set; } = "";
		public string path { get; set; } = "";
		public bool noisy { get; set; }
		public bool synthetic { get; set; }

		public virtual object? ReadValueAsObject() => null;
		public T ReadValue<T>() where T : struct => default;
	}

	public class InputControl<TValue> : InputControl where TValue : struct
	{
		public TValue ReadValue() => default;
	}

	public class ButtonControl : InputControl<float>
	{
		public bool isPressed { get; set; }
		public bool wasPressedThisFrame { get; set; }
		public bool wasReleasedThisFrame { get; set; }
	}

	public class KeyControl : ButtonControl
	{
		public Key keyCode { get; set; }
	}

	public class InputAction
	{
		public struct CallbackContext
		{
			public InputAction action { get; internal set; }
			public InputControl? control { get; internal set; }
			public double time { get; internal set; }
			public double startTime { get; internal set; }
			public InputActionPhase phase { get; internal set; }
			public bool performed { get; internal set; }
			public bool started { get; internal set; }
			public bool canceled { get; internal set; }
			public int valueSizeInBytes { get; internal set; }
			public object? interaction { get; internal set; }

			public T ReadValue<T>() where T : struct => default;
			public object? ReadValueAsObject() => null;
		}

		public string name { get; set; } = "";
		public InputActionType type { get; set; } = InputActionType.Button;
		public Guid id { get; set; } = Guid.NewGuid();
		public bool enabled { get; private set; }
		public InputActionPhase phase { get; private set; } = InputActionPhase.Disabled;
		public string[] bindings { get; set; } = Array.Empty<string>();
		public string[] interactions { get; set; } = Array.Empty<string>();
		public string[] processors { get; set; } = Array.Empty<string>();

		public event Action<CallbackContext>? started;
		public event Action<CallbackContext>? performed;
		public event Action<CallbackContext>? canceled;

		public InputAction() { }

		public InputAction(string name)
		{
			this.name = name;
		}

		public void Enable()
		{
			enabled = true;
			if (phase == InputActionPhase.Disabled)
			{
				phase = InputActionPhase.Waiting;
			}
		}

		public void Disable()
		{
			enabled = false;
			phase = InputActionPhase.Disabled;
		}

		public bool IsPressed() => false;
		public bool WasPressedThisFrame() => false;
		public bool WasReleasedThisFrame() => false;
		public T ReadValue<T>() where T : struct => default;
		public object? ReadValueAsObject() => null;
		public void Reset() { }

		public InputAction Setup()
		{
			return this;
		}

		public void AddBinding(string path, string? interactions = null, string? processors = null, string? groups = null)
		{
			List<string> list = new List<string>(bindings);
			list.Add(path ?? "");
			bindings = list.ToArray();
		}

		public void AddBinding(string path, string? interactions, string? processors)
		{
			AddBinding(path, interactions, processors, null);
		}

		public void RemoveAllBindings()
		{
			bindings = Array.Empty<string>();
		}

		public string GetBindingDisplayString(int bindingMask = 0, string? options = null) => "";
		public InputActionMap? actionMap => null;

		internal void TriggerStarted()
		{
			phase = InputActionPhase.Started;
			started?.Invoke(new CallbackContext { action = this, phase = InputActionPhase.Started, started = true });
		}

		internal void TriggerPerformed()
		{
			phase = InputActionPhase.Performed;
			performed?.Invoke(new CallbackContext { action = this, phase = InputActionPhase.Performed, performed = true });
		}

		internal void TriggerCanceled()
		{
			phase = InputActionPhase.Canceled;
			canceled?.Invoke(new CallbackContext { action = this, phase = InputActionPhase.Canceled, canceled = true });
		}
	}

	public class InputActionMap
	{
		public string name { get; set; } = "";
		public string? asset { get; set; }
		public bool enabled { get; private set; }
		public IReadOnlyList<InputAction> actions { get; }

		private readonly List<InputAction> _actions;

		public InputActionMap()
		{
			_actions = new List<InputAction>();
			actions = _actions;
		}

		public InputActionMap(string name) : this()
		{
			this.name = name;
		}

		public IEnumerator<InputAction> GetEnumerator() => _actions.GetEnumerator();

		public bool Contains(InputAction action) => _actions.Contains(action);

		public InputAction AddAction(string name, InputActionType type = InputActionType.Button, string? binding = null)
		{
			InputAction action = new InputAction(name) { type = type };
			if (!string.IsNullOrEmpty(binding))
			{
				action.AddBinding(binding);
			}
			_actions.Add(action);
			return action;
		}

		public InputAction? FindAction(string name, bool throwIfNotFound = false)
		{
			foreach (InputAction action in _actions)
			{
				if (action.name == name)
				{
					return action;
				}
			}
			return null;
		}

		public void Enable()
		{
			enabled = true;
			foreach (InputAction action in _actions)
			{
				action.Enable();
			}
		}

		public void Disable()
		{
			enabled = false;
			foreach (InputAction action in _actions)
			{
				action.Disable();
			}
		}
	}

	public partial class InputActionAsset : ScriptableObject
	{
		private readonly List<InputActionMap> _actionMaps = new();
		private readonly List<InputControlScheme> _controlSchemes = new();
		private readonly List<InputBinding> _bindings = new();

		public IReadOnlyList<InputActionMap> actionMaps => _actionMaps;
		public bool enabled { get; private set; }
		public InputBinding? bindingMask { get; set; }
		public ReadOnlyArray<InputDevice>? devices { get; set; }
		public ReadOnlyArray<InputControlScheme> controlSchemes => new ReadOnlyArray<InputControlScheme>(_controlSchemes.ToArray());
		public IEnumerable<InputBinding> bindings => _bindings;

		public static InputActionAsset FromJson(string json)
		{
			return new InputActionAsset();
		}

		public string ToJson() => "{}";

		public InputActionMap AddActionMap(string name)
		{
			InputActionMap map = new InputActionMap(name) { asset = name };
			_actionMaps.Add(map);
			return map;
		}

		public InputAction? FindAction(string name, bool throwIfNotFound = false)
		{
			foreach (InputActionMap map in _actionMaps)
			{
				InputAction? action = map.FindAction(name);
				if (action != null)
				{
					return action;
				}
			}
			if (throwIfNotFound)
)UNITYSRC"
R"UNITYSRC(			{
				throw new ArgumentException("Action not found: " + name);
			}
			return null;
		}

		public InputAction? FindAction(Guid id)
		{
			foreach (InputActionMap map in _actionMaps)
			{
				foreach (InputAction action in map.actions)
				{
					if (action.id == id)
					{
						return action;
					}
				}
			}
			return null;
		}

		public InputActionMap? FindActionMap(string name, bool throwIfNotFound = false)
		{
			foreach (InputActionMap map in _actionMaps)
			{
				if (map.name == name)
				{
					return map;
				}
			}
			if (throwIfNotFound)
			{
				throw new ArgumentException("Action map not found: " + name);
			}
			return null;
		}

		public InputActionMap? FindActionMap(Guid id)
		{
			foreach (InputActionMap map in _actionMaps)
			{
				if (map.name.GetHashCode() == id.GetHashCode())
				{
					return map;
				}
			}
			return null;
		}

		public int FindControlSchemeIndex(string name)
		{
			for (int i = 0; i < _controlSchemes.Count; i++)
			{
				if (_controlSchemes[i].name == name)
				{
					return i;
				}
			}
			return -1;
		}

		public bool Contains(InputAction action)
		{
			foreach (InputActionMap map in _actionMaps)
			{
				if (map.Contains(action))
				{
					return true;
				}
			}
			return false;
		}

		public int FindBinding(InputBinding bindingMask, out InputAction? action)
		{
			action = null;
			return -1;
		}

		public IEnumerator<InputAction> GetEnumerator()
		{
			List<InputAction> result = new List<InputAction>();
			foreach (InputActionMap map in _actionMaps)
			{
				result.AddRange(map.actions);
			}
			return result.GetEnumerator();
		}

		public void Enable()
		{
			enabled = true;
			foreach (InputActionMap map in _actionMaps)
			{
				map.Enable();
			}
		}

		public void Disable()
		{
			enabled = false;
			foreach (InputActionMap map in _actionMaps)
			{
				map.Disable();
			}
		}
	}

	public partial class InputActionReference : ScriptableObject
	{
		private InputAction? _action;

		public InputAction? action
		{
			get => _action;
			set => _action = value;
		}

		public InputActionAsset? asset { get; set; }

		public static InputActionReference Create(InputAction action, InputActionAsset? asset = null)
		{
			return new InputActionReference { action = action, asset = asset };
		}

		public InputAction ToInputAction() => action ?? new InputAction();
	}

	public partial class PlayerInput : ComponentBase
	{
		public InputActionAsset? actions { get; set; }
		public string defaultControlMapName { get; set; } = "";
		public string defaultActionMap { get; set; } = "";
		public bool inputEnabled { get; set; } = true;
		public int playerIndex { get; set; } = 0;
		public string currentControlScheme { get; set; } = "";
		public ReadOnlyArray<InputDevice> devices => default;
		public InputUser? user { get; set; }
		public Camera? camera { get; set; }
		public bool neverAutoSwitchControlSchemes { get; set; }
		public void ActivateInput() { inputEnabled = true; }
		public void DeactivateInput() { inputEnabled = false; }
		public void SwitchCurrentControlScheme(params string[] controlSchemes)
		{
			if (controlSchemes != null && controlSchemes.Length > 0)
			{
				currentControlScheme = controlSchemes[0];
			}
		}
		public void SwitchCurrentControlScheme(string controlScheme, InputDevice device)
		{
			currentControlScheme = controlScheme ?? "";
		}
		public T? GetDevice<T>() where T : InputControl => null;
		public static event Action<PlayerInput>? onPlayerJoined;
		public static event Action<PlayerInput>? onPlayerLeft;
	}

	public static class InputSystem
	{
		public static InputActionAsset? actions { get; set; }
		public static bool settingsUpdateMode { get; set; }
		public static void Update() { }
	}
}

namespace UnityEngine.InputSystem
{
	public struct InputBinding : IEquatable<InputBinding>
	{
		public string path { get; set; }
		public string action { get; set; }
		public string groups { get; set; }
		public string interactions { get; set; }
		public string processors { get; set; }
		public string name { get; set; }
		public bool isComposite { get; set; }
		public bool isPartOfComposite { get; set; }
		public bool isNegative { get; set; }
		public string overridePath { get; set; }
		public Guid id { get; set; }
		public string effectivePath => string.IsNullOrEmpty(overridePath) ? path : overridePath;
		public string effectiveInteractions => interactions ?? "";
		public string effectiveProcessors => processors ?? "";

		public InputBinding(string path, string action, string groups = null, string interactions = null, string processors = null)
		{
			this.path = path ?? "";
			this.action = action ?? "";
			this.groups = groups ?? "";
			this.interactions = interactions ?? "";
			this.processors = processors ?? "";
			name = "";
			isComposite = false;
			isPartOfComposite = false;
			isNegative = false;
			overridePath = null;
			id = Guid.NewGuid();
		}

		public bool Equals(InputBinding other) => id == other.id && path == other.path && action == other.action;
		public override bool Equals(object? obj) => obj is InputBinding other && Equals(other);
		public override int GetHashCode() => id.GetHashCode();
		public static bool operator ==(InputBinding left, InputBinding right) => left.Equals(right);
		public static bool operator !=(InputBinding left, InputBinding right) => !left.Equals(right);
		public override string ToString() => $"{path} -> {action}";
	}

	public struct InputControlScheme
	{
		public string name { get; set; }
		public string bindingGroup { get; set; }
		public ReadOnlyArray<InputControlScheme.DeviceRequirement> devices { get; set; }
		public bool supportsMouse => false;

		public struct DeviceRequirement
		{
			public string controlPath { get; set; }
			public bool isOptional { get; set; }
			public bool isOR { get; set; }
		}
	}

	public class InputDevice : InputControl
	{
		public int deviceId { get; set; }
		public string displayName { get; set; } = "";
		public bool enabled { get; set; } = true;
		public bool added { get; set; } = true;
		public InputDeviceDescription description { get; set; }
		public static ReadOnlyArray<InputDevice> all => default;
	}

	public struct InputDeviceDescription
	{
		public string interfaceName { get; set; }
		public string deviceClass { get; set; }
		public string manufacturer { get; set; }
		public string product { get; set; }
		public string serial { get; set; }
		public string version { get; set; }
	}

	public struct InputValue
	{
		private bool _pressed;

		public bool isPressed => _pressed;

		public T Get<T>() where T : struct => default;

		public bool TryGetValue<T>(out T value) where T : struct
		{
			value = default;
			return false;
		}

		public static implicit operator bool(InputValue value) => value.isPressed;
	}

	public class InputUser
	{
		public int id { get; set; }
		public int index { get; set; }
	}

	public class Keyboard : InputDevice
	{
		public static Keyboard? current => null;

		private static KeyControl MakeKey(Key key) => new KeyControl { keyCode = key };

		public ButtonControl? anyKey { get; set; } = new ButtonControl();
		public KeyControl? spaceKey { get; set; } = MakeKey(Key.Space);
		public KeyControl? enterKey { get; set; } = MakeKey(Key.Enter);
		public KeyControl? tabKey { get; set; } = MakeKey(Key.Tab);
		public KeyControl? backquoteKey { get; set; } = MakeKey(Key.Backquote);
		public KeyControl? quoteKey { get; set; } = MakeKey(Key.Quote);
		public KeyControl? semicolonKey { get; set; } = MakeKey(Key.Semicolon);
		public KeyControl? commaKey { get; set; } = MakeKey(Key.Comma);
		public KeyControl? periodKey { get; set; } = MakeKey(Key.Period);
		public KeyControl? slashKey { get; set; } = MakeKey(Key.Slash);
		public KeyControl? backslashKey { get; set; } = MakeKey(Key.Backslash);
		public KeyControl? leftBracketKey { get; set; } = MakeKey(Key.LeftBracket);
		public KeyControl? rightBracketKey { get; set; } = MakeKey(Key.RightBracket);
		public KeyControl? minusKey { get; set; } = MakeKey(Key.Minus);
)UNITYSRC"
R"UNITYSRC(		public KeyControl? equalsKey { get; set; } = MakeKey(Key.Equals);
		public KeyControl? escapeKey { get; set; } = MakeKey(Key.Escape);
		public KeyControl? leftShiftKey { get; set; } = MakeKey(Key.LeftShift);
		public KeyControl? rightShiftKey { get; set; } = MakeKey(Key.RightShift);
		public KeyControl? leftAltKey { get; set; } = MakeKey(Key.LeftAlt);
		public KeyControl? rightAltKey { get; set; } = MakeKey(Key.RightAlt);
		public KeyControl? leftCtrlKey { get; set; } = MakeKey(Key.LeftCtrl);
		public KeyControl? rightCtrlKey { get; set; } = MakeKey(Key.RightCtrl);
		public KeyControl? leftArrowKey { get; set; } = MakeKey(Key.LeftArrow);
		public KeyControl? rightArrowKey { get; set; } = MakeKey(Key.RightArrow);
		public KeyControl? upArrowKey { get; set; } = MakeKey(Key.UpArrow);
		public KeyControl? downArrowKey { get; set; } = MakeKey(Key.DownArrow);
		public KeyControl? backspaceKey { get; set; } = MakeKey(Key.Backspace);
		public KeyControl? deleteKey { get; set; } = MakeKey(Key.Delete);
		public KeyControl? pageUpKey { get; set; } = MakeKey(Key.PageUp);
		public KeyControl? pageDownKey { get; set; } = MakeKey(Key.PageDown);
		public KeyControl? homeKey { get; set; } = MakeKey(Key.Home);
		public KeyControl? endKey { get; set; } = MakeKey(Key.End);
		public KeyControl? insertKey { get; set; } = MakeKey(Key.Insert);
		public KeyControl? capsLockKey { get; set; } = MakeKey(Key.CapsLock);
		public KeyControl? numLockKey { get; set; } = MakeKey(Key.NumLock);
		public KeyControl? printScreenKey { get; set; } = MakeKey(Key.PrintScreen);
		public KeyControl? scrollLockKey { get; set; } = MakeKey(Key.ScrollLock);
		public KeyControl? pauseKey { get; set; } = MakeKey(Key.Pause);
		public KeyControl? contextMenuKey { get; set; } = MakeKey(Key.ContextMenu);
		public KeyControl? aKey { get; set; } = MakeKey(Key.A);
		public KeyControl? bKey { get; set; } = MakeKey(Key.B);
		public KeyControl? cKey { get; set; } = MakeKey(Key.C);
		public KeyControl? dKey { get; set; } = MakeKey(Key.D);
		public KeyControl? eKey { get; set; } = MakeKey(Key.E);
		public KeyControl? fKey { get; set; } = MakeKey(Key.F);
		public KeyControl? gKey { get; set; } = MakeKey(Key.G);
		public KeyControl? hKey { get; set; } = MakeKey(Key.H);
		public KeyControl? iKey { get; set; } = MakeKey(Key.I);
		public KeyControl? jKey { get; set; } = MakeKey(Key.J);
		public KeyControl? kKey { get; set; } = MakeKey(Key.K);
		public KeyControl? lKey { get; set; } = MakeKey(Key.L);
		public KeyControl? mKey { get; set; } = MakeKey(Key.M);
		public KeyControl? nKey { get; set; } = MakeKey(Key.N);
		public KeyControl? oKey { get; set; } = MakeKey(Key.O);
		public KeyControl? pKey { get; set; } = MakeKey(Key.P);
		public KeyControl? qKey { get; set; } = MakeKey(Key.Q);
		public KeyControl? rKey { get; set; } = MakeKey(Key.R);
		public KeyControl? sKey { get; set; } = MakeKey(Key.S);
		public KeyControl? tKey { get; set; } = MakeKey(Key.T);
		public KeyControl? uKey { get; set; } = MakeKey(Key.U);
		public KeyControl? vKey { get; set; } = MakeKey(Key.V);
		public KeyControl? wKey { get; set; } = MakeKey(Key.W);
		public KeyControl? xKey { get; set; } = MakeKey(Key.X);
		public KeyControl? yKey { get; set; } = MakeKey(Key.Y);
		public KeyControl? zKey { get; set; } = MakeKey(Key.Z);
		public KeyControl? digit0Key { get; set; } = MakeKey(Key.Digit0);
		public KeyControl? digit1Key { get; set; } = MakeKey(Key.Digit1);
		public KeyControl? digit2Key { get; set; } = MakeKey(Key.Digit2);
		public KeyControl? digit3Key { get; set; } = MakeKey(Key.Digit3);
		public KeyControl? digit4Key { get; set; } = MakeKey(Key.Digit4);
		public KeyControl? digit5Key { get; set; } = MakeKey(Key.Digit5);
		public KeyControl? digit6Key { get; set; } = MakeKey(Key.Digit6);
		public KeyControl? digit7Key { get; set; } = MakeKey(Key.Digit7);
		public KeyControl? digit8Key { get; set; } = MakeKey(Key.Digit8);
		public KeyControl? digit9Key { get; set; } = MakeKey(Key.Digit9);
		public KeyControl? f1Key { get; set; } = MakeKey(Key.F1);
		public KeyControl? f2Key { get; set; } = MakeKey(Key.F2);
		public KeyControl? f3Key { get; set; } = MakeKey(Key.F3);
		public KeyControl? f4Key { get; set; } = MakeKey(Key.F4);
		public KeyControl? f5Key { get; set; } = MakeKey(Key.F5);
		public KeyControl? f6Key { get; set; } = MakeKey(Key.F6);
		public KeyControl? f7Key { get; set; } = MakeKey(Key.F7);
		public KeyControl? f8Key { get; set; } = MakeKey(Key.F8);
		public KeyControl? f9Key { get; set; } = MakeKey(Key.F9);
		public KeyControl? f10Key { get; set; } = MakeKey(Key.F10);
		public KeyControl? f11Key { get; set; } = MakeKey(Key.F11);
		public KeyControl? f12Key { get; set; } = MakeKey(Key.F12);
		public KeyControl? this[Key key] => null;
	}

	public class Mouse : InputDevice
	{
		public static Mouse? current => null;
		public ButtonControl? leftButton { get; set; }
		public ButtonControl? rightButton { get; set; }
		public ButtonControl? middleButton { get; set; }
		public Vector2Control? position { get; set; }
		public Vector2Control? delta { get; set; }
		public Vector2Control? scroll { get; set; }
	}

	public class Pen : InputDevice
	{
		public static Pen? current => null;
	}

	public class Touchscreen : InputDevice
	{
		public static Touchscreen? current => null;
	}

	public class Pointer : InputDevice
	{
		public static Pointer? current => null;
		public Vector2Control? position { get; set; }
		public Vector2Control? delta { get; set; }
		public ButtonControl? press { get; set; }
	}

	public class Vector2Control : InputControl<Vector2>
	{
		public new Vector2 ReadValue() => ReadValue<Vector2>();
	}

	public class Vector3Control : InputControl<Vector3> { }
	public class AxisControl : InputControl<float> { }
	public class IntegerControl : InputControl<int> { }
	public class StickControl : Vector2Control
	{
		public ButtonControl? up { get; set; } = new ButtonControl();
		public ButtonControl? down { get; set; } = new ButtonControl();
		public ButtonControl? left { get; set; } = new ButtonControl();
		public ButtonControl? right { get; set; } = new ButtonControl();
	}
	public class DpadControl : Vector2Control
	{
		public ButtonControl? up { get; set; } = new ButtonControl();
		public ButtonControl? down { get; set; } = new ButtonControl();
		public ButtonControl? left { get; set; } = new ButtonControl();
		public ButtonControl? right { get; set; } = new ButtonControl();
	}

	public class Gamepad : InputDevice
	{
		public static Gamepad? current => null;
		public StickControl? leftStick { get; set; }
		public StickControl? rightStick { get; set; }
		public ButtonControl? leftStickButton { get; set; } = new ButtonControl();
		public ButtonControl? rightStickButton { get; set; } = new ButtonControl();
		public DpadControl? dpad { get; set; }
		public ButtonControl? startButton { get; set; } = new ButtonControl();
		public ButtonControl? selectButton { get; set; } = new ButtonControl();
		public ButtonControl? buttonSouth { get; set; } = new ButtonControl();
		public ButtonControl? buttonEast { get; set; } = new ButtonControl();
		public ButtonControl? buttonWest { get; set; } = new ButtonControl();
		public ButtonControl? buttonNorth { get; set; } = new ButtonControl();
		public ButtonControl? leftShoulder { get; set; } = new ButtonControl();
		public ButtonControl? rightShoulder { get; set; } = new ButtonControl();
		public ButtonControl? leftTrigger { get; set; } = new ButtonControl();
		public ButtonControl? rightTrigger { get; set; } = new ButtonControl();
	}

	public interface IInputActionCollection : IEnumerable<InputAction>
	{
		void Enable();
		void Disable();
	}

	public interface IInputActionCollection2 : IInputActionCollection
	{
		IEnumerable<InputBinding> bindings { get; }
		int FindBinding(InputBinding bindingMask, out InputAction action);
	}

	public partial class PlayerInputManager : MonoBehaviour
	{
		public bool enabled { get; set; } = true;
		public bool joiningEnabled { get; set; }
)UNITYSRC"
R"UNITYSRC(		public PlayerInput? playerPrefab { get; set; }
		public bool splitScreen { get; set; }
		public int maxPlayerCount { get; set; } = 4;
		public int playerCount { get; set; }
		public InputActionProperty joinAction { get; set; }
		public void EnableJoining() { joiningEnabled = true; }
		public void DisableJoining() { joiningEnabled = false; }
		public static PlayerInputManager? instance => null;
	}

	public struct InputActionProperty
	{
		public InputAction? action { get; set; }
		public InputActionReference? reference { get; set; }
		public InputActionProperty(InputAction action) { this.action = action; reference = null; }
		public InputActionProperty(InputActionReference reference) { action = null; this.reference = reference; }
		public static implicit operator InputAction(InputActionProperty property) => property.action ?? new InputAction();
	}
}

namespace UnityEngine.InputSystem.Utilities
{
	public struct ReadOnlyArray<T> : IReadOnlyList<T>, IEnumerable<T>
	{
		private readonly T[]? _array;

		public ReadOnlyArray(T[] array)
		{
			_array = array;
		}

		public ReadOnlyArray(T[] array, int length)
		{
			if (array == null || length <= 0)
			{
				_array = Array.Empty<T>();
				return;
			}
			T[] copy = new T[length];
			Array.Copy(array, copy, length);
			_array = copy;
		}

		public int Count => _array?.Length ?? 0;
		public T this[int index] => _array != null ? _array[index] : default!;

		public IEnumerator<T> GetEnumerator()
		{
			if (_array == null)
			{
				yield break;
			}
			for (int i = 0; i < _array.Length; i++)
			{
				yield return _array[i];
			}
		}

		IEnumerator IEnumerable.GetEnumerator() => GetEnumerator();

		public T[] ToArray()
		{
			if (_array == null)
			{
				return Array.Empty<T>();
			}
			T[] copy = new T[_array.Length];
			Array.Copy(_array, copy, _array.Length);
			return copy;
		}

		public static implicit operator ReadOnlyArray<T>(T[] array) => new ReadOnlyArray<T>(array);
	}

	public class InternedString
	{
		public string value { get; set; } = "";
		public InternedString(string value) { this.value = value ?? ""; }
		public override string ToString() => value;
	}

	public static class InputControlPath
	{
		public static string ToHumanReadableString(string path) => path ?? "";
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Resources/AudioClip.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	public sealed class AudioClip : Object
	{
		public delegate void PCMReaderCallback(float[] data);
		public delegate void PCMSetPositionCallback(int position);

		internal Godot.AudioStream? godotStream;

		public bool ambisonic { get; set; }
		public int channels { get; set; } = 2;
		public int frequency { get; set; } = 44100;
		public float length { get; set; }
		public bool loadInBackground { get; set; }
		public AudioDataLoadState loadState { get; set; } = AudioDataLoadState.Loaded;
		public AudioClipLoadType loadType { get; set; } = AudioClipLoadType.DecompressOnLoad;
		public bool preloadAudioData { get; set; } = true;
		public int samples { get; set; }

		private float[]? _data;

		public bool GetData(float[] data, int offsetSamples)
		{
			if (data == null || _data == null)
			{
				return false;
			}
			int count = Math.Min(data.Length, _data.Length - offsetSamples);
			if (count > 0)
			{
				Array.Copy(_data, offsetSamples, data, 0, count);
			}
			return true;
		}

		public bool SetData(float[] data, int offsetSamples)
		{
			if (data == null)
			{
				return false;
			}
			if (_data == null || _data.Length < offsetSamples + data.Length)
			{
				_data = new float[offsetSamples + data.Length];
			}
			Array.Copy(data, 0, _data, offsetSamples, data.Length);
			return true;
		}

		public bool LoadAudioData() => true;
		public bool UnloadAudioData() => true;

		public static AudioClip Create(string name, int lengthSamples, int channels, int frequency, bool stream)
		{
			return Create(name, lengthSamples, channels, frequency, stream, null, null);
		}

		public static AudioClip Create(string name, int lengthSamples, int channels, int frequency, bool stream, PCMReaderCallback? pcmReaderCallback)
		{
			return Create(name, lengthSamples, channels, frequency, stream, pcmReaderCallback, null);
		}

		public static AudioClip Create(string name, int lengthSamples, int channels, int frequency, bool stream, PCMReaderCallback? pcmReaderCallback, PCMSetPositionCallback? pcmSetPositionCallback)
		{
			AudioClip clip = new AudioClip
			{
				name = name ?? "",
				samples = lengthSamples,
				channels = channels,
				frequency = frequency,
				length = frequency > 0 ? (float)lengthSamples / frequency : 0f
			};
			clip._data = new float[lengthSamples * Math.Max(1, channels)];
			pcmReaderCallback?.Invoke(clip._data);
			return clip;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Resources/AudioSource.cs)UNITYPATH", R"UNITYSRC(using System;
using Godot;

namespace UnityEngine
{
	public enum AudioRolloffMode
	{
		Logarithmic = 0,
		Linear = 1,
		Custom = 2
	}

	public enum FFTWindow
	{
		Rectangular = 0,
		Triangle = 1,
		Hamming = 2,
		Hanning = 3,
		Blackman = 4,
		BlackmanHarris = 5
	}

	public enum AudioVelocityUpdateMode
	{
		Auto = 0,
		Fixed = 1,
		Dynamic = 2
	}

	/// <summary>
	/// Audio playback component. Wraps the AudioStreamPlayer node created by
	/// the Unity importer (or creates one on demand) and mirrors the common
	/// UnityEngine.AudioSource API.
	/// </summary>
	public partial class AudioSource : ComponentBase
	{
		private AudioClip? _clip;
		private bool _loop = false;
		private bool _playOnAwake = true;
		private float _volume = 1f;
		private float _pitch = 1f;
		private bool _mute = false;
		private float _delay = 0f;
		private float _panStereo = 0f;
		private float _spatialBlend = 0f;
		private float _reverbZoneMix = 1f;
		private float _dopplerLevel = 1f;
		private float _spread = 0f;
		private float _minDistance = 1f;
		private float _maxDistance = 500f;
		private AudioRolloffMode _rolloffMode = AudioRolloffMode.Logarithmic;
		private int _priority = 128;
		private bool _bypassEffects = false;
		private bool _bypassListenerEffects = false;
		private bool _bypassReverbZones = false;
		private bool _ignoreListenerPause = false;
		private bool _ignoreListenerVolume = false;
		private bool _playOnAwakeInitialized = false;

		private Godot.AudioStreamPlayer? GodotPlayer2D
		{
			get
			{
				Godot.Node? node = gameObject?.godot;
				if (node == null)
				{
					return null;
				}
				if (node is Godot.AudioStreamPlayer self)
				{
					return self;
				}
				foreach (Godot.Node child in node.GetChildren())
				{
					if (child is Godot.AudioStreamPlayer player)
					{
						return player;
					}
				}
				return null;
			}
		}

		private Godot.AudioStreamPlayer3D? GodotPlayer3D
		{
			get
			{
				Godot.Node? node = gameObject?.godot;
				if (node == null)
				{
					return null;
				}
				if (node is Godot.AudioStreamPlayer3D self)
				{
					return self;
				}
				foreach (Godot.Node child in node.GetChildren())
				{
					if (child is Godot.AudioStreamPlayer3D player)
					{
						return player;
					}
				}
				return null;
			}
		}

		private Godot.AudioStreamPlayer EnsurePlayer2D()
		{
			Godot.AudioStreamPlayer? player = GodotPlayer2D;
			if (player != null)
			{
				return player;
			}
			player = new Godot.AudioStreamPlayer();
			player.Name = "Audio";
			gameObject?.godot.AddChild(player);
			return player;
		}

		public AudioClip? clip
		{
			get => _clip;
			set
			{
				_clip = value;
				Godot.AudioStream? stream = value?.godotStream;
				if (GodotPlayer2D != null)
				{
					GodotPlayer2D.Stream = stream;
				}
				if (GodotPlayer3D != null)
				{
					GodotPlayer3D.Stream = stream;
				}
			}
		}

		public bool loop
		{
			get => _loop;
			set
			{
				_loop = value;
				if (GodotPlayer2D != null)
				{
					GodotPlayer2D.Stream = SetStreamLoop(GodotPlayer2D.Stream, value);
				}
				if (GodotPlayer3D != null)
				{
					GodotPlayer3D.Stream = SetStreamLoop(GodotPlayer3D.Stream, value);
				}
			}
		}

		private static Godot.AudioStream? SetStreamLoop(Godot.AudioStream? stream, bool loop)
		{
			if (stream is Godot.AudioStreamOggVorbis ogg)
			{
				ogg.Loop = loop;
			}
			else if (stream is Godot.AudioStreamMP3 mp3)
			{
				mp3.Loop = loop;
			}
			else if (stream is Godot.AudioStreamWav wav)
			{
				wav.LoopMode = loop ? Godot.AudioStreamWav.LoopModeEnum.Forward : Godot.AudioStreamWav.LoopModeEnum.Disabled;
			}
			return stream;
		}

		public bool playOnAwake
		{
			get => _playOnAwake;
			set
			{
				_playOnAwake = value;
				_playOnAwakeInitialized = true;
				if (GodotPlayer2D != null)
				{
					GodotPlayer2D.Autoplay = value;
				}
				if (GodotPlayer3D != null)
				{
					GodotPlayer3D.Autoplay = value;
				}
			}
		}

		public float volume
		{
			get => _volume;
			set
			{
				_volume = Mathf.Clamp01(value);
				double db = Mathf.LinearToDb(_volume);
				if (GodotPlayer2D != null)
				{
					GodotPlayer2D.VolumeDb = (float)db;
				}
				if (GodotPlayer3D != null)
				{
					GodotPlayer3D.VolumeDb = (float)db;
				}
			}
		}

		public float volumeDb
		{
			get => (float)Mathf.LinearToDb(_volume);
			set => volume = (float)Mathf.DbToLinear(value);
		}

		public float pitch
		{
			get => _pitch;
			set
			{
				_pitch = value;
				if (GodotPlayer2D != null)
				{
					GodotPlayer2D.PitchScale = value;
				}
				if (GodotPlayer3D != null)
				{
					GodotPlayer3D.PitchScale = value;
				}
			}
		}

		public bool mute
		{
			get => _mute;
			set
			{
				_mute = value;
				if (GodotPlayer2D != null)
				{
					GodotPlayer2D.StreamPaused = value;
				}
				if (GodotPlayer3D != null)
				{
					GodotPlayer3D.StreamPaused = value;
				}
			}
		}

		public float delay { get => _delay; set => _delay = Mathf.Max(0f, value); }
		public float panStereo { get => _panStereo; set => _panStereo = Mathf.Clamp(value, -1f, 1f); }
		public float panLevel { get => _spatialBlend; set => spatialBlend = value; }
		public float spatialBlend { get => _spatialBlend; set => _spatialBlend = Mathf.Clamp01(value); }
		public float reverbZoneMix { get => _reverbZoneMix; set => _reverbZoneMix = value; }
		public float dopplerLevel { get => _dopplerLevel; set => _dopplerLevel = value; }
		public float spread { get => _spread; set => _spread = value; }

		public float minDistance
		{
			get => _minDistance;
			set => _minDistance = value;
		}

		public float maxDistance
		{
			get => _maxDistance;
			set
			{
				_maxDistance = value;
				if (GodotPlayer3D != null)
				{
					GodotPlayer3D.MaxDistance = value;
				}
			}
		}

		public AudioRolloffMode rolloffMode { get => _rolloffMode; set => _rolloffMode = value; }
		public int priority { get => _priority; set => _priority = value; }
		public bool bypassEffects { get => _bypassEffects; set => _bypassEffects = value; }
		public bool bypassListenerEffects { get => _bypassListenerEffects; set => _bypassListenerEffects = value; }
		public bool bypassReverbZones { get => _bypassReverbZones; set => _bypassReverbZones = value; }
		public bool ignoreListenerPause { get => _ignoreListenerPause; set => _ignoreListenerPause = value; }
		public bool ignoreListenerVolume { get => _ignoreListenerVolume; set => _ignoreListenerVolume = value; }
		public AudioVelocityUpdateMode velocityUpdateMode { get; set; } = AudioVelocityUpdateMode.Auto;
		public bool isVirtual => false;
		public bool isPlaying => (GodotPlayer2D?.Playing ?? false) || (GodotPlayer3D?.Playing ?? false);
		public bool isPaused => (GodotPlayer2D?.StreamPaused ?? false) || (GodotPlayer3D?.StreamPaused ?? false);

		public float time
		{
			get
			{
				if (GodotPlayer2D != null) return GodotPlayer2D.GetPlaybackPosition();
				if (GodotPlayer3D != null) return GodotPlayer3D.GetPlaybackPosition();
				return 0f;
			}
			set
			{
				if (GodotPlayer2D != null && GodotPlayer2D.Playing) GodotPlayer2D.Seek(value);
				if (GodotPlayer3D != null && GodotPlayer3D.Playing) GodotPlayer3D.Seek(value);
			}
		}

		public int timeSamples
		{
			get => Mathf.RoundToInt(time * 44100f);
			set => time = value / 44100f;
		}

		public void Play()
		{
			Godot.AudioStreamPlayer player = EnsurePlayer2D();
			player.Play();
		}

		public void Play(ulong delay)
		{
			_delay = delay / 1000000f;
			Play();
		}

		public void PlayDelayed(float delay)
		{
			_delay = delay;
			if (delay <= 0f)
			{
				Play();
				return;
			}
			Godot.Node? host = gameObject?.godot;
			Godot.SceneTree? tree = host?.GetTree();
			if (tree == null)
			{
				Play();
				return;
			}
			tree.CreateTimer(delay).Timeout += () =>
			{
				if (GodotObject.IsInstanceValid(host)) Play();
			};
		}

		public void PlayScheduled(double time) => Play();
		public void SetScheduledEndTime(double time) { }
		public void SetScheduledStartTime(double time) { }

		public void Stop()
		{
			GodotPlayer2D?.Stop();
)UNITYSRC"
R"UNITYSRC(			GodotPlayer3D?.Stop();
		}

		public void Pause()
		{
			if (GodotPlayer2D != null) GodotPlayer2D.StreamPaused = true;
			if (GodotPlayer3D != null) GodotPlayer3D.StreamPaused = true;
		}

		public void UnPause()
		{
			if (GodotPlayer2D != null) GodotPlayer2D.StreamPaused = false;
			if (GodotPlayer3D != null) GodotPlayer3D.StreamPaused = false;
		}

		public void PlayOneShot(AudioClip? audioClip)
		{
			PlayOneShot(audioClip, 1f);
		}

		public void PlayOneShot(AudioClip? audioClip, float volumeScale)
		{
			Godot.AudioStream? stream = audioClip?.godotStream;
			if (stream == null)
			{
				return;
			}
			Godot.AudioStreamPlayer player = new Godot.AudioStreamPlayer();
			player.Stream = stream;
			player.VolumeDb = (float)Mathf.LinearToDb(Mathf.Clamp01(_volume * volumeScale));
			player.PitchScale = _pitch;
			player.Autoplay = true;
			Godot.Node? host = gameObject?.godot;
			if (host == null)
			{
				return;
			}
			host.AddChild(player);
			player.Finished += () => { if (GodotObject.IsInstanceValid(player)) player.QueueFree(); };
		}

		public void GetOutputData(float[] samples, int channel)
		{
			if (samples != null)
			{
				Array.Clear(samples, 0, samples.Length);
			}
		}

		public void GetSpectrumData(float[] samples, int channel, FFTWindow window)
		{
			if (samples != null)
			{
				Array.Clear(samples, 0, samples.Length);
			}
		}

		public static void PlayClipAtPoint(AudioClip clip, Vector3 position)
		{
			PlayClipAtPoint(clip, position, 1f);
		}

		public static void PlayClipAtPoint(AudioClip clip, Vector3 position, float volume)
		{
			Godot.SceneTree? tree = Godot.Engine.GetMainLoop() as Godot.SceneTree;
			Godot.Node? root = tree?.CurrentScene ?? tree?.Root;
			if (root == null || clip?.godotStream == null)
			{
				return;
			}
			Godot.AudioStreamPlayer3D player = new Godot.AudioStreamPlayer3D();
			player.Stream = clip.godotStream;
			player.VolumeDb = (float)Mathf.LinearToDb(volume);
			player.Position = Transform.ToGodotPosition(position);
			player.Autoplay = true;
			root.AddChild(player);
			player.Finished += () => { if (GodotObject.IsInstanceValid(player)) player.QueueFree(); };
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Resources/Font.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	public struct CharacterInfo
	{
		public int index;
		public float advance;
		public float bearing;
		public float glyphWidth;
		public float glyphHeight;
		public float size;
		public bool flipped;
		public FontStyle style;
		public int minX;
		public int maxX;
		public int minY;
		public int maxY;
	}

	public class Font : Object
	{
		public Font() { }

		public Font(string name)
		{
			this.name = name;
		}

		internal Godot.Font? godot;

		public Font(Godot.Font godotFont)
		{
			godot = godotFont;
			name = godotFont.ResourcePath;
		}

		public Material? material { get; set; }
		public string[] fontNames { get; set; } = new string[0];
		public bool dynamic { get; set; } = true;
		public bool lineHeight { get; set; } = true;
		public int fontSize { get; set; } = 16;
		public CharacterInfo[] characterInfo { get; set; } = new CharacterInfo[0];
		public Texture2D? texture { get; set; }

		public bool HasCharacter(char c) => true;

		public void RequestCharactersInTexture(string characters, int size = 0, FontStyle style = FontStyle.Normal) { }

		public bool GetCharacterInfo(char ch, out CharacterInfo info, int size = 0, FontStyle style = FontStyle.Normal)
		{
			info = new CharacterInfo { index = ch, advance = 8f, glyphWidth = 8f, glyphHeight = size > 0 ? size : fontSize };
			return true;
		}

		public static string[] GetOSInstalledFontNames() => Array.Empty<string>();
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Resources/GUIContent.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	public class GUIContent
	{
		public string text { get; set; } = "";
		public Texture2D? image { get; set; }
		public string tooltip { get; set; } = "";

		public GUIContent() { }

		public GUIContent(string text)
		{
			this.text = text ?? "";
		}

		public GUIContent(string text, Texture2D? image)
		{
			this.text = text ?? "";
			this.image = image;
		}

		public GUIContent(string text, string? tooltip)
		{
			this.text = text ?? "";
			this.tooltip = tooltip ?? "";
		}

		public GUIContent(GUIContent src)
		{
			if (src != null)
			{
				text = src.text;
				image = src.image;
				tooltip = src.tooltip;
			}
		}

		public GUIContent(Texture2D image)
		{
			this.image = image;
		}

		public GUIContent(Texture2D image, string? tooltip)
		{
			this.image = image;
			this.tooltip = tooltip ?? "";
		}

		public static GUIContent none => new GUIContent();
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Resources/GUISkin.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public class GUISkin
	{
		public GUIStyle box { get; set; } = new GUIStyle();
		public GUIStyle button { get; set; } = new GUIStyle();
		public GUIStyle label { get; set; } = new GUIStyle();
		public GUIStyle textField { get; set; } = new GUIStyle();
		public GUIStyle window { get; set; } = new GUIStyle();
		public GUIStyle horizontalSlider { get; set; } = new GUIStyle();
		public GUIStyle verticalSlider { get; set; } = new GUIStyle();
		public GUIStyle horizontalScrollbar { get; set; } = new GUIStyle();
		public GUIStyle verticalScrollbar { get; set; } = new GUIStyle();
		public GUIStyle toggle { get; set; } = new GUIStyle();
		public GUIStyle textArea { get; set; } = new GUIStyle();

		public GUISkin() { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Resources/GUIStyle.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	public class GUIStyleState
	{
		public Color textColor { get; set; } = new Color(0.5f, 0.5f, 0.5f, 1f);
		public Texture2D? background { get; set; }
	}

	public class GUIStyle
	{
		public Font? font { get; set; }
		public FontStyle fontStyle { get; set; } = FontStyle.Normal;
		public bool wordWrap { get; set; } = false;
		public TextAnchor alignment { get; set; } = TextAnchor.UpperLeft;
		public int fontSize { get; set; } = 0;
		public bool richText { get; set; } = true;
		public bool stretchWidth { get; set; } = false;
		public bool stretchHeight { get; set; } = false;
		public TextClipping clipping { get; set; } = TextClipping.Overflow;
		public float fixedWidth { get; set; } = 0f;
		public float fixedHeight { get; set; } = 0f;
		public RectOffset border { get; set; } = new RectOffset();
		public RectOffset margin { get; set; } = new RectOffset();
		public RectOffset padding { get; set; } = new RectOffset();
		public RectOffset overflow { get; set; } = new RectOffset();
		public GUIStyleState normal { get; set; } = new GUIStyleState();
		public GUIStyleState hover { get; set; } = new GUIStyleState();
		public GUIStyleState active { get; set; } = new GUIStyleState();
		public GUIStyleState focused { get; set; } = new GUIStyleState();
		public GUIStyleState onNormal { get; set; } = new GUIStyleState();
		public GUIStyleState onHover { get; set; } = new GUIStyleState();
		public GUIStyleState onActive { get; set; } = new GUIStyleState();
		public GUIContent? imagePosition { get; set; }
		public TextClipping textClipping { get => clipping; set => clipping = value; }

		public GUIStyle() { }

		public GUIStyle(GUIStyle original)
		{
			if (original != null)
			{
				font = original.font;
				fontStyle = original.fontStyle;
				wordWrap = original.wordWrap;
				alignment = original.alignment;
				fontSize = original.fontSize;
				richText = original.richText;
			}
		}

		public float CalcHeight(GUIContent content, float width)
		{
			return fontSize > 0 ? fontSize + 4f : 16f;
		}

		public Vector2 CalcSize(GUIContent content)
		{
			float height = fontSize > 0 ? fontSize + 4f : 16f;
			string text = content?.text ?? "";
			return new Vector2(text.Length * height * 0.5f, height);
		}
	}

	public enum TextClipping
	{
		Overflow = 0,
		Clip = 1
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Resources/Material.cs)UNITYPATH", R"UNITYSRC(using System.Collections.Generic;
using Godot;

namespace UnityEngine
{
	[System.Flags]
	public enum MaterialGlobalIlluminationFlags
	{
		None = 0,
		RealtimeEmissive = 1,
		BakedEmissive = 2,
		EmissiveIsBlack = 4,
		AnyEmissive = RealtimeEmissive | BakedEmissive
	}

	public class Material : Object
	{
		public Godot.ShaderMaterial? godot;
		private Shader? _shader;
		private Color _color = Color.white;
		private Texture2D? _mainTexture;
		private readonly Dictionary<string, Texture?> _textures = new Dictionary<string, Texture?>();

		// ---- Constructors ----
		public Material()
		{
			godot = new Godot.ShaderMaterial();
		}

		public Material(Shader? shader)
		{
			_shader = shader;
			godot = new Godot.ShaderMaterial();
			if (shader?.godot != null)
				godot.Shader = shader.godot;
		}

		public Material(Material source)
		{
			_shader = source._shader;
			_color = source._color;
			_mainTexture = source._mainTexture;
			godot = (Godot.ShaderMaterial?)source.godot?.Duplicate();
		}

		// ---- Shader ----
		public Shader? shader
		{
			get => _shader;
			set
			{
				_shader = value;
				if (godot != null && value?.godot != null)
					godot.Shader = value.godot;
			}
		}

		// ---- Color ----
		public Color color
		{
			get => _color;
			set
			{
				_color = value;
				godot?.SetShaderParameter("_Color", value.toGodot());
			}
		}

		// ---- Textures ----
		public Texture2D? mainTexture
		{
			get => _mainTexture;
			set
			{
				_mainTexture = value;
				_textures["_MainTex"] = value;
				if (value != null)
					godot?.SetShaderParameter("_MainTex", value.godotTex);
			}
		}

		public Vector2 mainTextureOffset { get; set; } = Vector2.zero;
		public Vector2 mainTextureScale  { get; set; } = Vector2.one;

		// ---- Shader parameters ----
		private static string ResolveName(int nameID) => Shader.NameFromID(nameID) ?? nameID.ToString();

		public void SetTexture(string name, Texture? tex)
		{
			if (string.IsNullOrEmpty(name))
			{
				return;
			}
			_textures[name] = tex;
			if (name == "_MainTex" && tex is Texture2D texture2D)
			{
				_mainTexture = texture2D;
			}
			if (tex != null)
				godot?.SetShaderParameter(name, tex.godotTex);
		}

		public void SetTexture(int nameID, Texture? tex) => SetTexture(ResolveName(nameID), tex);

		public Texture? GetTexture(string name)
		{
			if (string.IsNullOrEmpty(name))
			{
				return null;
			}
			if (_textures.TryGetValue(name, out Texture? texture))
			{
				return texture;
			}
			if (name == "_MainTex")
			{
				return _mainTexture;
			}
			Godot.Variant value = godot?.GetShaderParameter(name) ?? default;
			if (value.VariantType == Variant.Type.Object)
			{
				GodotObject? resource = value.AsGodotObject();
				if (resource is Godot.Texture2D godotTexture)
				{
					return new Texture2D(godotTexture);
				}
			}
			return null;
		}

		public Texture? GetTexture(int nameID) => GetTexture(ResolveName(nameID));

		public void SetTextureOffset(string name, Vector2 offset)
		{
			if (name == "_MainTex")
			{
				mainTextureOffset = offset;
			}
			Godot.Vector2 godotOffset = new Godot.Vector2(offset.x, offset.y);
			godot?.SetShaderParameter(name + "_offset", godotOffset);
			godot?.SetShaderParameter("uv1_offset", godotOffset);
		}

		public Vector2 GetTextureOffset(string name)
		{
			if (name == "_MainTex")
			{
				return mainTextureOffset;
			}
			Godot.Variant value = godot?.GetShaderParameter(name + "_offset") ?? default;
			if (value.VariantType == Godot.Variant.Type.Vector2)
			{
				Godot.Vector2 v = value.AsVector2();
				return new Vector2(v.X, v.Y);
			}
			return Vector2.zero;
		}

		public void SetTextureScale(string name, Vector2 scale)
		{
			if (name == "_MainTex")
			{
				mainTextureScale = scale;
			}
			godot?.SetShaderParameter(name + "_scale", new Godot.Vector2(scale.x, scale.y));
		}

		public Vector2 GetTextureScale(string name)
		{
			if (name == "_MainTex")
			{
				return mainTextureScale;
			}
			Godot.Variant value = godot?.GetShaderParameter(name + "_scale") ?? default;
			if (value.VariantType == Godot.Variant.Type.Vector2)
			{
				Godot.Vector2 v = value.AsVector2();
				return new Vector2(v.X, v.Y);
			}
			return Vector2.one;
		}

		public void SetOverrideTag(string tag, string val) { }
		public string GetTag(string tag, bool searchFallbacks = false, string defaultValue = "") => defaultValue;
		public void CopyPropertiesFromMaterial(Material mat)
		{
			if (mat == null)
			{
				return;
			}
			_shader = mat._shader;
			_color = mat._color;
			_mainTexture = mat._mainTexture;
			mainTextureOffset = mat.mainTextureOffset;
			mainTextureScale = mat.mainTextureScale;
			if (mat.godot != null)
			{
				godot = (Godot.ShaderMaterial?)mat.godot.Duplicate();
			}
		}
		public void SetPass(int pass) { }
		public bool SetPass2(int pass) => true;
		public bool HasProperty2(string name) => HasProperty(name);
		public int passCount => 1;
		public string[] shaderKeywords { get; set; } = new string[0];
		public bool doubleSidedGI { get; set; }
		public bool enableInstancing { get; set; }
		public MaterialGlobalIlluminationFlags globalIlluminationFlags { get; set; } = MaterialGlobalIlluminationFlags.None;

		public void SetFloat(string name, float value)
			=> godot?.SetShaderParameter(name, value);

		public void SetFloat(int nameID, float value) => SetFloat(ResolveName(nameID), value);

		public void SetInt(string name, int value)
			=> godot?.SetShaderParameter(name, value);

		public void SetInt(int nameID, int value) => SetInt(ResolveName(nameID), value);
		public void SetInteger(string name, int value) => SetInt(name, value);
		public void SetInteger(int nameID, int value) => SetInt(ResolveName(nameID), value);

		public void SetColor(string name, Color value)
			=> godot?.SetShaderParameter(name, value.toGodot());

		public void SetColor(int nameID, Color value) => SetColor(ResolveName(nameID), value);

		public void SetVector(string name, Vector4 value)
			=> godot?.SetShaderParameter(name, value.toGodot());

		public void SetVector(int nameID, Vector4 value) => SetVector(ResolveName(nameID), value);
		public void SetVector(string name, Vector3 value)
			=> godot?.SetShaderParameter(name, (Godot.Vector3)value);
		public void SetVector(int nameID, Vector3 value) => SetVector(ResolveName(nameID), value);

		public void SetMatrix(string name, Matrix4x4 value)
		{
			// Not directly supported; log warning
			Debug.LogWarning($"Material.SetMatrix(\"{name}\"): not implemented.");
		}

		public float GetFloat(string name)
		{
			var v = godot?.GetShaderParameter(name);
			return v.HasValue && v.Value.VariantType == Variant.Type.Float ? v.Value.AsSingle() : 0f;
		}

		public float GetFloat(int nameID) => GetFloat(ResolveName(nameID));
		public int GetInt(string name) => Mathf.RoundToInt(GetFloat(name));
		public int GetInt(int nameID) => Mathf.RoundToInt(GetFloat(nameID));
		public int GetInteger(string name) => GetInt(name);
		public int GetInteger(int nameID) => GetInt(nameID);

		public Color GetColor(string name)
		{
			var v = godot?.GetShaderParameter(name);
			if (v.HasValue && v.Value.VariantType == Variant.Type.Color)
			{
				var c = v.Value.AsColor();
				return new Color(c.R, c.G, c.B, c.A);
			}
			if (_color != null && (name == "_Color" || name == "_BaseColor"))
			{
				return _color;
			}
			return Color.black;
		}

		public Color GetColor(int nameID) => GetColor(ResolveName(nameID));

		public bool HasProperty(string name) => true; // Can't easily query Godot shader params
		public bool HasProperty(int nameID) => HasProperty(ResolveName(nameID));

		public void EnableKeyword(string keyword) { }
		public void DisableKeyword(string keyword) { }
		public bool IsKeywordEnabled(string keyword) => false;

		public int renderQueue { get; set; } = 2000;
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Resources/MovieTexture.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public class MovieTexture
	{
	}
})UNITYSRC" },
	{ R"UNITYPATH(Resources/PhysicsMaterial2D.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public class PhysicsMaterial2D : Object
	{
		public float friction { get; set; } = 0.4f;
		public float bounciness { get; set; } = 0f;

		public PhysicsMaterial2D() { }

		public PhysicsMaterial2D(string name)
		{
			this.name = name;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Resources/RenderTexture.cs)UNITYPATH", R"UNITYSRC(using Godot;
using UnityEngine.Rendering;

namespace UnityEngine
{
	public enum RenderTextureFormat
	{
		ARGB32 = 0,
		Depth = 1,
		ARGBHalf = 2,
		Shadowmap = 3,
		RGB565 = 4,
		ARGB4444 = 5,
		ARGB1555 = 6,
		Default = 7,
		ARGB2101010 = 8,
		DefaultHDR = 9,
		ARGB64 = 10,
		ARGBFloat = 11,
		RGFloat = 12,
		RGHalf = 13,
		RFloat = 14,
		RHalf = 15,
		R8 = 16,
		ARGBInt = 17,
		RGInt = 18,
		RInt = 19,
		BGRA32 = 20,
		RGB111110Float = 22,
		RG32 = 23,
		RGBAUShort = 24,
		RG16 = 25,
		BGRA10101010_XR = 26,
		BGR101010_XR = 27,
		R16 = 28
	}

	public enum RenderTextureReadWrite
	{
		Default = 0,
		Linear = 1,
		sRGB = 2
	}

	public struct RenderTextureDescriptor
	{
		public int width;
		public int height;
		public int msaaSamples;
		public int volumeDepth;
		public int mipCount;
		public RenderTextureFormat colorFormat;
		public int depthBufferBits;
		public bool sRGB;
		public bool useMipMap;
		public bool autoGenerateMips;
		public bool enableRandomWrite;
		public bool bindMS;
		public TextureDimension dimension;
		public GraphicsFormat graphicsFormat;
		public bool useDynamicScale;

		public RenderTextureDescriptor(int width, int height)
			: this(width, height, RenderTextureFormat.Default, 24) { }

		public RenderTextureDescriptor(int width, int height, RenderTextureFormat colorFormat, int depthBufferBits = 24)
		{
			this.width = width;
			this.height = height;
			this.colorFormat = colorFormat;
			this.depthBufferBits = depthBufferBits;
			msaaSamples = 1;
			volumeDepth = 1;
			mipCount = 1;
			dimension = TextureDimension.Tex2D;
			sRGB = true;
			useMipMap = false;
			autoGenerateMips = true;
			enableRandomWrite = false;
			bindMS = false;
			useDynamicScale = false;
			graphicsFormat = GraphicsFormat.R8G8B8A8_SRGB;
		}
	}

	/// <summary>
	/// Off-screen render target wrapper. Godot scripts rarely need to drive
	/// OnRenderImage directly, so this class models the Unity render-target
	/// lifecycle (temporary pooling, descriptors and texture properties) and
	/// exposes a placeholder Godot texture for material bindings.
	/// </summary>
	public class RenderTexture : Texture
	{
		private static int _nextTemporaryId = 1;
		private static readonly System.Collections.Generic.Dictionary<int, RenderTexture> _temporaries = new();

		private int _width;
		private int _height;
		private Godot.Texture2D? _texture;

		public int depth { get; set; } = 24;
		public int antiAliasing { get; set; } = 1;
		public RenderTextureFormat format { get; set; } = RenderTextureFormat.Default;
		public bool useMipMap { get; set; } = false;
		public bool autoGenerateMips { get; set; } = true;
		public bool enableRandomWrite { get; set; } = false;
		public bool bindTextureMS { get; set; } = false;
		public bool useDynamicScale { get; set; } = false;
		public bool sRGB { get; set; } = true;
		public string name { get; set; } = "";
		public TextureDimension dimension { get; set; } = TextureDimension.Tex2D;
		public GraphicsFormat graphicsFormat { get; set; } = GraphicsFormat.R8G8B8A8_SRGB;
		public int volumeDepth { get; set; } = 1;
		public bool IsCreated() => _texture != null;

		public static RenderTexture? active { get; set; }

		public override int width => _width;
		public override int height => _height;
		public override Godot.Texture2D? godotTex => _texture;

		public RenderTextureDescriptor descriptor => new RenderTextureDescriptor(_width, _height, format, depth);

		public RenderTexture() : this(256, 256, 24) { }

		public RenderTexture(int width, int height, int depth)
			: this(width, height, depth, RenderTextureFormat.Default) { }

		public RenderTexture(int width, int height, int depth, RenderTextureFormat format)
		{
			_width = width > 0 ? width : 1;
			_height = height > 0 ? height : 1;
			this.depth = depth;
			this.format = format;
		}

		public RenderTexture(int width, int height, int depth, RenderTextureFormat format, RenderTextureReadWrite readWrite)
			: this(width, height, depth, format)
		{
			sRGB = readWrite != RenderTextureReadWrite.Linear;
		}

		public RenderTexture(RenderTextureDescriptor desc)
		{
			_width = desc.width > 0 ? desc.width : 1;
			_height = desc.height > 0 ? desc.height : 1;
			depth = desc.depthBufferBits;
			format = desc.colorFormat;
			antiAliasing = desc.msaaSamples;
			useMipMap = desc.useMipMap;
			autoGenerateMips = desc.autoGenerateMips;
			enableRandomWrite = desc.enableRandomWrite;
			sRGB = desc.sRGB;
			dimension = desc.dimension;
			graphicsFormat = desc.graphicsFormat;
			volumeDepth = desc.volumeDepth;
		}

		public RenderTexture(RenderTexture textureToCopy)
			: this(textureToCopy != null ? textureToCopy.width : 1, textureToCopy != null ? textureToCopy.height : 1, textureToCopy?.depth ?? 24, textureToCopy?.format ?? RenderTextureFormat.Default) { }

		public bool Create()
		{
			if (_texture == null)
			{
				Image image = Image.CreateEmpty(1, 1, false, Image.Format.Rgba8);
				_texture = ImageTexture.CreateFromImage(image);
			}
			return true;
		}

		public void Release()
		{
			_texture = null;
		}

		internal void SetSourceTexture(Godot.Texture2D? texture)
		{
			_texture = texture;
		}

		public void DiscardContents() { }

		public void GenerateMips() { }

		public static RenderTexture GetTemporary(RenderTextureDescriptor desc)
		{
			RenderTexture rt = new RenderTexture(desc);
			rt.Create();
			_temporaries[_nextTemporaryId++] = rt;
			return rt;
		}

		public static RenderTexture GetTemporary(int width, int height, int depthBuffer = 0, RenderTextureFormat format = RenderTextureFormat.Default, RenderTextureReadWrite readWrite = RenderTextureReadWrite.Default, int antiAliasing = 1, bool enableRandomWrite = false, bool useMipMap = false, bool autoGenerateMips = true)
		{
			RenderTexture rt = new RenderTexture(width, height, depthBuffer, format, readWrite)
			{
				antiAliasing = antiAliasing,
				enableRandomWrite = enableRandomWrite,
				useMipMap = useMipMap,
				autoGenerateMips = autoGenerateMips
			};
			rt.Create();
			_temporaries[_nextTemporaryId++] = rt;
			return rt;
		}

		public static void ReleaseTemporary(RenderTexture temp)
		{
			if (temp == null)
			{
				return;
			}
			foreach (System.Collections.Generic.KeyValuePair<int, RenderTexture> entry in _temporaries)
			{
				if (ReferenceEquals(entry.Value, temp))
				{
					_temporaries.Remove(entry.Key);
					break;
				}
			}
			temp.Release();
		}

		public static void SetGlobalShaderProperty(string propertyName) { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Resources/Resources.cs)UNITYPATH", R"UNITYSRC(using Godot;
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
)UNITYSRC"
R"UNITYSRC(			Debug.LogWarning($"Resources.Load(\"{path}\", typeof({systemTypeInstance.Name})): type not supported.");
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
)UNITYSRC" },
	{ R"UNITYPATH(Resources/Shader.cs)UNITYPATH", R"UNITYSRC(using System.Collections.Generic;

namespace UnityEngine
{
	/// <summary>
	/// Wraps a Godot shader resource.
	/// </summary>
	public class Shader : Object
	{
		public Godot.Shader? godot;

		private static readonly Dictionary<string, Shader> _builtin = new();
		private static readonly Dictionary<int, string> _propertyNames = new();

		public bool isSupported => true;

		public static void EnableKeyword(string keyword) { }
		public static void DisableKeyword(string keyword) { }
		public static bool IsKeywordEnabled(string keyword) => false;

		public static int PropertyToID(string name)
		{
			if (string.IsNullOrEmpty(name))
			{
				return 0;
			}
			unchecked
			{
				int hash = 23;
				foreach (char c in name)
				{
					hash = hash * 31 + c;
				}
				_propertyNames[hash] = name;
				return hash;
			}
		}

		public static string? NameFromID(int nameID)
		{
			return _propertyNames.TryGetValue(nameID, out string? name) ? name : null;
		}

		public static void SetGlobalFloat(string name, float value) { }
		public static void SetGlobalFloat(int nameID, float value) { }
		public static void SetGlobalInt(string name, int value) { }
		public static void SetGlobalInt(int nameID, int value) { }
		public static void SetGlobalColor(string name, Color value) { }
		public static void SetGlobalColor(int nameID, Color value) { }
		public static void SetGlobalVector(string name, Vector4 value) { }
		public static void SetGlobalVector(int nameID, Vector4 value) { }
		public static void SetGlobalTexture(string name, Texture value) { }
		public static void SetGlobalTexture(int nameID, Texture value) { }

		private const string BuiltinShaderCode = @"
shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_back, diffuse_burley, specular_schlick_ggx;
uniform vec4 _Color : source_color = vec4(1.0, 1.0, 1.0, 1.0);
uniform sampler2D _MainTex : source_color, filter_linear_mipmap, repeat_enable, hint_default_white;
uniform vec4 _EmissionColor : source_color = vec4(0.0, 0.0, 0.0, 1.0);
uniform float _EmissionStrength = 0.0;
uniform float _Metallic = 0.0;
uniform float _Glossiness = 0.5;
uniform float _Mode = 0.0;
uniform float _SrcBlend = 1.0;
uniform float _DstBlend = 0.0;
uniform float _ZWrite = 1.0;
uniform float _Cutoff = 0.5;
void fragment() {
	vec4 tex = texture(_MainTex, UV);
	ALBEDO = tex.rgb * _Color.rgb;
	ALPHA = tex.a * _Color.a;
	METALLIC = _Metallic;
	ROUGHNESS = 1.0 - _Glossiness;
	EMISSION = _EmissionColor.rgb * _EmissionStrength;
}
";

		public static Shader Find(string name)
		{
			if (string.IsNullOrEmpty(name))
			{
				return null;
			}
			if (_builtin.TryGetValue(name, out Shader? cached))
			{
				return cached;
			}
			Godot.Shader godotShader = new Godot.Shader { Code = BuiltinShaderCode };
			Shader shader = new Shader { godot = godotShader, name = name };
			_builtin[name] = shader;
			return shader;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Resources/Sprite.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	public class Sprite : Object
	{
		public Texture2D? texture { get; set; }
		public Rect rect { get; set; }
		public Vector2 pivot { get; set; } = new Vector2(0.5f, 0.5f);
		public float pixelsPerUnit { get; set; } = 100f;
		public Bounds bounds => new Bounds(Vector3.zero, Vector3.one);
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Resources/TextAsset.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	/// <summary>
	/// Represents a text file asset. Used by Resources.Load.
	/// </summary>
	public class TextAsset : Object
	{
		private readonly string _text;
		private readonly byte[] _bytes;

		public TextAsset() { _text = ""; _bytes = System.Array.Empty<byte>(); }
		public TextAsset(string text) { _text = text ?? ""; _bytes = System.Text.Encoding.UTF8.GetBytes(_text); }

		public string text => _text;
		public byte[] bytes => _bytes;

		public override string ToString() => _text;
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Resources/Texture.cs)UNITYPATH", R"UNITYSRC(using Godot;
using System;

namespace UnityEngine
{
	public class Texture : Object
	{
		public virtual int width  => 0;
		public virtual int height => 0;

		public FilterMode filterMode { get; set; } = FilterMode.Bilinear;
		public TextureWrapMode wrapMode { get; set; } = TextureWrapMode.Repeat;
		public int anisoLevel { get; set; } = 1;

		public virtual Godot.Texture2D? godotTex => null;

		public static AnisotropicFiltering anisotropicFiltering { get; set; } = AnisotropicFiltering.Enable;
		public static int masterTextureLimit { get; set; } = 0;
	}
}

namespace UnityEngine
{
	public class PhysicMaterial : Object
	{
		public float dynamicFriction { get; set; } = 0.6f;
		public float staticFriction { get; set; } = 0.6f;
		public float bounciness { get; set; } = 0f;
		public PhysicMaterialCombine frictionCombine { get; set; } = PhysicMaterialCombine.Average;
		public PhysicMaterialCombine bounceCombine { get; set; } = PhysicMaterialCombine.Average;

		public PhysicMaterial() { }

		public PhysicMaterial(string name)
		{
			this.name = name;
		}
	}

	public enum PhysicMaterialCombine
	{
		Average = 0,
		Multiply = 1,
		Minimum = 2,
		Maximum = 3
	}
}

namespace UnityEngine
{
	/// <summary>
	/// Volume texture compatibility type. Converted scripts can construct and
	/// fill Texture3D data (for example procedural noise masks); the data is
	/// retained in managed memory and exposed to Godot through GetPixels32.
	/// </summary>
	public class Texture3D : Texture
	{
		private int _width;
		private int _height;
		private int _depth;
		private Color32[]? _pixels;

		public override int width => _width;
		public override int height => _height;
		public int depth => _depth;
		public TextureFormat format { get; private set; } = TextureFormat.RGBA32;
		public bool isReadable => true;
		public int mipmapCount => 1;

		public Texture3D(int width, int height, int depth, TextureFormat textureFormat, bool mipChain)
		{
			_width = Math.Max(1, width);
			_height = Math.Max(1, height);
			_depth = Math.Max(1, depth);
			format = textureFormat;
			_pixels = new Color32[_width * _height * _depth];
		}

		public void SetPixels32(Color32[] colors, int miplevel = 0)
		{
			if (colors == null)
			{
				return;
			}
			_pixels = (Color32[])colors.Clone();
		}

		public Color32[] GetPixels32(int miplevel = 0)
		{
			return _pixels != null ? (Color32[])_pixels.Clone() : Array.Empty<Color32>();
		}

		public void SetPixels(Color[] colors, int miplevel = 0)
		{
			if (colors == null)
			{
				return;
			}
			var converted = new Color32[colors.Length];
			for (int i = 0; i < colors.Length; i++)
			{
				converted[i] = colors[i];
			}
			_pixels = converted;
		}

		public void Apply(bool updateMipmaps = true, bool makeNoLongerReadable = false)
		{
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Resources/Texture2D.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections.Generic;
using Godot;
using Unity.Collections;

namespace UnityEngine
{
	public class Texture2D : Texture
	{
		/// <summary>EXR output flags (used by ImageConversion).</summary>
		[Flags]
		public enum EXRFlags
		{
			None = 0,
			OutputAsFloat = 1,
			CompressZIP = 2,
			CompressRLE = 4,
			CompressPIZ = 8
		}

		private Godot.Texture2D? _tex;

		public override int width  => _tex?.GetWidth()  ?? _width;
		public override int height => _tex?.GetHeight() ?? _height;
		private int _width;
		private int _height;

		public override Godot.Texture2D? godotTex => _tex;

		// Internal Godot texture for material usage
		public Godot.Texture2D? godot
		{
			get => _tex;
			set => _tex = value;
		}

		public TextureFormat format { get; private set; } = TextureFormat.RGBA32;
		public bool alphaIsTransparency { get; set; } = true;
		public int mipmapCount => 1;
		public bool isReadable { get; private set; } = true;

		// ---- Constructors ----
		public Texture2D() : this(1, 1) { }

		public Texture2D(int width, int height, TextureFormat format = TextureFormat.RGBA32, bool mipmap = false, bool linear = false)
		{
			_width = width;
			_height = height;
			this.format = format;
			var img = Image.Create(width, height, mipmap, Image.Format.Rgba8);
			_tex = ImageTexture.CreateFromImage(img);
		}

		internal Texture2D(Godot.Texture2D godotTexture)
		{
			_tex = godotTexture;
		}

		internal Texture2D(byte[] data)
		{
			LoadRawTextureData(data);
		}

		// ---- Static helpers ----
		public static Texture2D? whiteTexture
		{
			get
			{
				var t = new Texture2D(4, 4, TextureFormat.RGBA32);
				t.SetPixels(new Color[] { Color.white, Color.white, Color.white, Color.white });
				t.Apply();
				return t;
			}
		}

		public static Texture2D? blackTexture
		{
			get
			{
				var t = new Texture2D(4, 4, TextureFormat.RGBA32);
				t.SetPixels(new Color[] { Color.black, Color.black, Color.black, Color.black });
				t.Apply();
				return t;
			}
		}

		// ---- Pixel operations ----
		private Color[]? _pixelData;

		public void SetPixel(int x, int y, Color color)
		{
			EnsurePixelData();
			int idx = y * _width + x;
			if (idx >= 0 && idx < _pixelData!.Length)
				_pixelData[idx] = color;
		}

		public Color GetPixel(int x, int y)
		{
			EnsurePixelData();
			int idx = y * _width + x;
			if (idx >= 0 && idx < _pixelData!.Length)
				return _pixelData[idx];
			return Color.black;
		}

		public Color GetPixelBilinear(float u, float v)
		{
			int x = Mathf.FloorToInt(u * (_width - 1));
			int y = Mathf.FloorToInt(v * (_height - 1));
			return GetPixel(x, y);
		}

		public Color[] GetPixels(int miplevel = 0)
		{
			EnsurePixelData();
			return _pixelData ?? Array.Empty<Color>();
		}

		public Color[] GetPixels(int x, int y, int blockWidth, int blockHeight, int miplevel = 0)
		{
			EnsurePixelData();
			var result = new Color[blockWidth * blockHeight];
			for (int j = 0; j < blockHeight; j++)
				for (int i = 0; i < blockWidth; i++)
					result[j * blockWidth + i] = GetPixel(x + i, y + j);
			return result;
		}

		public void SetPixels(Color[] colors, int miplevel = 0)
		{
			EnsurePixelData();
			int count = Math.Min(colors.Length, _pixelData!.Length);
			Array.Copy(colors, _pixelData, count);
		}

		public void SetPixels(int x, int y, int blockWidth, int blockHeight, Color[] colors, int miplevel = 0)
		{
			for (int j = 0; j < blockHeight; j++)
				for (int i = 0; i < blockWidth; i++)
				{
					int idx = j * blockWidth + i;
					if (idx < colors.Length)
						SetPixel(x + i, y + j, colors[idx]);
				}
		}

		public void SetPixels32(Color32[] colors, int miplevel = 0)
		{
			if (colors == null)
			{
				return;
			}
			EnsurePixelData();
			int count = Math.Min(colors.Length, _pixelData!.Length);
			for (int i = 0; i < count; i++)
			{
				_pixelData[i] = colors[i];
			}
		}

		public void SetPixels32(int x, int y, int blockWidth, int blockHeight, Color32[] colors, int miplevel = 0)
		{
			if (colors == null)
			{
				return;
			}
			EnsurePixelData();
			for (int j = 0; j < blockHeight; j++)
			{
				for (int i = 0; i < blockWidth; i++)
				{
					int idx = j * blockWidth + i;
					if (idx >= colors.Length)
					{
						continue;
					}
					int px = x + i;
					int py = y + j;
					if (px >= 0 && px < _width && py >= 0 && py < _height)
					{
						_pixelData![py * _width + px] = colors[idx];
					}
				}
			}
		}

		public Color32[] GetPixels32(int miplevel = 0)
		{
			Color[] pixels = GetPixels(miplevel);
			Color32[] result = new Color32[pixels.Length];
			for (int i = 0; i < pixels.Length; i++)
			{
				result[i] = pixels[i];
			}
			return result;
		}

		public void GetPixels32(Color32[] colors)
		{
			if (colors == null)
			{
				return;
			}
			Color32[] all = GetPixels32();
			Array.Copy(all, colors, Math.Min(all.Length, colors.Length));
		}

		public void ReadPixels(Rect source, int destX, int destY)
		{
			ReadPixels(source, destX, destY, true);
		}

		public void ReadPixels(Rect source, int destX, int destY, bool recalculateMipMaps)
		{
			EnsurePixelData();
			int sx = Mathf.RoundToInt(source.x);
			int sy = Mathf.RoundToInt(source.y);
			int sw = Mathf.Max(0, Mathf.RoundToInt(source.width));
			int sh = Mathf.Max(0, Mathf.RoundToInt(source.height));

			int sourceW = _width;
			int sourceH = _height;
			Color[]? sourcePixels = null;
			RenderTexture? active = RenderTexture.active;
			if (active?.godotTex != null)
			{
				try
				{
					Godot.Image? image = active.godotTex.GetImage();
					if (image != null)
					{
						int iw = image.GetWidth();
						int ih = image.GetHeight();
						sourcePixels = new Color[iw * ih];
						for (int y = 0; y < ih; y++)
						{
							for (int x = 0; x < iw; x++)
							{
								Godot.Color c = image.GetPixel(x, y);
								sourcePixels[y * iw + x] = new Color(c.R, c.G, c.B, c.A);
							}
						}
						sourceW = iw;
						sourceH = ih;
					}
				}
				catch
				{
					sourcePixels = null;
				}
			}
			if (sourcePixels == null)
			{
				sourcePixels = _pixelData;
			}
			if (sourcePixels == null)
			{
				return;
			}
			for (int j = 0; j < sh; j++)
			{
				for (int i = 0; i < sw; i++)
				{
					int srcX = sx + i;
					int srcY = sourceH - 1 - (sy + j);
					int dstX = destX + i;
					int dstY = destY + j;
					if (srcX < 0 || srcX >= sourceW || srcY < 0 || srcY >= sourceH)
					{
						continue;
					}
					if (dstX < 0 || dstX >= _width || dstY < 0 || dstY >= _height)
					{
						continue;
					}
					_pixelData![dstY * _width + dstX] = sourcePixels[srcY * sourceW + srcX];
				}
			}
		}

		public void Apply(bool updateMipmaps = true, bool makeNoLongerReadable = false)
		{
			if (_pixelData == null) return;
			var bytes = new byte[_pixelData.Length * 4];
			for (int i = 0; i < _pixelData.Length; i++)
			{
				bytes[i * 4]     = (byte)Mathf.RoundToInt(_pixelData[i].r * 255);
				bytes[i * 4 + 1] = (byte)Mathf.RoundToInt(_pixelData[i].g * 255);
				bytes[i * 4 + 2] = (byte)Mathf.RoundToInt(_pixelData[i].b * 255);
				bytes[i * 4 + 3] = (byte)Mathf.RoundToInt(_pixelData[i].a * 255);
			}
			var img = Image.CreateFromData(_width, _height, false, Image.Format.Rgba8, bytes);
			_tex = ImageTexture.CreateFromImage(img);
			if (makeNoLongerReadable) isReadable = false;
		}

		public void LoadRawTextureData(byte[] data)
		{
			try
			{
				var img = new Image();
				var err = img.LoadJpgFromBuffer(data);
				if (err != Error.Ok)
					err = img.LoadPngFromBuffer(data);
				if (err == Error.Ok)
				{
					_width  = img.GetWidth();
					_height = img.GetHeight();
					var tex = ImageTexture.CreateFromImage(img);
					_tex = tex;
				}
				else
				{
					Debug.LogWarning("Texture2D.LoadRawTextureData: failed to load image data.");
				}
			}
			catch (Exception e)
			{
				Debug.LogError($"Texture2D.LoadRawTextureData error: {e.Message}");
			}
		}

		public byte[] GetRawTextureData()
		{
			if (_tex is ImageTexture it)
			{
				var img = it.GetImage();
				if (img != null)
)UNITYSRC"
R"UNITYSRC(					return img.GetData();
			}
			return Array.Empty<byte>();
		}

		public NativeArray<T> GetRawTextureData<T>() where T : struct
		{
			int bytesPerElement = Math.Max(1, System.Runtime.InteropServices.Marshal.SizeOf<T>());
			int elementCount = Math.Max(1, (_width * _height * 4) / bytesPerElement);
			return new NativeArray<T>(elementCount, Allocator.Persistent);
		}

		public bool Resize(int width, int height, TextureFormat format = TextureFormat.RGBA32, bool hasMipMap = false)
		{
			_width = width;
			_height = height;
			this.format = format;
			_pixelData = null;
			var img = Image.Create(width, height, hasMipMap, Image.Format.Rgba8);
			_tex = ImageTexture.CreateFromImage(img);
			return true;
		}

		private void EnsurePixelData()
		{
			if (_pixelData == null)
				_pixelData = new Color[_width * _height];
		}

		// ---- Implicit conversions ----
		public static implicit operator Godot.Texture2D?(Texture2D? t) => t?._tex;

		public static implicit operator Texture2D?(Godot.Texture2D? t)
			=> t == null ? null : new Texture2D(t);

		public static bool GenerateAtlas(Vector2[] sizes, int padding, int atlasSize, List<Rect> results)
		{
			if (sizes == null) throw new ArgumentException("sizes cannot be null");
			if (results == null) throw new ArgumentException("results cannot be null");
			results.Clear();
			return sizes.Length == 0;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(SceneManagement/Scene.cs)UNITYPATH", R"UNITYSRC(using System;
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
)UNITYSRC" },
	{ R"UNITYPATH(SceneManagement/SceneManager.cs)UNITYPATH", R"UNITYSRC(using System;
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
)UNITYSRC" },
	{ R"UNITYPATH(Screen/Resolution.cs)UNITYPATH", R"UNITYSRC(using System;
namespace UnityEngine
{
	public class Resolution
	{
		public int width;
		public int height;
	}
})UNITYSRC" },
	{ R"UNITYPATH(Screen/Screen.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	public static class Screen
	{
		public static int width
		{
			get
			{
				var vp = UnityEngineAutoLoad.Instance?.GetViewport();
				return vp != null ? (int)vp.GetVisibleRect().Size.X : 1920;
			}
		}

		public static int height
		{
			get
			{
				var vp = UnityEngineAutoLoad.Instance?.GetViewport();
				return vp != null ? (int)vp.GetVisibleRect().Size.Y : 1080;
			}
		}

		public static bool fullScreen
		{
			get => DisplayServer.WindowGetMode() == DisplayServer.WindowMode.Fullscreen;
			set => DisplayServer.WindowSetMode(value ? DisplayServer.WindowMode.Fullscreen : DisplayServer.WindowMode.Windowed);
		}

		public static FullScreenMode fullScreenMode
		{
			get
			{
				DisplayServer.WindowMode mode = DisplayServer.WindowGetMode();
				if (mode == DisplayServer.WindowMode.Fullscreen)
				{
					return FullScreenMode.FullScreenWindow;
				}
				if (mode == DisplayServer.WindowMode.Maximized)
				{
					return FullScreenMode.MaximizedWindow;
				}
				return FullScreenMode.Windowed;
			}
			set
			{
				switch (value)
				{
					case FullScreenMode.ExclusiveFullScreen:
					case FullScreenMode.FullScreenWindow:
						DisplayServer.WindowSetMode(DisplayServer.WindowMode.Fullscreen);
						break;
					case FullScreenMode.MaximizedWindow:
						DisplayServer.WindowSetMode(DisplayServer.WindowMode.Maximized);
						break;
					default:
						DisplayServer.WindowSetMode(DisplayServer.WindowMode.Windowed);
						break;
				}
			}
		}

		public static Resolution currentResolution
		{
			get => new Resolution { width = width, height = height };
		}

		public static float dpi => DisplayServer.ScreenGetDpi();

		public static ScreenOrientation orientation { get; set; } = ScreenOrientation.AutoRotation;

		public static void SetResolution(int width, int height, bool fullScreen)
		{
			DisplayServer.WindowSetSize(new Vector2I(width, height));
			if (fullScreen)
				DisplayServer.WindowSetMode(DisplayServer.WindowMode.Fullscreen);
			else
				DisplayServer.WindowSetMode(DisplayServer.WindowMode.Windowed);
		}

		public static void SetResolution(int width, int height, FullScreenMode preferredFullscreenMode, int preferredRefreshRate = 0)
		{
			DisplayServer.WindowSetSize(new Vector2I(width, height));
			fullScreenMode = preferredFullscreenMode;
		}
	}

	public enum FullScreenMode
	{
		ExclusiveFullScreen = 0,
		FullScreenWindow = 1,
		MaximizedWindow = 2,
		Windowed = 3
	}

	public enum ScreenOrientation
	{
		Portrait = 1,
		PortraitUpsideDown = 2,
		LandscapeLeft = 3,
		LandscapeRight = 4,
		AutoRotation = 5
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(TMPro/TMPro.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Events;
using UnityEngine.TextCore;
using UnityEngine.TextCore.LowLevel;
using UnityEngine.UI;

namespace TMPro
{
	public enum AtlasPopulationMode
	{
		Static = 0,
		Dynamic = 1,
		DynamicOS = 2
	}

	public enum OTL_FeatureTag
	{
		kern = 0,
		liga = 1,
		clig = 2,
		calt = 3,
		frac = 4,
		numr = 5,
		dnom = 6,
		sups = 7,
		subs = 8,
		smcp = 9,
		c2sc = 10,
		onum = 11,
		lnum = 12,
		pnum = 13,
		tnum = 14
	}

	public enum TextAlignmentOptions
	{
		TopLeft = 257,
		Top = 258,
		TopRight = 260,
		TopJustified = 264,
		TopFlush = 272,
		TopGeoAligned = 288,
		Left = 513,
		Center = 514,
		Right = 516,
		Justified = 520,
		Flush = 528,
		CenterGeoAligned = 544,
		BottomLeft = 1025,
		Bottom = 1026,
		BottomRight = 1028,
		BottomJustified = 1032,
		BottomFlush = 1040,
		BottomGeoAligned = 1056,
		BaselineLeft = 2049,
		Baseline = 2050,
		BaselineRight = 2052,
		BaselineJustified = 2056,
		BaselineFlush = 2064,
		BaselineGeoAligned = 2080,
		MidlineLeft = 4097,
		Midline = 4098,
		MidlineRight = 4100,
		MidlineJustified = 4104,
		MidlineFlush = 4112,
		MidlineGeoAligned = 4128,
		CaplineLeft = 8193,
		Capline = 8194,
		CaplineRight = 8196,
		CaplineJustified = 8200,
		CaplineFlush = 8208,
		CaplineGeoAligned = 8224
	}

	[Flags]
	public enum FontStyles
	{
		Normal = 0,
		Bold = 1,
		Italic = 2,
		Underline = 4,
		LowerCase = 8,
		UpperCase = 16,
		SmallCaps = 32,
		Strikethrough = 64,
		Superscript = 128,
		Subscript = 256,
		Highlight = 512,
		SuperscriptAndSubscript = 384
	}

	public enum TextOverflowModes
	{
		Overflow = 0,
		Ellipsis = 1,
		Masking = 2,
		Truncate = 3,
		ScrollRect = 4,
		Page = 5,
		Linked = 6
	}

	public enum TextWrappingModes
	{
		NoWrap = 0,
		Normal = 1,
		PreserveWhitespace = 2,
		PreserveWhitespaceNoWrap = 3
	}

	public enum TextureMappingOptions
	{
		Character = 0,
		Line = 1,
		Paragraph = 2,
		MatchAspect = 3
	}

	public enum HorizontalAlignmentOptions
	{
		Left = 0,
		Center = 1,
		Right = 2,
		Justified = 3,
		Flush = 4,
		Geometry = 5
	}

	public enum VerticalAlignmentOptions
	{
		Top = 0,
		Middle = 1,
		Bottom = 2,
		Baseline = 3,
		Geometry = 4,
		Capline = 5
	}

	public enum VertexSortingOrder
	{
		Normal = 0,
		Reverse = 1
	}

	public enum TextRenderFlags
	{
		DontRender = 0,
		Render = 1
	}

	public class TMP_FontAsset : UnityEngine.Object
	{
		public Font? sourceFontFile { get; set; }
		public int atlasWidth { get; set; } = 1024;
		public int atlasHeight { get; set; } = 1024;
		public int atlasPadding { get; set; } = 9;
		public bool isMultiAtlasTexturesEnabled { get; set; } = true;
		public FaceInfo faceInfo { get; set; } = new FaceInfo();
		public Material? material { get; set; } = new Material();
		public AtlasPopulationMode atlasPopulationMode { get; set; } = AtlasPopulationMode.Dynamic;
		public Texture2D? atlasTexture { get; set; }

		public TMP_FontAsset() { }
		public TMP_FontAsset(string name)
		{
			this.name = name;
		}

		public static TMP_FontAsset? CreateFontAsset(Font font) => new TMP_FontAsset(font?.name ?? "");
		public static TMP_FontAsset? CreateFontAsset(string fontPath) => new TMP_FontAsset();
		public static TMP_FontAsset? CreateFontAsset(Font font, int samplingPointSize, int atlasPadding, GlyphRenderMode renderMode, int atlasWidth, int atlasHeight, AtlasPopulationMode atlasPopulationMode, bool enableMultiAtlasSupport = true)
		{
			return new TMP_FontAsset(font?.name ?? "")
			{
				sourceFontFile = font,
				atlasWidth = atlasWidth,
				atlasHeight = atlasHeight,
				atlasPadding = atlasPadding,
				atlasPopulationMode = atlasPopulationMode,
				isMultiAtlasTexturesEnabled = enableMultiAtlasSupport
			};
		}
		public bool TryAddCharacters(string characters, out string missingCharacters)
		{
			missingCharacters = "";
			return true;
		}
		public bool TryAddCharacters(uint[] unicodes, out uint[] missingUnicodes)
		{
			missingUnicodes = Array.Empty<uint>();
			return true;
		}
		public bool HasCharacter(int character) => true;
		public bool HasCharacter(char character) => true;
	}

	public class TMP_SpriteAsset : UnityEngine.Object
	{
		public Texture2D? spriteSheet { get; set; }
	}

	public class TMP_StyleSheet : UnityEngine.Object { }

	public class TMP_ColorGradient : UnityEngine.Object
	{
		public Color topLeft { get; set; } = Color.white;
		public Color topRight { get; set; } = Color.white;
		public Color bottomLeft { get; set; } = Color.white;
		public Color bottomRight { get; set; } = Color.white;
	}

	public abstract partial class TMP_InputValidator : ScriptableObject
	{
		public abstract char Validate(ref string text, ref int pos, char ch);
	}

	public class TMP_TextInfoDebug { }

	public class TMP_Settings : UnityEngine.Object
	{
		public static TMP_FontAsset? defaultFontAsset { get; set; }
		public static TMP_SpriteAsset? defaultSpriteAsset { get; set; }
		public static TMP_StyleSheet? defaultStyleSheet { get; set; }
		public static bool enableWordWrapping { get; set; } = true;
		public static bool enableExtraPadding { get; set; } = false;
		public static bool enableRichText { get; set; } = true;
	}

	public partial class TMP_Text : MaskableGraphic
	{
		private string _text = "";
		private TMP_FontAsset? _font;
		private float _fontSize = 36f;
		private bool _enableAutoSizing = false;
		private float _fontSizeMin = 10f;
		private float _fontSizeMax = 72f;
		private FontStyles _fontStyle = FontStyles.Normal;
		private TextAlignmentOptions _alignment = TextAlignmentOptions.TopLeft;
		private bool _richText = true;
		private float _characterSpacing = 0f;
		private float _wordSpacing = 0f;
		private float _lineSpacing = 0f;
		private float _paragraphSpacing = 0f;
		private Color _faceColor = Color.white;
		private Color _outlineColor = Color.black;
		private float _outlineWidth = 0f;
		private bool _enableWordWrapping = true;
		private TextOverflowModes _overflowMode = TextOverflowModes.Overflow;
		private TextWrappingModes _textWrappingMode = TextWrappingModes.Normal;
		private bool _raycastTarget = true;
		private bool _isRightToLeftText = false;
		private bool _enableCulling = false;
		private bool _ignoreVisibility = false;

		public virtual string text
		{
			get => _text;
			set
			{
				_text = value ?? "";
				SyncGodotText();
			}
		}

		public virtual TMP_FontAsset? font
		{
			get => _font;
			set => _font = value;
		}

		public virtual float fontSize
		{
			get => _fontSize;
			set => _fontSize = value;
		}

		public virtual bool enableAutoSizing
		{
			get => _enableAutoSizing;
			set => _enableAutoSizing = value;
		}

		public virtual float fontSizeMin
		{
			get => _fontSizeMin;
			set => _fontSizeMin = value;
		}

		public virtual float fontSizeMax
		{
			get => _fontSizeMax;
			set => _fontSizeMax = value;
		}

		public virtual FontStyles fontStyle
		{
			get => _fontStyle;
			set => _fontStyle = value;
		}

		public virtual TextAlignmentOptions alignment
		{
			get => _alignment;
			set => _alignment = value;
		}

		public virtual bool richText
		{
			get => _richText;
			set => _richText = value;
		}

		public virtual float characterSpacing
		{
			get => _characterSpacing;
			set => _characterSpacing = value;
		}

		public virtual float wordSpacing
		{
			get => _wordSpacing;
			set => _wordSpacing = value;
		}

		public virtual float lineSpacing
		{
			get => _lineSpacing;
			set => _lineSpacing = value;
		}

		public virtual float paragraphSpacing
		{
			get => _paragraphSpacing;
			set => _paragraphSpacing = value;
		}

		public virtual Color faceColor
		{
			get => _faceColor;
			set => _faceColor = value;
		}

		public virtual Color outlineColor
		{
			get => _outlineColor;
			set => _outlineColor = value;
		}

		public virtual float outlineWidth
		{
			get => _outlineWidth;
			set => _outlineWidth = value;
		}

		public virtual bool enableWordWrapping
		{
			get => _enableWordWrapping;
			set
			{
				_enableWordWrapping = value;
)UNITYSRC"
R"UNITYSRC(				_textWrappingMode = value ? TextWrappingModes.Normal : TextWrappingModes.NoWrap;
			}
		}

		public virtual TextWrappingModes textWrappingMode
		{
			get => _textWrappingMode;
			set
			{
				_textWrappingMode = value;
				_enableWordWrapping = value == TextWrappingModes.Normal || value == TextWrappingModes.PreserveWhitespace;
			}
		}

		public virtual TextOverflowModes overflowMode
		{
			get => _overflowMode;
			set => _overflowMode = value;
		}

		public virtual bool isRightToLeftText
		{
			get => _isRightToLeftText;
			set => _isRightToLeftText = value;
		}

		public virtual bool enableCulling
		{
			get => _enableCulling;
			set => _enableCulling = value;
		}

		public virtual bool ignoreVisibility
		{
			get => _ignoreVisibility;
			set => _ignoreVisibility = value;
		}

		public override Color color
		{
			get => base.color;
			set => base.color = value;
		}

		public bool isTextOverflowing => false;
		public bool isTextTruncated => false;
		public float preferredWidth => _text != null ? _text.Length * _fontSize * 0.5f : 0f;
		public float preferredHeight => _fontSize;
		public float renderedWidth => preferredWidth;
		public float renderedHeight => preferredHeight;
		public int maxVisibleCharacters { get; set; } = 99999;
		public int firstVisibleCharacter { get; set; } = 0;
		public int maxVisibleWords { get; set; } = 99999;
		public float maxVisibleLines { get; set; } = 0f;
		public int pageToDisplay { get; set; } = 0;
		public Vector2 margin { get; set; } = Vector2.zero;
		public Vector4 margin2 { get; set; } = Vector4.zero;
		public TextRenderFlags renderMode { get; set; } = TextRenderFlags.Render;
		public VertexSortingOrder geometrySortingOrder { get; set; } = VertexSortingOrder.Normal;
		public TextureMappingOptions horizontalMapping { get; set; } = TextureMappingOptions.Character;
		public TextureMappingOptions verticalMapping { get; set; } = TextureMappingOptions.Character;
		public bool isOrthographic { get; set; } = false;
		public float alpha { get; set; } = 1f;
		private readonly TMP_TextInfo _textInfo = new TMP_TextInfo();
		public TMP_TextInfo textInfo
		{
			get
			{
				_textInfo.characterCount = _text != null ? _text.Length : 0;
				return _textInfo;
			}
		}
		public Bounds bounds => new Bounds(new Vector3(preferredWidth * 0.5f, 0f, 0f), new Vector3(preferredWidth, preferredHeight, 0f));
		public Bounds textBounds => bounds;
		public Mesh mesh => textInfo.meshInfo[0].mesh ?? new Mesh();
		public bool havePropertiesChanged { get; set; } = false;
		public Material? fontSharedMaterial { get; set; }
		public Material? fontMaterial
		{
			get => fontSharedMaterial;
			set => fontSharedMaterial = value;
		}
		public List<OTL_FeatureTag> fontFeatures { get; } = new List<OTL_FeatureTag>();
		public bool extraPadding { get; set; } = false;
		public bool enableExtraPadding { get; set; } = false;
		public bool isTextObjectScaleStatic { get; set; } = false;
		public bool autoSizeTextContainer { get; set; } = false;
		public bool isOverlay { get; set; } = false;
		public bool enableKerning { get; set; } = true;

		public Vector2 GetPreferredValues() => new Vector2(preferredWidth, preferredHeight);
		public Vector2 GetPreferredValues(float width, float height) => new Vector2(preferredWidth, preferredHeight);
		public Vector2 GetPreferredValues(string text) => new Vector2(preferredWidth, preferredHeight);
		public Vector2 GetPreferredValues(string text, float width, float height) => new Vector2(preferredWidth, preferredHeight);

		public void SetText(string text)
		{
			this.text = text;
		}

		public void SetText(string text, bool syncTextInputBox)
		{
			this.text = text;
		}

		public void SetText(string text, params object[] args)
		{
			this.text = args != null && args.Length > 0 ? string.Format(text ?? "", args) : (text ?? "");
		}

		public void UpdateVertexData() { }
		public void UpdateVertexData(TMP_VertexDataUpdateFlags flags) { }
		public void UpdateGeometry(Mesh mesh, int index) { }

		public void SetCharArray(char[] sourceText, int start, int length)
		{
			this.text = sourceText != null && length > 0 && start >= 0 && start + length <= sourceText.Length
				? new string(sourceText, start, length)
				: "";
		}

		public void SetCharArray(char[] sourceText)
		{
			this.text = sourceText != null ? new string(sourceText) : "";
		}

		public void ForceMeshUpdate() { }
		public void ForceMeshUpdate(bool ignoreActiveState, bool forceTextReparsing) { }
		public void UpdateMeshPadding() { }
		public override void SetAllDirty()
		{
			base.SetAllDirty();
			SyncGodotText();
		}

		public override void SetVerticesDirty()
		{
			base.SetVerticesDirty();
			SyncGodotText();
		}

		protected virtual void SyncGodotText()
		{
			if (gameObject?.godot is Godot.Label label)
			{
				label.Text = _text;
			}
		}
	}

	public partial class TextMeshProUGUI : TMP_Text
	{
		private bool _enableAutoSizing2 = false;
		public bool enableAutoSizing2
		{
			get => _enableAutoSizing2;
			set => _enableAutoSizing2 = value;
		}
		public bool isOverlayEnabled { get; set; } = false;
	}

	public partial class TextMeshPro : TMP_Text
	{
		public bool isOverlayEnabled { get; set; } = false;
		public TextContainer? textContainer { get; set; }
	}

	public enum TextContainerAnchors
	{
		TopLeft = 0,
		Top = 1,
		TopRight = 2,
		Left = 3,
		Middle = 4,
		Right = 5,
		BottomLeft = 6,
		Bottom = 7,
		BottomRight = 8
	}

	public class TextContainer : ComponentBase
	{
		public Vector2 margin { get; set; } = Vector2.zero;
		public bool enableAutoSizing { get; set; } = false;
		public float width { get; set; } = 0f;
		public float height { get; set; } = 0f;
		public TextContainerAnchors anchorPosition { get; set; } = TextContainerAnchors.TopLeft;
	}

	public partial class TMP_InputField : Selectable
	{
		private string _text = "";
		private bool _isFocused = false;
		private int _caretPosition = 0;
		private int _selectionAnchorPosition = 0;
		private int _selectionFocusPosition = 0;

		public class OnChangeEvent : UnityEvent<string> { }
		public class SubmitEvent : UnityEvent<string> { }
		public class SelectionEvent : UnityEvent<string> { }
		public class TextSelectionEvent : UnityEvent<string, int, int> { }
		public class TouchScreenKeyboardEvent : UnityEvent<object> { }

		public string text
		{
			get => _text;
			set
			{
				string newValue = value ?? "";
				if (_text != newValue)
				{
					_text = newValue;
					onValueChanged.Invoke(_text);
					SyncGodotText();
				}
			}
		}

		public OnChangeEvent onValueChanged = new OnChangeEvent();
		public SubmitEvent onEndEdit = new SubmitEvent();
		public SubmitEvent onSubmit = new SubmitEvent();
		public SelectionEvent onSelect = new SelectionEvent();
		public SelectionEvent onDeselect = new SelectionEvent();
		public TextSelectionEvent onTextSelection = new TextSelectionEvent();
		public TextSelectionEvent onEndTextSelection = new TextSelectionEvent();
		public TouchScreenKeyboardEvent onTouchScreenKeyboardStatusChanged = new TouchScreenKeyboardEvent();

		public TMP_Text? textComponent { get; set; }
		public Graphic? placeholder { get; set; }
		public ContentType contentType { get; set; } = ContentType.Standard;
		public InputType inputType { get; set; } = InputType.Standard;
		public LineType lineType { get; set; } = LineType.SingleLine;
		public CharacterValidation characterValidation { get; set; } = CharacterValidation.None;
		public int characterLimit { get; set; } = 0;
		public bool readOnly { get; set; } = false;
		public bool isFocused => _isFocused;
		public int caretPosition
		{
			get => _caretPosition;
			set => _caretPosition = value;
		}
		public int caretWidth { get; set; } = 1;
		public Color caretColor { get; set; } = Color.black;
		public bool customCaretColor { get; set; } = false;
		public Color selectionColor { get; set; } = new Color(0.658f, 0.807f, 1f, 0.5f);
		public bool shouldHideMobileInput { get; set; } = true;
		public bool shouldHideSoftKeyboard { get; set; } = false;
)UNITYSRC"
R"UNITYSRC(		public bool multiLine => lineType == LineType.MultiLineNewline || lineType == LineType.MultiLineSubmit;
		public int selectionAnchorPosition
		{
			get => _selectionAnchorPosition;
			set => _selectionAnchorPosition = value;
		}
		public int selectionFocusPosition
		{
			get => _selectionFocusPosition;
			set => _selectionFocusPosition = value;
		}
		public bool isReadOnly => readOnly;
		public float pointSize { get; set; } = 14f;
		public float fontSize { get; set; } = 14f;
		public bool richText { get; set; } = true;

		public void ActivateInputField() { _isFocused = true; }
		public void DeactivateInputField()
		{
			if (_isFocused)
			{
				_isFocused = false;
				onEndEdit.Invoke(_text);
			}
		}
		public void SetTextWithoutNotify(string input)
		{
			_text = input ?? "";
			SyncGodotText();
		}
		public void MoveTextEnd(bool shift) { }
		public void MoveTextStart(bool shift) { }
		public void ForceLabelUpdate() { }
		public void ReleaseSelection() { }

		private void SyncGodotText()
		{
			if (gameObject?.godot is Godot.LineEdit edit)
			{
				edit.Text = _text;
			}
		}

		public enum ContentType
		{
			Standard = 0,
			Autocorrected = 1,
			IntegerNumber = 2,
			DecimalNumber = 3,
			Alphanumeric = 4,
			Name = 5,
			EmailAddress = 6,
			Password = 7,
			Pin = 8,
			Custom = 9
		}

		public enum InputType
		{
			Standard = 0,
			AutoCorrect = 1,
			Password = 2
		}

		public enum LineType
		{
			SingleLine = 0,
			MultiLineSubmit = 1,
			MultiLineNewline = 2
		}

		public enum CharacterValidation
		{
			None = 0,
			Digit = 1,
			Integer = 2,
			Decimal = 3,
			Alphanumeric = 4,
			Name = 5,
			Regex = 6,
			EmailAddress = 7,
			CustomValidator = 8
		}
	}

	public partial class TMP_Dropdown : Selectable
	{
		private int _value = 0;

		[Serializable]
		public class OptionData
		{
			public string text;
			public Sprite? image;

			public OptionData() { }
			public OptionData(string text) { this.text = text; }
			public OptionData(Sprite image) { this.image = image; }
			public OptionData(string text, Sprite image)
			{
				this.text = text;
				this.image = image;
			}
		}

		public class DropdownEvent : UnityEvent<int> { }
		public class ToggleEvent : UnityEvent<bool> { }

		public List<OptionData> options = new List<OptionData>();
		public DropdownEvent onValueChanged = new DropdownEvent();
		public ToggleEvent onShow = new ToggleEvent();
		public TMP_Text? captionText { get; set; }
		public Image? captionImage { get; set; }
		public TMP_Text? itemText { get; set; }
		public Image? itemImage { get; set; }
		public RectTransform? template { get; set; }
		public float alphaFadeSpeed { get; set; } = 0.15f;
		public bool IsExpanded => false;
		public bool multiSelect { get; set; } = false;

		public int value
		{
			get => _value;
			set
			{
				int clamped = options.Count == 0 ? 0 : Mathf.Clamp(value, 0, options.Count - 1);
				if (_value != clamped)
				{
					_value = clamped;
					RefreshShownValue();
					onValueChanged.Invoke(_value);
				}
			}
		}

		public void AddOptions(List<OptionData> options)
		{
			this.options.AddRange(options);
			RefreshShownValue();
		}
		public void AddOptions(List<string> options)
		{
			foreach (string option in options)
			{
				this.options.Add(new OptionData(option));
			}
			RefreshShownValue();
		}
		public void AddOptions(List<Sprite> options)
		{
			foreach (Sprite option in options)
			{
				this.options.Add(new OptionData(option));
			}
			RefreshShownValue();
		}
		public void ClearOptions()
		{
			options.Clear();
			RefreshShownValue();
		}
		public void RefreshShownValue()
		{
			if (captionText != null)
			{
				captionText.text = options.Count > 0 && _value >= 0 && _value < options.Count ? options[_value].text : "";
			}
		}
		public void SetValueWithoutNotify(int input)
		{
			_value = options.Count == 0 ? 0 : Mathf.Clamp(input, 0, options.Count - 1);
			RefreshShownValue();
		}
		public void Show() { }
		public void Hide() { }
		public void SetValueWithoutNotify(int input, bool dummy) => SetValueWithoutNotify(input);
	}

	public partial class TMP_Scrollbar : Selectable
	{
		public float value { get; set; } = 0f;
		public float size { get; set; } = 0.2f;
	}

	public partial class TMP_SpriteAnimator : ComponentBase
	{
		public void StopAllAnimations() { }
	}

	[Flags]
	public enum TMP_VertexDataUpdateFlags
	{
		None = 0,
		Vertices = 1,
		Uv0 = 2,
		Uv2 = 4,
		Uv4 = 8,
		Colors32 = 16,
		Normals = 32,
		Tangents = 64,
		All = 255
	}

	public enum TMP_TextElementType
	{
		Character = 0,
		Sprite = 1
	}

	public struct TMP_CharacterInfo
	{
		public char character;
		public int index;
		public int vertexIndex;
		public int materialReferenceIndex;
		public int lineNumber;
		public int pageNumber;
		public bool isVisible;
		public Vector3 bottomLeft;
		public Vector3 topLeft;
		public Vector3 topRight;
		public Vector3 bottomRight;
		public float baseLine;
		public float origin;
		public float xAdvance;
		public float ascender;
		public float descender;
		public float scale;
		public TMP_FontAsset? fontAsset;
		public TMP_TextElementType elementType;
	}

	public struct TMP_WordInfo
	{
		public int firstCharacterIndex;
		public int lastCharacterIndex;
		public int characterCount;
		public string GetWord() => characterCount > 0 ? new string(' ', characterCount) : "";
		public string GetWord(TMP_CharacterInfo[] characterInfo)
		{
			if (characterInfo == null || characterCount <= 0)
			{
				return "";
			}
			char[] chars = new char[characterCount];
			for (int i = 0; i < characterCount; i++)
			{
				int index = firstCharacterIndex + i;
				chars[i] = index >= 0 && index < characterInfo.Length ? characterInfo[index].character : ' ';
			}
			return new string(chars);
		}
	}

	public struct TMP_LinkInfo
	{
		public int hashCode;
		public int linkIdFirstCharacterIndex;
		public int linkIdLength;
		public int linkTextfirstCharacterIndex;
		public int linkTextLength;
		public int firstCharacterIndex;
		public int characterCount;
		public string GetLinkID()
		{
			return linkIdLength > 0 ? new string(' ', linkIdLength) : "";
		}
		public string GetLinkText()
		{
			return linkTextLength > 0 ? new string(' ', linkTextLength) : "";
		}
	}

	public struct TMP_LineInfo
	{
		public int characterCount;
		public int visibleCharacterCount;
		public int spaceCount;
		public int wordCount;
		public int firstCharacterIndex;
		public int firstVisibleCharacterIndex;
		public int lastCharacterIndex;
		public int lastVisibleCharacterIndex;
		public float length;
		public float lineHeight;
		public float ascender;
		public float baseline;
		public float descender;
		public float maxAdvance;
		public float width;
		public float marginLeft;
		public float marginRight;
		public HorizontalAlignmentOptions alignment;
		public UnityEngine.Bounds lineExtents;
	}

	public sealed class TMPUV0Array
	{
		private Vector4[] values;

		public TMPUV0Array()
		{
			values = Array.Empty<Vector4>();
		}

		public TMPUV0Array(Vector4[] source)
		{
			values = source ?? Array.Empty<Vector4>();
		}

		public TMPUV0Array(Vector2[] source)
		{
			if (source == null)
			{
				values = Array.Empty<Vector4>();
				return;
			}
			values = new Vector4[source.Length];
			for (int i = 0; i < source.Length; i++)
			{
				values[i] = new Vector4(source[i].x, source[i].y, 0.0f, 0.0f);
			}
		}

		public int Length => values.Length;

		public Vector4 this[int index]
		{
			get => values[index];
			set => values[index] = value;
		}

		public TMPUV0Array CloneArray()
		{
			return new TMPUV0Array((Vector4[])values.Clone());
		}

		public static implicit operator TMPUV0Array(Vector4[] source) => new TMPUV0Array(source);

		public static implicit operator TMPUV0Array(Vector2[] source) => new TMPUV0Array(source);

		public static implicit operator Vector4[](TMPUV0Array source)
		{
			return source != null ? source.values : Array.Empty<Vector4>();
		}

		public static implicit operator Vector2[](TMPUV0Array source)
		{
			if (source == null)
			{
)UNITYSRC"
R"UNITYSRC(				return Array.Empty<Vector2>();
			}
			Vector2[] result = new Vector2[source.values.Length];
			for (int i = 0; i < source.values.Length; i++)
			{
				result[i] = new Vector2(source.values[i].x, source.values[i].y);
			}
			return result;
		}
	}

	public class TMP_MeshInfo
	{
		public Vector3[] vertices = Array.Empty<Vector3>();
		public Vector3[] normals = Array.Empty<Vector3>();
		public Vector4[] tangents = Array.Empty<Vector4>();
		public TMPUV0Array uvs0 = new TMPUV0Array();
		public Vector2[] uvs2 = Array.Empty<Vector2>();
		public Color32[] colors32 = Array.Empty<Color32>();
		public UIVertex[] uiVertices = Array.Empty<UIVertex>();
		public Mesh? mesh = new Mesh();
		public int vertexCount => vertices.Length;

		public void SortGeometry(VertexSortingOrder order) { }
		public void SortGeometry(int order) { }
		public void SortGeometry(List<int> sortingOrder) { }

		public void SwapVertexData(int src, int dst)
		{
			if (vertices != null && src >= 0 && dst >= 0 && src < vertices.Length && dst < vertices.Length)
			{
				for (int i = 0; i < 4 && src + i < vertices.Length && dst + i < vertices.Length; i++)
				{
					(vertices[src + i], vertices[dst + i]) = (vertices[dst + i], vertices[src + i]);
					if (colors32 != null && src + i < colors32.Length && dst + i < colors32.Length)
					{
						(colors32[src + i], colors32[dst + i]) = (colors32[dst + i], colors32[src + i]);
					}
				}
			}
		}
	}

	public class TMP_TextInfo
	{
		public int characterCount;
		public int lineCount;
		public int wordCount;
		public int spaceCount;
		public int spriteCount;
		public int linkCount;
		public int pageCount = 1;
		public TMP_CharacterInfo[] characterInfo = Array.Empty<TMP_CharacterInfo>();
		public TMP_WordInfo[] wordInfo = Array.Empty<TMP_WordInfo>();
		public TMP_LineInfo[] lineInfo = Array.Empty<TMP_LineInfo>();
		public TMP_LinkInfo[] linkInfo = Array.Empty<TMP_LinkInfo>();
		public TMP_MeshInfo[] meshInfo = new TMP_MeshInfo[] { new TMP_MeshInfo() };

		public TMP_MeshInfo[] CopyMeshInfoVertexData()
		{
			TMP_MeshInfo[] copy = new TMP_MeshInfo[meshInfo.Length];
			for (int i = 0; i < meshInfo.Length; i++)
			{
				copy[i] = new TMP_MeshInfo
				{
					vertices = (Vector3[])meshInfo[i].vertices.Clone(),
					normals = (Vector3[])meshInfo[i].normals.Clone(),
					tangents = (Vector4[])meshInfo[i].tangents.Clone(),
					uvs0 = meshInfo[i].uvs0.CloneArray(),
					uvs2 = (Vector2[])meshInfo[i].uvs2.Clone(),
					colors32 = (Color32[])meshInfo[i].colors32.Clone(),
					uiVertices = (UIVertex[])meshInfo[i].uiVertices.Clone()
				};
			}
			return copy;
		}
	}

	public static class ShaderUtilities
	{
		public static int ID_MainTex => 0;
		public static int ID_FaceTex => 1;
		public static int ID_FaceColor => 2;
		public static int ID_FaceDilate => 3;
		public static int ID_Shininess => 4;
		public static int ID_UnderlayColor => 5;
		public static int ID_UnderlayOffsetX => 6;
		public static int ID_UnderlayOffsetY => 7;
		public static int ID_UnderlayDilate => 8;
		public static int ID_UnderlaySoftness => 9;
		public static int ID_WeightNormal => 10;
		public static int ID_WeightBold => 11;
		public static int ID_OutlineTex => 12;
		public static int ID_OutlineWidth => 13;
		public static int ID_OutlineSoftness => 14;
		public static int ID_OutlineColor => 15;
		public static int ID_Outline2Color => 16;
		public static int ID_Outline2Width => 17;
		public static int ID_Padding => 18;
		public static int ID_GradientScale => 19;
		public static int ID_ScaleX => 20;
		public static int ID_ScaleY => 21;
		public static int ID_PerspectiveFilter => 22;
		public static int ID_Sharpness => 23;
		public static int ID_TextureWidth => 24;
		public static int ID_TextureHeight => 25;
		public static int ID_BevelAmount => 26;
		public static int ID_GlowColor => 27;
		public static int ID_GlowOffset => 28;
		public static int ID_GlowPower => 29;
		public static int ID_GlowOuter => 30;
		public static int ID_GlowInner => 31;
		public static int ID_LightAngle => 32;
		public static int ID_EnvMap => 33;
		public static int ID_EnvMatrix => 34;
		public static int ID_EnvMatrixRotation => 35;
		public static int ID_MaskCoord => 36;
		public static int ID_ClipRect => 37;
		public static int ID_MaskSoftnessX => 38;
		public static int ID_MaskSoftnessY => 39;
		public static int ID_VertexOffsetX => 40;
		public static int ID_VertexOffsetY => 41;
		public static int ID_UseClipRect => 42;
		public static int ID_StencilID => 43;
		public static int ID_StencilOp => 44;
		public static int ID_StencilComp => 45;
		public static int ID_StencilReadMask => 46;
		public static int ID_StencilWriteMask => 47;
		public static int ID_ShaderFlags => 48;
		public static int ID_ScaleRatio_A => 49;
		public static int ID_ScaleRatio_B => 50;
		public static int ID_ScaleRatio_C => 51;
		public static bool IsShaderPropertyId(int id) => id >= 0 && id <= 51;
	}

	public class FastAction
	{
		private readonly List<Action> _callbacks = new List<Action>();
		public void Add(Action rhs)
		{
			if (!_callbacks.Contains(rhs))
			{
				_callbacks.Add(rhs);
			}
		}
		public void Remove(Action rhs) => _callbacks.Remove(rhs);
		public void Call()
		{
			foreach (Action callback in _callbacks.ToArray())
			{
				callback();
			}
		}
	}

	public class FastAction<T>
	{
		private readonly List<Action<T>> _callbacks = new List<Action<T>>();
		public void Add(Action<T> rhs)
		{
			if (!_callbacks.Contains(rhs))
			{
				_callbacks.Add(rhs);
			}
		}
		public void Remove(Action<T> rhs) => _callbacks.Remove(rhs);
		public void Call(T value)
		{
			foreach (Action<T> callback in _callbacks.ToArray())
			{
				callback(value);
			}
		}
	}

	public static class TMPro_EventManager
	{
		public static readonly FastAction<UnityEngine.Object> TEXT_CHANGED_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object, UnityEngine.Object> MATERIAL_PROPERTY_EVENT = new FastAction<UnityEngine.Object, UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object> FONT_PROPERTY_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object> SPRITE_ASSET_PROPERTY_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object> TEXTMESHPRO_PROPERTY_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object, Material> DRAG_AND_DROP_MATERIAL_EVENT = new FastAction<UnityEngine.Object, Material>();
		public static readonly FastAction<UnityEngine.Object> TEXT_STYLE_PROPERTY_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object> TMP_SETTINGS_PROPERTY_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object> FONT_ASSET_PROPERTY_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object> TEXT_OBJECT_PROPERTY_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<float> COMPUTE_DT_EVENT = new FastAction<float>();
		public static void Clear()
		{
			TEXT_CHANGED_EVENT.Call(null!);
		}
	}

	public class FastAction<T1, T2>
	{
		private readonly List<Action<T1, T2>> _callbacks = new List<Action<T1, T2>>();
		public void Add(Action<T1, T2> rhs)
		{
			if (!_callbacks.Contains(rhs))
			{
				_callbacks.Add(rhs);
			}
		}
		public void Remove(Action<T1, T2> rhs) => _callbacks.Remove(rhs);
		public void Call(T1 a, T2 b)
		{
			foreach (Action<T1, T2> callback in _callbacks.ToArray())
			{
				callback(a, b);
			}
		}
	}

	public static class TMP_TextUtilities
	{
		public static bool IsIntersectingRectTransform(RectTransform rectTransform, Vector3 position, Camera? camera) => false;
		public static int FindIntersectingCharacter(TMP_Text text, Vector3 position, Camera? camera, bool visibleOnly) => -1;
)UNITYSRC"
R"UNITYSRC(		public static int FindNearestCharacterOnLine(TMP_Text text, Vector3 position, int line, Camera? camera, bool visibleOnly) => -1;
		public static int FindIntersectingWord(TMP_Text text, Vector3 position, Camera? camera) => -1;
		public static int FindIntersectingLine(TMP_Text text, Vector3 position, Camera? camera) => -1;
		public static int FindIntersectingLink(TMP_Text text, Vector3 position, Camera? camera) => -1;
		public static bool IsPointInsideRectangle(Rect rect, Vector2 point) => false;
		public static int GetSimpleHashCode(string text) => text != null ? text.GetHashCode() : 0;
		public static uint GetSimpleHashCodeLowercase(string text) => 0;
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(TMPro/TextCore.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine.TextCore
{
	public struct FaceInfo
	{
		public string familyName;
		public string styleName;
		public int pointSize;
		public float scale;
		public int unitsPerEM;
		public float lineHeight;
		public float ascentLine;
		public float capLine;
		public float meanLine;
		public float baseline;
		public float descentLine;
		public float superscriptOffset;
		public float superscriptSize;
		public float subscriptOffset;
		public float subscriptSize;
		public float underlineOffset;
		public float underlineThickness;
		public float strikethroughOffset;
		public float strikethroughThickness;
		public float tabWidth;
	}
}

namespace UnityEngine.TextCore.LowLevel
{
	public enum GlyphRenderMode
	{
		SMOOTH_HINTED = 0x1001,
		SMOOTH = 0x1002,
		RASTER_HINTED = 0x1003,
		RASTER = 0x1004,
		SDF = 0x1005,
		SDF8 = 0x1006,
		SDF16 = 0x1007,
		SDF32 = 0x1008,
		SDFAA_HINTED = 0x1009,
		SDFAA = 0x100A
	}

	public enum GlyphLoadFlags
	{
		LOAD_DEFAULT = 0,
		LOAD_NO_SCALE = 1
	}

	public enum FontEngineError
	{
		Success = 0,
		Invalid_File_Path = 1,
		Invalid_File_Format = 2,
		Invalid_File_Data = 3
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.Networking/DownloadHandler.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Text;
using UnityEngine.Scripting;

namespace UnityEngine.Networking
{
	[StructLayout (LayoutKind.Sequential)]
	public class DownloadHandler : IDisposable
	{
		//
		// Fields
		//
		[NonSerialized]
		internal IntPtr m_Ptr;

		//
		// Properties
		//
		public byte[] data {
			get {
				return this.GetData ();
			}
		}

		internal bool _isDone;
		public bool isDone => _isDone;

		internal void MarkDone()
		{
			_isDone = true;
		}

		protected byte[]? _data;
		internal void SetData(byte[]? data)
		{
			_data = data;
		}

		internal byte[] GetDataInternal()
		{
			return GetData();
		}

		public string text {
			get {
				return this.GetText ();
			}
		}

		//
		// Constructors
		//
		internal DownloadHandler ()
		{
		}

		~DownloadHandler ()
		{
			this.InternalDestroy ();
		}

		//
		// Static Methods
		//
		protected static T GetCheckedDownloader<T> (UnityWebRequest www) where T : DownloadHandler
		{
			if (www == null) {
				throw new NullReferenceException ("Cannot get content from a null UnityWebRequest object");
			}
			if (!www.isDone) {
				throw new InvalidOperationException ("Cannot get content from an unfinished UnityWebRequest object");
			}
			if (www.isNetworkError) {
				throw new InvalidOperationException (www.error);
			}
			return (T)((object)www.downloadHandler);
		}



		//
		// Methods
		//
		[UsedByNativeCode]
		protected virtual void CompleteContent ()
		{
		}

		public void Dispose ()
		{
			this.InternalDestroy ();
			GC.SuppressFinalize (this);
		}

		private string GetContentType () => "";

		protected virtual byte[] GetData ()
		{
			return _data!;
		}

		[UsedByNativeCode]
		protected virtual float GetProgress ()
		{
			return 0f;
		}

		protected virtual string GetText ()
		{
			byte[] data = this.GetData ();
			string result;
			if (data != null && data.Length > 0) {
				result = this.GetTextEncoder ().GetString (data, 0, data.Length);
			} else {
				result = "";
			}
			return result;
		}

		private Encoding GetTextEncoder ()
		{
			string contentType = this.GetContentType ();
			Encoding result;
			if (!string.IsNullOrEmpty (contentType)) {
				int num = contentType.IndexOf ("charset", StringComparison.OrdinalIgnoreCase);
				if (num > -1) {
					int num2 = contentType.IndexOf ('=', num);
					if (num2 > -1) {
						string text = contentType.Substring (num2 + 1).Trim ().Trim (new char[] {
							'\'',
							'"'
						}).Trim ();
						int num3 = text.IndexOf (';');
						if (num3 > -1) {
							text = text.Substring (0, num3);
						}
						try {
							result = Encoding.GetEncoding (text);
							return result;
						} catch (ArgumentException ex) {
							Debug.LogWarning (string.Format ("Unsupported encoding '{0}': {1}", text, ex.Message));
						}
					}
				}
			}
			result = Encoding.UTF8;
			return result;
		}

		internal void InternalCreateAssetBundle (string url, uint crc) { }

		internal void InternalCreateAssetBundleCached (string url, string name, Hash128 hash, uint crc) { }

		internal void InternalCreateBuffer () { }

		internal void InternalCreateScript () { }

		private void InternalDestroy () { }

		[UsedByNativeCode]
		protected virtual void ReceiveContentLength (int contentLength)
		{
		}

		[UsedByNativeCode]
		protected virtual bool ReceiveData (byte[] data, int dataLength)
		{
			return true;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.Networking/DownloadHandlerAssetBundle.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using UnityEngine.Scripting;

namespace UnityEngine.Networking
{
	[StructLayout (LayoutKind.Sequential)]
	public sealed class DownloadHandlerAssetBundle : DownloadHandler
	{
		//
		// Properties
		//
		public extern AssetBundle assetBundle {
			[GeneratedByOldBindingsGenerator]
			[MethodImpl (MethodImplOptions.InternalCall)]
			get;
		}

		//
		// Constructors
		//
		public DownloadHandlerAssetBundle (string url, uint crc)
		{
			base.InternalCreateAssetBundle (url, crc);
		}

		public DownloadHandlerAssetBundle (string url, uint version, uint crc)
		{
			base.InternalCreateAssetBundleCached (url, "", new Hash128 (0u, 0u, 0u, version), crc);
		}

		public DownloadHandlerAssetBundle (string url, Hash128 hash, uint crc)
		{
			base.InternalCreateAssetBundleCached (url, "", hash, crc);
		}

		public DownloadHandlerAssetBundle (string url, string name, Hash128 hash, uint crc)
		{
			base.InternalCreateAssetBundleCached (url, name, hash, crc);
		}

		//
		// Static Methods
		//
		public static AssetBundle GetContent (UnityWebRequest www)
		{
			return DownloadHandler.GetCheckedDownloader<DownloadHandlerAssetBundle> (www).assetBundle;
		}

		//
		// Methods
		//
		protected override byte[] GetData ()
		{
			throw new NotSupportedException ("Raw data access is not supported for asset bundles");
		}

		protected override string GetText ()
		{
			throw new NotSupportedException ("String access is not supported for asset bundles");
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.Networking/DownloadHandlerBuffer.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using UnityEngine.Scripting;

namespace UnityEngine.Networking
{
	[StructLayout (LayoutKind.Sequential)]
	public sealed class DownloadHandlerBuffer : DownloadHandler
	{
		//
		// Constructors
		//
		public DownloadHandlerBuffer ()
		{
			base.InternalCreateBuffer ();
		}

		//
		// Static Methods
		//
		public static string GetContent (UnityWebRequest www)
		{
			return DownloadHandler.GetCheckedDownloader<DownloadHandlerBuffer> (www).text;
		}

		//
		// Methods
		//
		internal void SetBufferData(byte[]? data)
		{
			this.SetData(data);
		}

		protected override byte[] GetData ()
		{
			return base.GetData ();
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.Networking/IMultipartFormSection.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine.Networking
{
	public interface IMultipartFormSection
	{
		//
		// Properties
		//
		string contentType {
			get;
		}

		string fileName {
			get;
		}

		byte[] sectionData {
			get;
		}

		string sectionName {
			get;
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.Networking/UnityWebRequest.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections.Generic;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Net;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using UnityEngine.Scripting;
using System.IO;
using UnityEngine;
using System.Net.Http;

namespace UnityEngine.Networking
{
	[StructLayout (LayoutKind.Sequential)]
	public sealed partial class UnityWebRequest : IDisposable
	{
		//
		// Static Fields
		//
		public const string kHttpVerbDELETE = "DELETE";

		public const string kHttpVerbGET = "GET";

		public const string kHttpVerbHEAD = "HEAD";

		public const string kHttpVerbPOST = "POST";

		public const string kHttpVerbPUT = "PUT";

		public const string kHttpVerbCREATE = "CREATE";

		//
		// Fields
		//
		[NonSerialized]
		internal IntPtr m_Ptr;

		Dictionary<string, string> headers = new Dictionary<string, string>();

		//
		// Properties
		//
		public bool chunkedTransfer { get; set; }

		public bool disposeDownloadHandlerOnDispose {
			get;
			set;
		}

		public bool disposeUploadHandlerOnDispose {
			get;
			set;
		}

		public ulong downloadedBytes { get; internal set; }

		public DownloadHandler? downloadHandler { get; set; }

		public float downloadProgress { get; internal set; }

		internal string _error = "";
		public string error => _error;

		public bool isDone { get; internal set; }

		[Obsolete ("UnityWebRequest.isError has been renamed to isNetworkError for clarity. (UnityUpgradable) -> isNetworkError", false)]
		public bool isError {
			get {
				return this.isNetworkError;
			}
		}

		public bool isHttpError { get; internal set; }

		public bool isModifiable { get; internal set; } = true;

		public bool isNetworkError { get; internal set; }

		private UnityWebRequestMethod _method = UnityWebRequestMethod.Get;
		public string method {
			get {
				string result;
				switch (_method) {
					case UnityWebRequestMethod.Get:
						result = "GET";
						break;
					case UnityWebRequestMethod.Post:
						result = "POST";
						break;
					case UnityWebRequestMethod.Put:
						result = "PUT";
						break;
					case UnityWebRequestMethod.Head:
						result = "HEAD";
						break;
					default:
						result = this.InternalGetCustomMethod ();
						break;
				}
				return result;
			}
			set {
				if (string.IsNullOrEmpty (value)) {
					throw new ArgumentException ("Cannot set a UnityWebRequest's method to an empty or null string");
				}
				string text = value.ToUpper ();
				if (text != null) {
					if (text == "GET") {
						this.InternalSetMethod (UnityWebRequestMethod.Get);
						return;
					}
					if (text == "POST") {
						this.InternalSetMethod (UnityWebRequestMethod.Post);
						return;
					}
					if (text == "PUT") {
						this.InternalSetMethod (UnityWebRequestMethod.Put);
						return;
					}
					if (text == "HEAD") {
						this.InternalSetMethod (UnityWebRequestMethod.Head);
						return;
					}
				}
				this.InternalSetCustomMethod (value.ToUpper ());
			}
		}

		public int redirectLimit { get; set; } = 32;

		public long responseCode { get; internal set; } = 0;

		public int timeout { get; set; } = 0;

		public ulong uploadedBytes { get; internal set; }

		public UploadHandler? uploadHandler { get; set; }

		public float uploadProgress { get; internal set; }

		private string _url = "";
		public string url {
			get {
				return _url;
			}
			set {
				if ( !string.IsNullOrEmpty(value) ) {
					_url = value;
				}
			}
		}

		public bool useHttpContinue { get; set; } = true;

		//
		// Constructors
		//
		~UnityWebRequest ()
		{
			this.DisposeHandlers ();
			this.InternalDestroy ();
		}

		public UnityWebRequest ()
		{
			this.InternalCreate ();
			this.InternalSetDefaults ();
		}

		public UnityWebRequest (string url)
		{
			this.InternalCreate ();
			this.InternalSetDefaults ();
			this.url = url;
		}

		public UnityWebRequest (string url, string method)
		{
			this.InternalCreate ();
			this.InternalSetDefaults ();
			this.url = url;
			this.method = method;
		}

		public UnityWebRequest (string url, string method, DownloadHandler downloadHandler, UploadHandler uploadHandler)
		{
			this.InternalCreate ();
			this.InternalSetDefaults ();
			this.url = url;
			this.method = method;
			this.downloadHandler = downloadHandler;
			this.uploadHandler = uploadHandler;
		}

		//
		// Static Methods
		//
		public static UnityWebRequest Delete (string uri)
		{
			return new UnityWebRequest (uri, "DELETE");
		}

		public static byte[] GenerateBoundary ()
		{
			byte[] array = new byte[40];
			for (int i = 0; i < 40; i++) {
				int num = Random.Range (48, 110);
				if (num > 57) {
					num += 7;
				}
				if (num > 90) {
					num += 6;
				}
				array [i] = (byte)num;
			}
			return array;
		}

		public static UnityWebRequest Get (string uri)
		{
			return new UnityWebRequest (uri, "GET", new DownloadHandlerBuffer (), null);
		}

		public static UnityWebRequest GetAssetBundle (string uri, Hash128 hash, uint crc)
		{
			return new UnityWebRequest (uri, "GET", new DownloadHandlerAssetBundle (uri, hash, crc), null);
		}

		public static UnityWebRequest GetAssetBundle (string uri)
		{
			return UnityWebRequest.GetAssetBundle (uri, 0u);
		}

		public static UnityWebRequest GetAssetBundle (string uri, uint version, uint crc)
		{
			return new UnityWebRequest (uri, "GET", new DownloadHandlerAssetBundle (uri, version, crc), null);
		}

		public static UnityWebRequest GetAssetBundle (string uri, CachedAssetBundle cachedAssetBundle, uint crc)
		{
			return new UnityWebRequest (uri, "GET", new DownloadHandlerAssetBundle (uri, cachedAssetBundle.name, cachedAssetBundle.hash, crc), null);
		}

		public static UnityWebRequest GetAssetBundle (string uri, uint crc)
		{
			return new UnityWebRequest (uri, "GET", new DownloadHandlerAssetBundle (uri, crc), null);
		}

		[Obsolete ("UnityWebRequest.GetAudioClip is obsolete. Use UnityWebRequestMultimedia.GetAudioClip instead (UnityUpgradable) -> [UnityEngine] UnityWebRequestMultimedia.GetAudioClip(*)", true)]
		public static UnityWebRequest GetAudioClip (string uri, AudioType audioType)
		{
			return null;
		}

		private static string GetErrorDescription (UnityWebRequestError errorCode)
		{
			string result;
			switch (errorCode) {
				case UnityWebRequestError.OK:
					result = "No Error";
					return result;
				case UnityWebRequestError.SDKError:
					result = "Internal Error With Transport Layer";
					return result;
				case UnityWebRequestError.UnsupportedProtocol:
					result = "Specified Transport Protocol is Unsupported";
					return result;
				case UnityWebRequestError.MalformattedUrl:
					result = "URL is Malformatted";
					return result;
				case UnityWebRequestError.CannotResolveProxy:
					result = "Unable to resolve specified proxy server";
					return result;
				case UnityWebRequestError.CannotResolveHost:
					result = "Unable to resolve host specified in URL";
					return result;
				case UnityWebRequestError.CannotConnectToHost:
					result = "Unable to connect to host specified in URL";
					return result;
				case UnityWebRequestError.AccessDenied:
					result = "Remote server denied access to the specified URL";
					return result;
				case UnityWebRequestError.GenericHttpError:
					result = "Unknown/Generic HTTP Error - Check HTTP Error code";
					return result;
				case UnityWebRequestError.WriteError:
					result = "Error when transmitting request to remote server - transmission terminated prematurely";
					return result;
				case UnityWebRequestError.ReadError:
					result = "Error when reading response from remote server - transmission terminated prematurely";
					return result;
				case UnityWebRequestError.OutOfMemory:
					result = "Out of Memory";
					return result;
				case UnityWebRequestError.Timeout:
					result = "Timeout occurred while waiting for response from remote server";
					return result;
				case UnityWebRequestError.HTTPPostError:
)UNITYSRC"
R"UNITYSRC(					result = "Error while transmitting HTTP POST body data";
					return result;
				case UnityWebRequestError.SSLCannotConnect:
					result = "Unable to connect to SSL server at remote host";
					return result;
				case UnityWebRequestError.Aborted:
					result = "Request was manually aborted by local code";
					return result;
				case UnityWebRequestError.TooManyRedirects:
					result = "Redirect limit exceeded";
					return result;
				case UnityWebRequestError.ReceivedNoData:
					result = "Received an empty response from remote host";
					return result;
				case UnityWebRequestError.SSLNotSupported:
					result = "SSL connections are not supported on the local machine";
					return result;
				case UnityWebRequestError.FailedToSendData:
					result = "Failed to transmit body data";
					return result;
				case UnityWebRequestError.FailedToReceiveData:
					result = "Failed to receive response body data";
					return result;
				case UnityWebRequestError.SSLCertificateError:
					result = "Failure to authenticate SSL certificate of remote host";
					return result;
				case UnityWebRequestError.SSLCipherNotAvailable:
					result = "SSL cipher received from remote host is not supported on the local machine";
					return result;
				case UnityWebRequestError.SSLCACertError:
					result = "Failure to authenticate Certificate Authority of the SSL certificate received from the remote host";
					return result;
				case UnityWebRequestError.UnrecognizedContentEncoding:
					result = "Remote host returned data with an unrecognized/unparsable content encoding";
					return result;
				case UnityWebRequestError.LoginFailed:
					result = "HTTP authentication failed";
					return result;
				case UnityWebRequestError.SSLShutdownFailed:
					result = "Failure while shutting down SSL connection";
					return result;
			}
			result = "Unknown error";
			return result;
		}

		[Obsolete ("UnityWebRequest.GetTexture is obsolete. Use UnityWebRequestTexture.GetTexture instead (UnityUpgradable) -> [UnityEngine] UnityWebRequestTexture.GetTexture(*)", true)]
		public static UnityWebRequest GetTexture (string uri, bool nonReadable)
		{
			throw new NotSupportedException ("UnityWebRequest.GetTexture is obsolete. Use UnityWebRequestTexture.GetTexture instead.");
		}

		[Obsolete ("UnityWebRequest.GetTexture is obsolete. Use UnityWebRequestTexture.GetTexture instead (UnityUpgradable) -> [UnityEngine] UnityWebRequestTexture.GetTexture(*)", true)]
		public static UnityWebRequest GetTexture (string uri)
		{
			throw new NotSupportedException ("UnityWebRequest.GetTexture is obsolete. Use UnityWebRequestTexture.GetTexture instead.");
		}

		public static UnityWebRequest Head (string uri)
		{
			return new UnityWebRequest (uri, "HEAD");
		}

		public static UnityWebRequest Post (string uri, string postData)
		{
			UnityWebRequest unityWebRequest = new UnityWebRequest (uri, "POST");
			byte[] data = null;
			if (!string.IsNullOrEmpty (postData)) {
				string s = WWWTranscoder.URLEncode (postData, Encoding.UTF8);
				data = Encoding.UTF8.GetBytes (s);
			}
			unityWebRequest.uploadHandler = new UploadHandlerRaw (data);
			unityWebRequest.uploadHandler.contentType = "application/x-www-form-urlencoded";
			unityWebRequest.downloadHandler = new DownloadHandlerBuffer ();
			return unityWebRequest;
		}

		public static UnityWebRequest Post (string uri, WWWForm formData)
		{
			UnityWebRequest unityWebRequest = new UnityWebRequest (uri, "POST");
			byte[] array = null;
			if (formData != null) {
				array = formData.data;
				if (array.Length == 0) {
					array = null;
				}
			}
			unityWebRequest.uploadHandler = new UploadHandlerRaw (array);
			unityWebRequest.downloadHandler = new DownloadHandlerBuffer ();
			if (formData != null) {
				Dictionary<string, string> headers = formData.headers;
				foreach (KeyValuePair<string, string> current in headers) {
					unityWebRequest.SetRequestHeader (current.Key, current.Value);
				}
			}
			return unityWebRequest;
		}

		public static UnityWebRequest Post (string uri, List<IMultipartFormSection> multipartFormSections)
		{
			byte[] boundary = GenerateBoundary ();
			return Post (uri, multipartFormSections, boundary);
		}

		public static UnityWebRequest Post (string uri, List<IMultipartFormSection> multipartFormSections, byte[] boundary)
		{
			UnityWebRequest unityWebRequest = new UnityWebRequest (uri, "POST");
			byte[] data = null;
			if (multipartFormSections != null && multipartFormSections.Count != 0) {
				data = SerializeFormSections (multipartFormSections, boundary);
			}
			unityWebRequest.uploadHandler = new UploadHandlerRaw (data) {
				contentType = "multipart/form-data; boundary=" + Encoding.UTF8.GetString (boundary, 0, boundary.Length)
			};
			unityWebRequest.downloadHandler = new DownloadHandlerBuffer ();
			return unityWebRequest;
		}

		public static UnityWebRequest Post (string uri, Dictionary<string, string> formFields)
		{
			UnityWebRequest unityWebRequest = new UnityWebRequest (uri, "POST");
			byte[] data = null;
			if (formFields != null && formFields.Count != 0) {
				data = UnityWebRequest.SerializeSimpleForm (formFields);
			}
			unityWebRequest.uploadHandler = new UploadHandlerRaw (data) {
				contentType = "application/x-www-form-urlencoded"
			};
			unityWebRequest.downloadHandler = new DownloadHandlerBuffer ();
			return unityWebRequest;
		}

		public static UnityWebRequest Put (string uri, string bodyData)
		{
			return new UnityWebRequest (uri, "PUT", new DownloadHandlerBuffer (), new UploadHandlerRaw (Encoding.UTF8.GetBytes (bodyData)));
		}

		public static UnityWebRequest Put (string uri, byte[] bodyData)
		{
			return new UnityWebRequest (uri, "PUT", new DownloadHandlerBuffer (), new UploadHandlerRaw (bodyData));
		}

		public static byte[] SerializeFormSections (List<IMultipartFormSection> multipartFormSections, byte[] boundary)
		{
			byte[] bytes = Encoding.UTF8.GetBytes ("\r\n");
			byte[] bytes2 = WWWForm.DefaultEncoding.GetBytes ("--");
			int num = 0;
			foreach (IMultipartFormSection current in multipartFormSections) {
				num += 64 + current.sectionData.Length;
			}
			List<byte> list = new List<byte> (num);
			foreach (IMultipartFormSection current2 in multipartFormSections) {
				string str = "form-data";
				string sectionName = current2.sectionName;
				string fileName = current2.fileName;
				if (!string.IsNullOrEmpty (fileName)) {
					str = "file";
				}
				string text = "Content-Disposition: " + str;
				if (!string.IsNullOrEmpty (sectionName)) {
					text = text + "; name=\"" + sectionName + "\"";
				}
				if (!string.IsNullOrEmpty (fileName)) {
					text = text + "; filename=\"" + fileName + "\"";
				}
				text += "\r\n";
				string contentType = current2.contentType;
				if (!string.IsNullOrEmpty (contentType)) {
					text = text + "Content-Type: " + contentType + "\r\n";
				}
				list.AddRange (bytes);
				list.AddRange (bytes2);
				list.AddRange (boundary);
				list.AddRange (bytes);
				list.AddRange (Encoding.UTF8.GetBytes (text));
				list.AddRange (bytes);
				list.AddRange (current2.sectionData);
			}
			list.TrimExcess ();
			return list.ToArray ();
		}

		public static byte[] SerializeSimpleForm (Dictionary<string, string> formFields)
		{
			string text = "";
			foreach (KeyValuePair<string, string> current in formFields) {
				if (text.Length > 0) {
					text += "&";
				}
				text = text + Uri.EscapeDataString (current.Key) + "=" + Uri.EscapeDataString (current.Value);
			}
			return Encoding.UTF8.GetBytes (text);
		}

		//
		// Methods
		//
		public void Abort ()
		{
			this.InternalAbort ();
		}

		public void Dispose ()
		{
			this.DisposeHandlers ();
			this.InternalDestroy ();
			GC.SuppressFinalize (this);
		}

		private void DisposeHandlers ()
		{
			if (this.disposeDownloadHandlerOnDispose) {
				DownloadHandler downloadHandler = this.GetDownloadHandler ();
				if (downloadHandler != null) {
					downloadHandler.Dispose ();
				}
			}
)UNITYSRC"
R"UNITYSRC(			if (this.disposeUploadHandlerOnDispose) {
				UploadHandler uploadHandler = this.GetUploadHandler ();
				if (uploadHandler != null) {
					uploadHandler.Dispose ();
				}
			}
		}

		private DownloadHandler? GetDownloadHandler () => downloadHandler;

		public string? GetRequestHeader (string name) => headers.TryGetValue (name, out string? value) ? value : null;

		public string? GetResponseHeader (string name) => headers.TryGetValue (name, out string? value) ? value : null;

		public Dictionary<string, string> GetResponseHeaders ()
		{
			return headers;
		}

		private UploadHandler? GetUploadHandler () => uploadHandler;

		internal void InternalAbort () { }

		internal void InternalCreate ()
		{
		}

		internal void InternalDestroy () { }



		internal int InternalGetError () => 0;

		internal int InternalGetMethod () => (int)_method;

		private string InternalGetUrl () => _url;

		internal string? _customMethod;
		internal string InternalGetCustomMethod () => _customMethod ?? "";

		internal void InternalSetCustomMethod (string customMethodName)
		{
			_customMethod = customMethodName;
		}

		private void InternalSetDefaults ()
		{
			this.disposeDownloadHandlerOnDispose = true;
			this.disposeUploadHandlerOnDispose = true;
		}

		internal void InternalSetMethod (UnityWebRequestMethod methodType)
		{
			_method = methodType;
		}

		internal void InternalSetRequestHeader (string name, string value)
		{
			headers[name] = value;
		}

		public AsyncOperation Send ()
		{
			AsyncOperation asyncOp = new AsyncOperation();

			ThreadPool.QueueUserWorkItem(HandleRequest, asyncOp);

			return asyncOp;
		}

		void HandleRequest(object? state)
		{
			AsyncOperation asyncOp = (AsyncOperation)state!;
			Godot.HttpClient client = new Godot.HttpClient();

			List<string> headersList = new List<string>();

			headers.Add("User-Agent", "Mozilla/5.0 (Windows NT 6.3; WOW64; Trident/7.0; rv:11.0) like Gecko");
			headers.Add("Content-Type", "text/html; charset=utf-8");
			headers.Add("Accept", "*/*");

			foreach (string key in headers.Keys)
			{
				headersList.Add(key + ": " + headers[key]);
			}

			client.Request((Godot.HttpClient.Method)_method, url, headersList.ToArray());

			do
			{
				client.Poll();
				Thread.Sleep(100);
				Debug.Log(client.GetStatus());
				Debug.Log(client.GetResponseBodyLength());
			}
			while (client.GetStatus() == Godot.HttpClient.Status.Connected || client.GetStatus() == Godot.HttpClient.Status.Requesting);

			Debug.Log("Stat: " + client.GetStatus());
			Debug.Log(client.GetResponseBodyLength());
			Debug.Log(Encoding.Default.GetString(client.ReadResponseBodyChunk()));
			Debug.Log("Req: " + client.GetStatus());

			asyncOp.isDone = true;
		}

		public void SetRequestHeader (string name, string value)
		{
			if (string.IsNullOrEmpty (name)) {
				throw new ArgumentException ("Cannot set a Request Header with a null or empty name");
			}
			if (value == null) {
				throw new ArgumentException ("Cannot set a Request header with a null");
			}

			this.InternalSetRequestHeader (name, value);
		}

		//
		// Nested Types
		//
		internal enum UnityWebRequestError
		{
			OK,
			Unknown,
			SDKError,
			UnsupportedProtocol,
			MalformattedUrl,
			CannotResolveProxy,
			CannotResolveHost,
			CannotConnectToHost,
			AccessDenied,
			GenericHttpError,
			WriteError,
			ReadError,
			OutOfMemory,
			Timeout,
			HTTPPostError,
			SSLCannotConnect,
			Aborted,
			TooManyRedirects,
			ReceivedNoData,
			SSLNotSupported,
			FailedToSendData,
			FailedToReceiveData,
			SSLCertificateError,
			SSLCipherNotAvailable,
			SSLCACertError,
			UnrecognizedContentEncoding,
			LoginFailed,
			SSLShutdownFailed,
			NoInternetConnection
		}

		internal enum UnityWebRequestMethod
		{
			Get,
			Head,
			Post,
			Put,
			Delete,
			Options,
			Trace,
			Connect,
			Max
		}
	}
}

namespace UnityEngine.Networking
{
	public sealed class DownloadHandlerAudioClip : DownloadHandler
	{
		private AudioClip? _audioClip;
		private readonly string _url;
		private readonly AudioType _audioType;

		public DownloadHandlerAudioClip(string url, AudioType audioType)
		{
			_url = url ?? "";
			_audioType = audioType;
		}

		public AudioClip? audioClip => _audioClip;

		public static AudioClip GetContent(UnityWebRequest www)
		{
			return GetCheckedDownloader<DownloadHandlerAudioClip>(www).audioClip!;
		}

		internal void LoadAudio(string localPath)
		{
			Godot.AudioStream? stream = null;
			try
			{
				if (localPath.StartsWith("res://", StringComparison.OrdinalIgnoreCase))
				{
					stream = Godot.GD.Load<Godot.AudioStream>(localPath);
				}
				else
				{
					string extension = Path.GetExtension(localPath).ToLowerInvariant();
					if (_audioType == AudioType.OGGVORBIS || extension == ".ogg")
					{
						stream = Godot.AudioStreamOggVorbis.LoadFromFile(localPath);
					}
					else if (_audioType == AudioType.MPEG || extension == ".mp3")
					{
						stream = Godot.AudioStreamMP3.LoadFromFile(localPath);
					}
					else
					{
						try
						{
							stream = Godot.GD.Load<Godot.AudioStream>(localPath);
						}
						catch
						{
							stream = null;
						}
					}
				}
			}
			catch
			{
				stream = null;
			}
			_audioClip = new AudioClip
			{
				name = Path.GetFileNameWithoutExtension(localPath),
				godotStream = stream,
				length = stream != null ? (float)stream.GetLength() : 0f
			};
		}

		protected override byte[] GetData()
		{
			return _data ?? Array.Empty<byte>();
		}
	}
}

namespace UnityEngine.Networking
{
	public partial class UnityWebRequest
	{
		public enum Result
		{
			InProgress = 0,
			Success = 1,
			ConnectionError = 2,
			ProtocolError = 3,
			DataProcessingError = 4
		}

		public Result result { get; internal set; } = Result.InProgress;

		public bool isCompleted => isDone;

		public AsyncOperation SendWebRequest()
		{
			InternalSend();
			AsyncOperation asyncOp = new AsyncOperation
			{
				isDone = true
			};
			return asyncOp;
		}

		private static string? ResolveLocalPath(string url)
		{
			if (string.IsNullOrEmpty(url))
			{
				return null;
			}
			if (url.StartsWith("res://", StringComparison.OrdinalIgnoreCase) || url.StartsWith("user://", StringComparison.OrdinalIgnoreCase))
			{
				return url;
			}
			if (Uri.TryCreate(url, UriKind.Absolute, out Uri? uri))
			{
				if (uri.IsFile)
				{
					return uri.LocalPath;
				}
				return null;
			}
			if (File.Exists(url))
			{
				return url;
			}
			return null;
		}

		private void InternalSend()
		{
			result = Result.InProgress;
			isDone = false;
			isNetworkError = false;
			isHttpError = false;
			_error = "";
			responseCode = 0;
			try
			{
				string? localPath = ResolveLocalPath(url);
				if (localPath != null)
				{
					byte[] bytes;
					if (localPath.StartsWith("res://", StringComparison.OrdinalIgnoreCase) || localPath.StartsWith("user://", StringComparison.OrdinalIgnoreCase))
					{
						using Godot.FileAccess? file = Godot.FileAccess.Open(localPath, Godot.FileAccess.ModeFlags.Read);
						if (file == null)
						{
							throw new IOException("File not found: " + localPath);
						}
						bytes = file.GetBuffer((long)file.GetLength());
					}
					else
					{
						if (!File.Exists(localPath))
						{
							throw new FileNotFoundException("File not found: " + localPath, localPath);
						}
						bytes = File.ReadAllBytes(localPath);
					}
					if (downloadHandler is DownloadHandlerAudioClip audioHandler)
					{
						audioHandler.LoadAudio(localPath);
					}
					else if (downloadHandler is DownloadHandlerBuffer bufferHandler)
					{
						bufferHandler.SetBufferData(bytes);
					}
					else if (downloadHandler != null)
					{
						downloadHandler.SetData(bytes);
					}
					responseCode = 200;
					downloadedBytes = (ulong)bytes.Length;
					downloadProgress = 1f;
					result = Result.Success;
				}
				else
				{
					InternalSendHttp();
				}
			}
			catch (Exception e)
			{
				isNetworkError = true;
				_error = e.Message;
)UNITYSRC"
R"UNITYSRC(				result = Result.ConnectionError;
				downloadHandler?.MarkDone();
				isDone = true;
				return;
			}
			downloadHandler?.MarkDone();
			downloadProgress = 1f;
			isDone = true;
		}

		private void InternalSendHttp()
		{
			using HttpClient client = new HttpClient();
			if (timeout > 0)
			{
				client.Timeout = TimeSpan.FromMilliseconds(timeout);
			}
			HttpMethod httpMethod = HttpMethod.Get;
			if (_method == UnityWebRequestMethod.Post) httpMethod = HttpMethod.Post;
			else if (_method == UnityWebRequestMethod.Put) httpMethod = HttpMethod.Put;
			else if (_method == UnityWebRequestMethod.Head) httpMethod = HttpMethod.Head;
			else if (_method == UnityWebRequestMethod.Delete) httpMethod = HttpMethod.Delete;
			using HttpRequestMessage request = new HttpRequestMessage(httpMethod, url);
			foreach (var pair in headers)
			{
				if (string.Equals(pair.Key, "Content-Type", StringComparison.OrdinalIgnoreCase))
				{
					continue;
				}
				request.Headers.TryAddWithoutValidation(pair.Key, pair.Value);
			}
			if (uploadHandler != null)
			{
				byte[]? body = uploadHandler.GetData();
				if (body != null)
				{
					request.Content = new ByteArrayContent(body);
					if (!string.IsNullOrEmpty(uploadHandler.contentType))
					{
						request.Content.Headers.TryAddWithoutValidation("Content-Type", uploadHandler.contentType);
					}
				}
			}
			using HttpResponseMessage response = client.Send(request);
			byte[] content = response.Content.ReadAsByteArrayAsync().GetAwaiter().GetResult();
			responseCode = (long)response.StatusCode;
			downloadedBytes = (ulong)content.Length;
			foreach (var header in response.Headers)
			{
				headers[header.Key] = string.Join(",", header.Value);
			}
			foreach (var header in response.Content.Headers)
			{
				headers[header.Key] = string.Join(",", header.Value);
			}
			if (downloadHandler is DownloadHandlerAudioClip audioHandler)
			{
				string tempPath = Path.Combine(Path.GetTempPath(), "redot_unity_webrequest_" + Guid.NewGuid().ToString("N") + GetAudioExtension(audioHandler));
				File.WriteAllBytes(tempPath, content);
				audioHandler.LoadAudio(tempPath);
				try { File.Delete(tempPath); } catch { }
			}
			else if (downloadHandler is DownloadHandlerBuffer bufferHandler)
			{
				bufferHandler.SetBufferData(content);
			}
			else if (downloadHandler != null)
			{
				downloadHandler.SetData(content);
			}
			if ((int)response.StatusCode >= 400)
			{
				isHttpError = true;
				_error = "HTTP/1.1 " + (int)response.StatusCode + " " + response.ReasonPhrase;
				result = Result.ProtocolError;
			}
			else
			{
				result = Result.Success;
			}
		}

		private static string GetAudioExtension(DownloadHandler handler)
		{
			return ".ogg";
		}
	}
}

namespace UnityEngine.Networking
{
	public static class UnityWebRequestMultimedia
	{
		public static UnityWebRequest GetAudioClip(string uri, AudioType audioType)
		{
			return new UnityWebRequest(uri, "GET", new DownloadHandlerAudioClip(uri, audioType), null);
		}

		public static UnityWebRequest GetMovieTexture(string uri)
		{
			return new UnityWebRequest(uri, "GET", new DownloadHandlerBuffer(), null);
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.Networking/UploadHandler.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using UnityEngine.Scripting;

namespace UnityEngine.Networking
{
	[StructLayout (LayoutKind.Sequential)]
	public class UploadHandler : IDisposable
	{
		//
		// Fields
		//
		[NonSerialized]
		internal IntPtr m_Ptr;

		//
		// Properties
		//
		public string contentType {
			get {
				return this.GetContentType ();
			}
			set {
				this.SetContentType (value);
			}
		}

		public byte[] data {
			get {
				return this.GetData ();
			}
		}

		public float progress {
			get {
				return this.GetProgress ();
			}
		}

		//
		// Constructors
		//
		internal UploadHandler ()
		{
		}

		~UploadHandler ()
		{
			this.InternalDestroy ();
		}

		//
		// Methods
		//
		public void Dispose ()
		{
			this.InternalDestroy ();
			GC.SuppressFinalize (this);
		}

		internal virtual string GetContentType ()
		{
			return "text/plain";
		}

		internal virtual byte[] GetData ()
		{
			return null;
		}

		internal virtual float GetProgress ()
		{
			return 0.5f;
		}

		protected byte[]? _rawData;

		internal void InternalCreateRaw (byte[] data)
		{
			_rawData = data;
		}

		private void InternalDestroy () { }

		internal virtual void SetContentType (string newContentType)
		{
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.Networking/UploadHandlerRaw.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using UnityEngine.Scripting;

namespace UnityEngine.Networking
{
	[StructLayout (LayoutKind.Sequential)]
	public sealed class UploadHandlerRaw : UploadHandler
	{
		//
		// Constructors
		//
		public UploadHandlerRaw (byte[] data)
		{
			base.InternalCreateRaw (data);
		}

		//
		// Methods
		//
		private string _contentType = "application/octet-stream";

		internal override string GetContentType ()
		{
			return _contentType;
		}

		internal override byte[] GetData ()
		{
			return _rawData ?? System.Array.Empty<byte> ();
		}

		internal override float GetProgress ()
		{
			return 1f;
		}

		internal override void SetContentType (string newContentType)
		{
			_contentType = newContentType;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.Networking/WebRequestWWW.cs)UNITYPATH", R"UNITYSRC(using System.Runtime.CompilerServices;
using UnityEngine.Scripting;

namespace UnityEngine.Networking
{
	internal static class WebRequestWWW
	{
		//
		// Static Methods
		//
		[GeneratedByOldBindingsGenerator]
		[MethodImpl (MethodImplOptions.InternalCall)]
		internal static extern AudioClip InternalCreateAudioClipUsingDH (DownloadHandler dh, string url, bool stream, bool compressed, AudioType audioType);

		[GeneratedByOldBindingsGenerator]
		[MethodImpl (MethodImplOptions.InternalCall)]
		internal static extern MovieTexture InternalCreateMovieTextureUsingDH (DownloadHandler dh);
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.Scripting/GeneratedByOldBindingsGeneratorAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine.Scripting
{
	internal class GeneratedByOldBindingsGeneratorAttribute : Attribute
	{
	}
})UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.Scripting/RequiredByNativeCodeAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine.Scripting
{
	[AttributeUsage (AttributeTargets.Class | AttributeTargets.Constructor | AttributeTargets.Enum | AttributeTargets.Field | AttributeTargets.Interface | AttributeTargets.Method | AttributeTargets.Property | AttributeTargets.Struct, Inherited = false)]
	internal class RequiredByNativeCodeAttribute : Attribute
	{
		//
		// Properties
		//
		public string Name {
			get;
			set;
		}

		public bool Optional {
			get;
			set;
		}

		//
		// Constructors
		//
		public RequiredByNativeCodeAttribute ()
		{
		}

		public RequiredByNativeCodeAttribute (string name)
		{
			this.Name = name;
		}

		public RequiredByNativeCodeAttribute (bool optional)
		{
			this.Optional = optional;
		}

		public RequiredByNativeCodeAttribute (string name, bool optional)
		{
			this.Name = name;
			this.Optional = optional;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.Scripting/UsedByNativeCodeAttribute.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine.Scripting
{
	[AttributeUsage (AttributeTargets.Class | AttributeTargets.Constructor | AttributeTargets.Enum | AttributeTargets.Field | AttributeTargets.Interface | AttributeTargets.Method | AttributeTargets.Property | AttributeTargets.Struct, Inherited = false)]
	internal class UsedByNativeCodeAttribute : Attribute
	{
		//
		// Properties
		//
		public string Name {
			get;
			set;
		}

		//
		// Constructors
		//
		public UsedByNativeCodeAttribute ()
		{
		}

		public UsedByNativeCodeAttribute (string name)
		{
			this.Name = name;
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.UI/Button.cs)UNITYPATH", R"UNITYSRC(using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class Button : Selectable
	{
		public ButtonClickedEvent onClick = new ButtonClickedEvent();
		public bool OnSubmit() => false;

		[System.Serializable]
		public class ButtonClickedEvent : UnityEvent
		{
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.UI/CanvasScaler.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine.UI
{
	public partial class CanvasScaler : ComponentBase
	{
		public ScaleMode uiScaleMode { get; set; } = ScaleMode.ConstantPixelSize;
		public float referencePixelsPerUnit { get; set; } = 100f;
		public float scaleFactor { get; set; } = 1f;
		public Vector2 referenceResolution { get; set; } = new Vector2(800f, 600f);
		public ScreenMatchMode screenMatchMode { get; set; } = ScreenMatchMode.MatchWidthOrHeight;
		public float matchWidthOrHeight { get; set; } = 0f;
		public Unit physicalUnit { get; set; } = Unit.Points;
		public float fallbackScreenDPI { get; set; } = 96f;
		public float defaultSpriteDPI { get; set; } = 96f;
		public float dynamicPixelsPerUnit { get; set; } = 1f;

		public enum ScaleMode
		{
			ConstantPixelSize = 0,
			ScaleWithScreenSize = 1,
			ConstantPhysicalSize = 2
		}

		public enum ScreenMatchMode
		{
			MatchWidthOrHeight = 0,
			Expand = 1,
			Shrink = 2
		}

		public enum Unit
		{
			Centimeters = 0,
			Millimeters = 1,
			Inches = 2,
			Points = 3,
			Picas = 4
		}
	}

	public partial class GraphicRaycaster : ComponentBase
	{
		public bool ignoreReversedGraphics { get; set; } = true;
		public BlockingObjects blockingObjects { get; set; } = BlockingObjects.None;
		public LayerMask blockingMask { get; set; } = -1;
		public Camera? eventCamera { get; set; }
		public int renderOrderPriority => 0;

		public enum BlockingObjects
		{
			None = 0,
			TwoD = 1,
			ThreeD = 2,
			All = 3
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.UI/Dropdown.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections.Generic;
using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class Dropdown : Selectable
	{
		private int _value = 0;

		public List<OptionData> options = new List<OptionData>();
		public DropdownEvent onValueChanged = new DropdownEvent();
		public Text? captionText { get; set; }
		public Image? captionImage { get; set; }
		public Text? itemText { get; set; }
		public Image? itemImage { get; set; }
		public RectTransform? template { get; set; }
		public float alphaFadeSpeed { get; set; } = 0.15f;
		public bool IsExpanded => false;

		public int value
		{
			get => _value;
			set
			{
				int clamped = options.Count == 0 ? 0 : Mathf.Clamp(value, 0, options.Count - 1);
				if (_value != clamped)
				{
					_value = clamped;
					RefreshShownValue();
					onValueChanged.Invoke(_value);
				}
			}
		}

		public void AddOptions(List<OptionData> options)
		{
			this.options.AddRange(options);
			RefreshShownValue();
		}

		public void AddOptions(List<string> options)
		{
			foreach (string option in options)
			{
				this.options.Add(new OptionData(option));
			}
			RefreshShownValue();
		}

		public void AddOptions(List<Sprite> options)
		{
			foreach (Sprite option in options)
			{
				this.options.Add(new OptionData(option));
			}
			RefreshShownValue();
		}

		public void ClearOptions()
		{
			options.Clear();
			RefreshShownValue();
		}

		public void RefreshShownValue()
		{
			if (captionText != null)
			{
				captionText.text = options.Count > 0 && _value >= 0 && _value < options.Count ? options[_value].text : "";
			}
		}

		public void SetValueWithoutNotify(int input)
		{
			_value = options.Count == 0 ? 0 : Mathf.Clamp(input, 0, options.Count - 1);
			RefreshShownValue();
		}

		public void Show() { }
		public void Hide() { }

		[Serializable]
		public class OptionData
		{
			public string text;
			public Sprite? image;

			public OptionData() { }
			public OptionData(string text) { this.text = text; }
			public OptionData(Sprite image) { this.image = image; }
			public OptionData(string text, Sprite image)
			{
				this.text = text;
				this.image = image;
			}
		}

		[Serializable]
		public class DropdownEvent : UnityEvent<int>
		{
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.UI/Graphic.cs)UNITYPATH", R"UNITYSRC(using Godot;
using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class Graphic : ComponentBase
	{
		private Color _color = Color.white;
		private bool _raycastTarget = true;
		private Material? _material;

		public virtual Color color
		{
			get => _color;
			set => _color = value;
		}

		public bool raycastTarget
		{
			get => _raycastTarget;
			set => _raycastTarget = value;
		}

		public Material? material
		{
			get => _material;
			set => _material = value;
		}

		public Material? defaultMaterial { get; set; }
		public Material materialForRendering => material ?? (defaultMaterial ??= new Material());

		public virtual Texture? mainTexture => null;
		public int depth => 0;
		public RectTransform? rectTransform => gameObject?.GetComponent<RectTransform>();
		public Canvas? canvas => GetComponentInParent<Canvas>();
		private CanvasRenderer? _canvasRenderer;
		public CanvasRenderer canvasRenderer
		{
			get
			{
				if (_canvasRenderer == null)
				{
					_canvasRenderer = gameObject?.GetComponent<CanvasRenderer>() ?? new CanvasRenderer();
				}
				return _canvasRenderer;
			}
		}

		public virtual void SetAllDirty() { }
		public virtual void SetLayoutDirty() { }
		public virtual void SetVerticesDirty() { }
		public virtual void SetMaterialDirty() { }
		public virtual void SetNativeSize() { }
		public virtual bool Raycast(Vector2 sp, Camera? eventCamera) => false;
		public Vector2 GetPixelAdjustedRect() => new Vector2(100f, 100f);
		public void CrossFadeColor(Color targetColor, float duration, bool ignoreTimeScale, bool useAlpha) { }
		public void CrossFadeAlpha(float alpha, float duration, bool ignoreTimeScale) { }
	}

	public partial class MaskableGraphic : Graphic
	{
		private bool _maskable = true;
		public bool maskable
		{
			get => _maskable;
			set => _maskable = value;
		}
	}

	public partial class Image : MaskableGraphic
	{
		private Sprite? _sprite;
		private Sprite? _overrideSprite;
		private Image.Type _type = Image.Type.Simple;
		private bool _preserveAspect = false;
		private float _fillAmount = 1f;
		private bool _fillCenter = true;
		private Image.FillMethod _fillMethod = Image.FillMethod.Radial360;
		private int _fillOrigin = 0;
		private bool _fillClockwise = true;
		private float _pixelsPerUnitMultiplier = 1f;

		public Sprite? sprite
		{
			get => _sprite;
			set => _sprite = value;
		}

		public Sprite? overrideSprite
		{
			get => _overrideSprite ?? _sprite;
			set => _overrideSprite = value;
		}

		public Image.Type type
		{
			get => _type;
			set => _type = value;
		}

		public bool preserveAspect
		{
			get => _preserveAspect;
			set => _preserveAspect = value;
		}

		public float fillAmount
		{
			get => _fillAmount;
			set => _fillAmount = value;
		}

		public bool fillCenter
		{
			get => _fillCenter;
			set => _fillCenter = value;
		}

		public Image.FillMethod fillMethod
		{
			get => _fillMethod;
			set => _fillMethod = value;
		}

		public int fillOrigin
		{
			get => _fillOrigin;
			set => _fillOrigin = value;
		}

		public bool fillClockwise
		{
			get => _fillClockwise;
			set => _fillClockwise = value;
		}

		public float pixelsPerUnitMultiplier
		{
			get => _pixelsPerUnitMultiplier;
			set => _pixelsPerUnitMultiplier = value;
		}

		public float pixelsPerUnit => 100f;
		public float alphaHitTestMinimumThreshold { get; set; } = 0f;
		public bool useSpriteMesh { get; set; } = false;

		public override Texture? mainTexture => sprite?.texture;

		public enum Type
		{
			Simple = 0,
			Sliced = 1,
			Tiled = 2,
			Filled = 3
		}

		public enum FillMethod
		{
			Horizontal = 0,
			Vertical = 1,
			Radial90 = 2,
			Radial180 = 3,
			Radial360 = 4
		}
	}

	public partial class RawImage : MaskableGraphic
	{
		private Texture? _texture;
		private Rect _uvRect = new Rect(0f, 0f, 1f, 1f);

		public Texture? texture
		{
			get => _texture;
			set => _texture = value;
		}

		public Rect uvRect
		{
			get => _uvRect;
			set => _uvRect = value;
		}

		public override Texture? mainTexture => texture;
	}

	public partial class Text : MaskableGraphic
	{
		private string _text = "";
		private Font? _font;
		private int _fontSize = 14;
		private FontStyle _fontStyle = FontStyle.Normal;
		private TextAnchor _alignment = TextAnchor.UpperLeft;
		private bool _supportRichText = true;
		private bool _resizeTextForBestFit = false;
		private bool _alignByGeometry = false;
		private float _lineSpacing = 1f;
		private HorizontalWrapMode _horizontalOverflow = HorizontalWrapMode.Wrap;
		private VerticalWrapMode _verticalOverflow = VerticalWrapMode.Truncate;

		public virtual string text
		{
			get => _text;
			set => _text = value ?? "";
		}

		public Font? font
		{
			get => _font;
			set => _font = value;
		}

		public int fontSize
		{
			get => _fontSize;
			set => _fontSize = value;
		}

		public FontStyle fontStyle
		{
			get => _fontStyle;
			set => _fontStyle = value;
		}

		public TextAnchor alignment
		{
			get => _alignment;
			set => _alignment = value;
		}

		public bool supportRichText
		{
			get => _supportRichText;
			set => _supportRichText = value;
		}

		public bool resizeTextForBestFit
		{
			get => _resizeTextForBestFit;
			set => _resizeTextForBestFit = value;
		}

		public int resizeTextMinSize { get; set; } = 1;
		public int resizeTextMaxSize { get; set; } = 40;
		public bool alignByGeometry
		{
			get => _alignByGeometry;
			set => _alignByGeometry = value;
		}

		public float lineSpacing
		{
			get => _lineSpacing;
			set => _lineSpacing = value;
		}

		public HorizontalWrapMode horizontalOverflow
		{
			get => _horizontalOverflow;
			set => _horizontalOverflow = value;
		}

		public VerticalWrapMode verticalOverflow
		{
			get => _verticalOverflow;
			set => _verticalOverflow = value;
		}

		public float preferredWidth => _text != null ? _text.Length * _fontSize * 0.5f : 0f;
		public float preferredHeight => _fontSize;
		public float flexibleWidth => 0f;
		public float minWidth => 0f;
		public float minHeight => 0f;
		public float flexibleHeight => 0f;
		public int layoutPriority => 0;
	}

	public partial class Selectable : ComponentBase
	{
		private bool _interactable = true;

		public bool interactable
		{
			get => _interactable;
			set => _interactable = value;
		}

		public Transition transition { get; set; } = Transition.ColorTint;
		public Graphic? targetGraphic { get; set; }
		public ColorBlock colors { get; set; } = ColorBlock.defaultColorBlock;
		public SpriteState spriteState { get; set; } = new SpriteState();
		public AnimationTriggers animationTriggers { get; set; } = new AnimationTriggers();
		public Navigation navigation { get; set; } = new Navigation();

		public bool IsInteractable() => _interactable && enabledInHierarchy;
		public virtual void Select() { }
		public virtual void OnPointerEnter() { }
		public virtual void OnPointerExit() { }
		public virtual void OnPointerDown() { }
		public virtual void OnPointerUp() { }
		public virtual void OnSelect() { }
		public virtual void OnDeselect() { }

		public enum Transition
		{
			None = 0,
			ColorTint = 1,
			SpriteSwap = 2,
			Animation = 3
		}

		public enum SelectionState
		{
			Normal = 0,
			Highlighted = 1,
			Pressed = 2,
			Selected = 3,
			Disabled = 4
		}
	}

	[System.Serializable]
	public struct ColorBlock
	{
		public Color normalColor;
		public Color highlightedColor;
		public Color pressedColor;
		public Color selectedColor;
		public Color disabledColor;
		public float colorMultiplier;
		public float fadeDuration;

		public static ColorBlock defaultColorBlock => new ColorBlock
		{
			normalColor = new Color(1f, 1f, 1f, 1f),
			highlightedColor = new Color(0.9608f, 0.9608f, 0.9608f, 1f),
			pressedColor = new Color(0.7843f, 0.7843f, 0.7843f, 1f),
			selectedColor = new Color(0.9608f, 0.9608f, 0.9608f, 1f),
			disabledColor = new Color(0.7843f, 0.7843f, 0.7843f, 0.50196f),
			colorMultiplier = 1f,
			fadeDuration = 0.1f
		};
	}

	[System.Serializable]
	public struct SpriteState
	{
		public Sprite? highlightedSprite;
)UNITYSRC"
R"UNITYSRC(		public Sprite? pressedSprite;
		public Sprite? selectedSprite;
		public Sprite? disabledSprite;
	}

	[System.Serializable]
	public class AnimationTriggers
	{
		public string normalTrigger = "Normal";
		public string highlightedTrigger = "Highlighted";
		public string pressedTrigger = "Pressed";
		public string selectedTrigger = "Selected";
		public string disabledTrigger = "Disabled";
	}

	[System.Serializable]
	public struct Navigation
	{
		public Mode mode;
		public bool wrapAround;
		public Selectable? selectOnUp;
		public Selectable? selectOnDown;
		public Selectable? selectOnLeft;
		public Selectable? selectOnRight;

		public enum Mode
		{
			None = 0,
			Horizontal = 1,
			Vertical = 2,
			Automatic = 3,
			Explicit = 4
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.UI/InputField.cs)UNITYPATH", R"UNITYSRC(using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class InputField : Selectable
	{
		private string _text = "";
		private bool _isFocused = false;

		public string text
		{
			get => _text;
			set
			{
				string newValue = value ?? "";
				if (_text != newValue)
				{
					_text = newValue;
					onValueChanged.Invoke(_text);
				}
			}
		}

		public OnChangeEvent onValueChanged = new OnChangeEvent();
		public SubmitEvent onEndEdit = new SubmitEvent();
		public SubmitEvent onSubmit = new SubmitEvent();
		public OnValidateInput? onValidateInput;
		public Text? textComponent { get; set; }
		public Graphic? placeholder { get; set; }
		public ContentType contentType { get; set; } = ContentType.Standard;
		public InputType inputType { get; set; } = InputType.Standard;
		public LineType lineType { get; set; } = LineType.SingleLine;
		public CharacterValidation characterValidation { get; set; } = CharacterValidation.None;
		public int characterLimit { get; set; } = 0;
		public int characterValidation2 { get; set; } = 0;
		public bool readOnly { get; set; } = false;
		public bool isFocused => _isFocused;
		public int caretPosition { get; set; } = 0;
		public int caretWidth { get; set; } = 1;
		public Color selectionColor { get; set; } = new Color(0.658f, 0.807f, 1f, 0.5f);
		public Color caretColor { get; set; } = Color.black;
		public bool customCaretColor { get; set; } = false;
		public bool shouldHideMobileInput { get; set; } = true;
		public bool shouldHideSoftKeyboard { get; set; } = false;
		public int caretBlinkRate { get; set; } = 0;
		public float caretBlinkRate2 { get; set; } = 0f;
		public bool multiLine => lineType == LineType.MultiLineNewline || lineType == LineType.MultiLineSubmit;
		public int selectionAnchorPosition { get; set; } = 0;
		public int selectionFocusPosition { get; set; } = 0;
		public bool isReadOnly => readOnly;

		public delegate char OnValidateInput(string text, int charIndex, char addedChar);

		public void ActivateInputField()
		{
			_isFocused = true;
		}

		public void DeactivateInputField()
		{
			if (_isFocused)
			{
				_isFocused = false;
				onEndEdit.Invoke(_text);
			}
		}

		public void SetTextWithoutNotify(string input)
		{
			_text = input ?? "";
			if (textComponent != null)
			{
				textComponent.text = _text;
			}
		}

		public void MoveTextEnd(bool shift) { }
		public void MoveTextStart(bool shift) { }
		public void ForceLabelUpdate() { }

		public enum ContentType
		{
			Standard = 0,
			Autocorrected = 1,
			IntegerNumber = 2,
			DecimalNumber = 3,
			Alphanumeric = 4,
			Name = 5,
			EmailAddress = 6,
			Password = 7,
			Pin = 8,
			Custom = 9
		}

		public enum InputType
		{
			Standard = 0,
			AutoCorrect = 1,
			Password = 2
		}

		public enum LineType
		{
			SingleLine = 0,
			MultiLineSubmit = 1,
			MultiLineNewline = 2
		}

		public enum CharacterValidation
		{
			None = 0,
			Digit = 1,
			Integer = 2,
			Decimal = 3,
			Alphanumeric = 4,
			Name = 5,
			EmailAddress = 6
		}

		[System.Serializable]
		public class OnChangeEvent : UnityEvent<string>
		{
		}

		[System.Serializable]
		public class SubmitEvent : UnityEvent<string>
		{
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.UI/Layout.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections.Generic;

namespace UnityEngine.UI
{
	public interface ILayoutElement
	{
		float minWidth { get; }
		float preferredWidth { get; }
		float flexibleWidth { get; }
		float minHeight { get; }
		float preferredHeight { get; }
		float flexibleHeight { get; }
		int layoutPriority { get; }
		void CalculateLayoutInputHorizontal();
		void CalculateLayoutInputVertical();
	}

	public interface ILayoutController
	{
		void SetLayoutHorizontal();
		void SetLayoutVertical();
	}

	public interface ILayoutGroup : ILayoutController { }
	public interface ILayoutSelfController : ILayoutController { }
	public interface ILayoutIgnorer
	{
		bool ignoreLayout { get; }
	}

	public interface IMeshModifier
	{
		void ModifyMesh(VertexHelper verts);
	}

	[Serializable]
	public struct Vertex
	{
		public Vector3 position;
		public Color color;
		public Vector2 uv0;
		public Vector2 uv1;
		public Vector2 uv2;
		public Vector2 uv3;
		public Vector3 normal;
		public Vector3 tangent;
		public int x;
		public int y;
		public int z;
	}

	public partial class VertexHelper : IDisposable
	{
		private readonly List<Vector3> _positions = new List<Vector3>();
		private readonly List<Color32> _colors = new List<Color32>();
		private readonly List<Vector2> _uvs = new List<Vector2>();
		private readonly List<int> _indices = new List<int>();

		public int currentVertCount => _positions.Count;
		public int currentIndexCount => _indices.Count;

		public void Clear()
		{
			_positions.Clear();
			_colors.Clear();
			_uvs.Clear();
			_indices.Clear();
		}

		public void AddVert(Vector3 position, Color32 color, Vector2 uv0) { _positions.Add(position); _colors.Add(color); _uvs.Add(uv0); }
		public void AddVert(Vector3 position, Color32 color, Vector2 uv0, Vector2 uv1) { AddVert(position, color, uv0); }
		public void AddVert(Vector3 position, Color32 color, Vector2 uv0, Vector2 uv1, Vector2 uv2, Vector2 uv3) { AddVert(position, color, uv0); }
		public void AddVert(Vector3 position, Color32 color, Vector2 uv0, Vector2 uv1, Vector3 normal, Vector3 tangent) { AddVert(position, color, uv0); }
		public void AddVert(Vector3 position, Color32 color, Vector2 uv0, Vector2 uv1, Vector3 normal, Vector4 tangent) { AddVert(position, color, uv0); }
		public void AddVert(Vertex v) { _positions.Add(v.position); _colors.Add(v.color); _uvs.Add(v.uv0); }
		public void AddTriangle(int idx0, int idx1, int idx2) { _indices.Add(idx0); _indices.Add(idx1); _indices.Add(idx2); }
		public void AddUIVertexQuad(Vertex[] verts) { }
		public void AddUIVertexStream(List<Vertex> verts, List<int> indices) { }
		public void AddUIVertexTriangleStream(List<Vertex> verts) { }
		public void FillMesh(Godot.Mesh mesh) { }
		public void GetUIVertexStream(List<Vertex> stream) { }
		public void PopulateUIVertex(ref Vertex vertex, int i) { }
		public void SetUIVertex(Vertex vertex, int i) { }
		public void Dispose() { }
	}

	[Serializable]
	public struct Vector3Round
	{
		public float value;
	}

	public partial class LayoutElement : ComponentBase, ILayoutElement, ILayoutIgnorer
	{
		public bool ignoreLayout { get; set; }
		public float minWidth { get; set; } = -1f;
		public float minHeight { get; set; } = -1f;
		public float preferredWidth { get; set; } = -1f;
		public float preferredHeight { get; set; } = -1f;
		public float flexibleWidth { get; set; } = -1f;
		public float flexibleHeight { get; set; } = -1f;
		public int layoutPriority { get; set; } = 1;

		public void CalculateLayoutInputHorizontal() { }
		public void CalculateLayoutInputVertical() { }
	}

	public abstract partial class LayoutGroup : ComponentBase, ILayoutElement, ILayoutGroup
	{
		public RectOffset padding { get; set; } = new RectOffset();
		public TextAnchor childAlignment { get; set; } = TextAnchor.UpperLeft;
		public float minWidth { get; set; }
		public float preferredWidth { get; set; }
		public float flexibleWidth { get; set; }
		public float minHeight { get; set; }
		public float preferredHeight { get; set; }
		public float flexibleHeight { get; set; }
		public int layoutPriority => 0;

		public virtual void CalculateLayoutInputHorizontal() { }
		public virtual void CalculateLayoutInputVertical() { }
		public virtual void SetLayoutHorizontal() { }
		public virtual void SetLayoutVertical() { }
	}

	public abstract partial class HorizontalOrVerticalLayoutGroup : LayoutGroup
	{
		public float spacing { get; set; }
		public bool childForceExpandWidth { get; set; } = true;
		public bool childForceExpandHeight { get; set; } = true;
		public bool childControlWidth { get; set; } = true;
		public bool childControlHeight { get; set; } = true;
		public bool childScaleWidth { get; set; }
		public bool childScaleHeight { get; set; }
		public bool reverseArrangement { get; set; }
	}

	public partial class HorizontalLayoutGroup : HorizontalOrVerticalLayoutGroup { }
	public partial class VerticalLayoutGroup : HorizontalOrVerticalLayoutGroup { }

	public partial class GridLayoutGroup : LayoutGroup
	{
		public Corner startCorner { get; set; } = Corner.UpperLeft;
		public Axis startAxis { get; set; } = Axis.Horizontal;
		public Vector2 cellSize { get; set; } = new Vector2(100f, 100f);
		public Vector2 spacing { get; set; } = Vector2.zero;
		public Constraint constraint { get; set; } = Constraint.Flexible;
		public int constraintCount { get; set; } = 2;

		public enum Corner { UpperLeft = 0, UpperRight = 1, LowerLeft = 2, LowerRight = 3 }
		public enum Axis { Horizontal = 0, Vertical = 1 }
		public enum Constraint { Flexible = 0, FixedColumnCount = 1, FixedRowCount = 2 }
	}

	public partial class ContentSizeFitter : ComponentBase, ILayoutSelfController
	{
		public FitMode horizontalFit { get; set; } = FitMode.Unconstrained;
		public FitMode verticalFit { get; set; } = FitMode.Unconstrained;

		public enum FitMode
		{
			Unconstrained = 0,
			MinSize = 1,
			PreferredSize = 2
		}

		public void SetLayoutHorizontal() { }
		public void SetLayoutVertical() { }
	}

	public partial class AspectRatioFitter : ComponentBase, ILayoutSelfController
	{
		public AspectMode aspectMode { get; set; } = AspectMode.None;
		public float aspectRatio { get; set; } = 1f;

		public enum AspectMode
		{
			None = 0,
			WidthControlsHeight = 1,
			HeightControlsWidth = 2,
			FitInParent = 3,
			EnvelopeParent = 4
		}

		public void SetLayoutHorizontal() { }
		public void SetLayoutVertical() { }
	}

	public partial class Mask : ComponentBase
	{
		public bool showMaskGraphic { get; set; } = true;
		public Graphic? graphic { get; set; }
	}

	public partial class RectMask2D : ComponentBase
	{
		public Vector4 padding { get; set; } = Vector4.zero;
		public Vector2Int softness { get; set; } = Vector2Int.zero;
	}

	public abstract partial class BaseMeshEffect : ComponentBase
	{
		public virtual void ModifyMesh(VertexHelper vh) { }
	}

	public partial class Shadow : BaseMeshEffect
	{
		public Color effectColor { get; set; } = new Color(0f, 0f, 0f, 0.5f);
		public Vector2 effectDistance { get; set; } = new Vector2(1f, -1f);
		public bool useGraphicAlpha { get; set; } = true;
	}

	public partial class Outline : Shadow { }

	public partial class PositionAsUV1 : BaseMeshEffect { }

	public static class LayoutRebuilder
	{
		public static void ForceRebuildLayoutImmediate(RectTransform layoutRoot) { }
		public static void MarkLayoutForRebuild(RectTransform rect) { }
	}

	public static class LayoutUtility
	{
		public static float GetMinWidth(RectTransform rect) => 0f;
		public static float GetPreferredWidth(RectTransform rect) => 100f;
		public static float GetFlexibleWidth(RectTransform rect) => 0f;
		public static float GetMinHeight(RectTransform rect) => 0f;
		public static float GetPreferredHeight(RectTransform rect) => 100f;
		public static float GetFlexibleHeight(RectTransform rect) => 0f;
		public static float GetLayoutProperty(RectTransform rect, Func<ILayoutElement, float> property, float defaultValue) => defaultValue;
	}

	public static class CanvasUpdateRegistry
	{
)UNITYSRC"
R"UNITYSRC(		public static void RegisterCanvasElementForLayoutRebuild(ICanvasElement element) { }
		public static void RegisterCanvasElementForGraphicRebuild(ICanvasElement element) { }
		public static void UnRegisterCanvasElementForRebuild(ICanvasElement element) { }
		public static bool IsRebuildingLayout() => false;
		public static bool IsRebuildingGraphics() => false;
		public static void PerformUpdate() { }
	}

	public interface ICanvasElement
	{
		void Rebuild(CanvasUpdate executing);
		RectTransform transform { get; }
		void LayoutComplete();
		void GraphicUpdateComplete();
		bool IsDestroyed();
	}

}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.UI/ScrollRect.cs)UNITYPATH", R"UNITYSRC(using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class ScrollRect : ComponentBase
	{
		public RectTransform? content { get; set; }
		public RectTransform? viewport { get; set; }
		public bool horizontal { get; set; } = true;
		public bool vertical { get; set; } = true;
		public MovementType movementType { get; set; } = MovementType.Elastic;
		public float elasticity { get; set; } = 0.1f;
		public bool inertia { get; set; } = true;
		public float decelerationRate { get; set; } = 0.135f;
		public float scrollSensitivity { get; set; } = 1f;
		public Scrollbar? horizontalScrollbar { get; set; }
		public Scrollbar? verticalScrollbar { get; set; }
		public float horizontalScrollbarSpacing { get; set; } = 0f;
		public float verticalScrollbarSpacing { get; set; } = 0f;
		public ScrollbarVisibility horizontalScrollbarVisibility { get; set; } = ScrollbarVisibility.AutoHide;
		public ScrollbarVisibility verticalScrollbarVisibility { get; set; } = ScrollbarVisibility.AutoHide;
		public RectTransform? viewRect => viewport;
		public Vector2 velocity { get; set; } = Vector2.zero;
		public Vector2 normalizedPosition { get; set; } = new Vector2(0f, 1f);

		public float horizontalNormalizedPosition
		{
			get => normalizedPosition.x;
			set => normalizedPosition = new Vector2(Mathf.Clamp01(value), normalizedPosition.y);
		}

		public float verticalNormalizedPosition
		{
			get => normalizedPosition.y;
			set => normalizedPosition = new Vector2(normalizedPosition.x, Mathf.Clamp01(value));
		}

		public ScrollRectEvent onValueChanged = new ScrollRectEvent();

		public void StopMovement() { }
		public void SetNormalizedPosition(float value, int axis)
		{
			if (axis == 0)
			{
				horizontalNormalizedPosition = value;
			}
			else
			{
				verticalNormalizedPosition = value;
			}
			onValueChanged.Invoke(normalizedPosition);
		}
		public void Rebuild(CanvasUpdate executing) { }
		public void LayoutComplete() { }
		public void GraphicUpdateComplete() { }

		public enum MovementType
		{
			Unrestricted = 0,
			Elastic = 1,
			Clamped = 2
		}

		public enum ScrollbarVisibility
		{
			Permanent = 0,
			AutoHide = 1,
			AutoHideAndExpandViewport = 2
		}

		[System.Serializable]
		public class ScrollRectEvent : UnityEvent<Vector2>
		{
		}
	}

	public enum CanvasUpdate
	{
		Prelayout = 0,
		Layout = 1,
		PostLayout = 2,
		PreRender = 3,
		LatePreRender = 4,
		MaxUpdateValue = 5
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.UI/Scrollbar.cs)UNITYPATH", R"UNITYSRC(using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class Scrollbar : Selectable
	{
		private float _value = 0f;

		public float value
		{
			get => _value;
			set
			{
				float clamped = Mathf.Clamp01(value);
				if (!Mathf.Approximately(_value, clamped))
				{
					_value = clamped;
					onValueChanged.Invoke(_value);
				}
			}
		}

		public float size { get; set; } = 0.2f;
		public int numberOfSteps { get; set; } = 0;
		public Direction direction { get; set; } = Direction.LeftToRight;
		public RectTransform? handleRect { get; set; }
		public ScrollEvent onValueChanged = new ScrollEvent();

		public void SetValueWithoutNotify(float input)
		{
			_value = Mathf.Clamp01(input);
		}

		public enum Direction
		{
			LeftToRight = 0,
			RightToLeft = 1,
			BottomToTop = 2,
			TopToBottom = 3
		}

		[System.Serializable]
		public class ScrollEvent : UnityEvent<float>
		{
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.UI/Slider.cs)UNITYPATH", R"UNITYSRC(using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class Slider : Selectable
	{
		private float _value = 0f;

		public float minValue { get; set; } = 0f;
		public float maxValue { get; set; } = 1f;
		public bool wholeNumbers { get; set; } = true;
		public Direction direction { get; set; } = Direction.LeftToRight;
		public SliderEvent onValueChanged = new SliderEvent();
		public RectTransform? fillRect { get; set; }
		public RectTransform? handleRect { get; set; }
		public Graphic? fillContainer { get; set; }
		public float normalizedValue
		{
			get => maxValue > minValue ? (_value - minValue) / (maxValue - minValue) : 0f;
			set => this.value = minValue + (maxValue - minValue) * Mathf.Clamp01(value);
		}

		public float value
		{
			get => _value;
			set
			{
				float clamped = Mathf.Clamp(value, minValue, maxValue);
				if (wholeNumbers)
				{
					clamped = Mathf.Round(clamped);
				}
				if (!Mathf.Approximately(_value, clamped))
				{
					_value = clamped;
					onValueChanged.Invoke(_value);
				}
			}
		}

		protected virtual void Set(float input, bool sendCallback = true)
		{
			float clamped = Mathf.Clamp(input, minValue, maxValue);
			if (wholeNumbers)
			{
				clamped = Mathf.Round(clamped);
			}
			if (_value != clamped)
			{
				_value = clamped;
				if (sendCallback)
				{
					onValueChanged.Invoke(_value);
				}
			}
		}

		public void SetValueWithoutNotify(float input)
		{
			Set(input, false);
		}

		public void SetDirection(Direction direction, bool includeRectLayouts)
		{
			this.direction = direction;
		}

		public enum Direction
		{
			LeftToRight = 0,
			RightToLeft = 1,
			BottomToTop = 2,
			TopToBottom = 3
		}

		[System.Serializable]
		public class SliderEvent : UnityEvent<float>
		{
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.UI/Toggle.cs)UNITYPATH", R"UNITYSRC(using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class Toggle : Selectable
	{
		private bool _isOn = false;

		public ToggleEvent onValueChanged = new ToggleEvent();
		public Graphic? graphic { get; set; }
		public ToggleGroup? group { get; set; }
		public ToggleTransition toggleTransition { get; set; } = ToggleTransition.Fade;

		public bool isOn
		{
			get => _isOn;
			set
			{
				if (_isOn != value)
				{
					_isOn = value;
					onValueChanged.Invoke(value);
				}
			}
		}

		public void SetIsOnWithoutNotify(bool value)
		{
			_isOn = value;
		}

		public void SetIsOnWithoutNotify(bool value, bool dummy)
		{
			_isOn = value;
		}

		public enum ToggleTransition
		{
			None = 0,
			Fade = 1
		}

		[System.Serializable]
		public class ToggleEvent : UnityEvent<bool>
		{
		}
	}

	public partial class ToggleGroup : ComponentBase
	{
		public bool allowSwitchOff { get; set; } = false;
		public void RegisterToggle(Toggle toggle) { }
		public void UnregisterToggle(Toggle toggle) { }
		public void NotifyToggleOn(Toggle toggle, bool sendCallback = true) { }
		public bool AnyTogglesOn() => false;
		public Toggle[] ActiveToggles() => new Toggle[0];
		public Toggle[] GetToggles() => new Toggle[0];
		public void SetAllTogglesOff(bool sendCallback = true) { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(UnityEngine.UI/UIVertex.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public struct UIVertex
	{
		public Vector3 position;
		public Vector3 normal;
		public Vector4 tangent;
		public Color32 color;
		public Vector4 uv0;
		public Vector4 uv1;
		public Vector4 uv2;
		public Vector4 uv3;

		private static UIVertex? _defaultValue;

		public static UIVertex simpleVert => new UIVertex
		{
			position = Vector3.zero,
			normal = Vector3.back,
			tangent = new Vector4(1f, 0f, 0f, -1f),
			color = new Color32(255, 255, 255, 255),
			uv0 = Vector4.zero,
			uv1 = Vector4.zero,
			uv2 = Vector4.zero,
			uv3 = Vector4.zero
		};

		public static UIVertex defaultValue
		{
			get
			{
				if (_defaultValue == null)
				{
					_defaultValue = simpleVert;
				}
				return _defaultValue.Value;
			}
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/Application.cs)UNITYPATH", R"UNITYSRC(using Godot;
using System;
using System.Collections.Generic;
using System.Threading.Tasks;
using UnityEngine;
using System.Globalization;
using System.Reflection;
using System.Text.Json;
using System.Text.Json.Serialization;

namespace UnityEngine
{
	public static class Application
	{
		public static Action<string, string, LogType> logMessageReceived;

		public static int targetFrameRate
		{
			get
			{
				return Engine.MaxFps;
			}

			set
			{
				Engine.MaxFps = value;
			}
		}


		public static string dataPath
		{
			get
			{
				Debug.Log("Application.dataPath not implemented");
				return "";
			}
		}


		public static string persistentDataPath
		{
			get
			{
				string baseFolder = System.Environment.GetFolderPath(System.Environment.SpecialFolder.MyDocuments);

				switch ( OS.GetName() )
				{
					case "X11":
						baseFolder += "/.local/share/";
						break;
					case "OSX":
						baseFolder += "/Library/Application Support/";
						break;
					case "Windows":
						baseFolder += @"\";
						break;
					default:
						Debug.Log("Application.persistentDataPath not implemented for " + OS.GetName());
						return baseFolder;
				}

				return baseFolder + ProjectSettings.GetSetting("application/config/name");
			}
		}


		public static RuntimePlatform platform
		{
			get
			{
				if ( Engine.IsEditorHint() )
				{
					switch ( OS.GetName() )
					{
						case "X11":
							return RuntimePlatform.LinuxEditor;
						case "OSX":
							return RuntimePlatform.OSXEditor;
						case "Windows":
							return RuntimePlatform.WindowsEditor;
					}
				}
				else
				{
					switch ( OS.GetName() )
					{
						case "X11":
							return RuntimePlatform.LinuxPlayer;
						case "OSX":
							return RuntimePlatform.OSXPlayer;
						case "Windows":
							return RuntimePlatform.WindowsPlayer;
						case "ANDROID":
							return RuntimePlatform.Android;
						case "IOS":
							return RuntimePlatform.IPhonePlayer;
					}
				}

				return RuntimePlatform.WindowsPlayer;
			}
		}


		public static bool isEditor { get { return Engine.IsEditorHint(); } }
		public static bool isPlaying { get { return true; } }


		public static void OpenURL(string url)
		{
			OS.ShellOpen(url);
		}


		public static void Quit()
		{
			UnityEngineAutoLoad.Instance.Quit();
		}

		public static string productName
		{
			get => (string)ProjectSettings.GetSetting("application/config/name");
		}

		public static bool runInBackground { get; set; } = true;
		public static bool isBatchMode { get; set; } = false;
		public static bool isFocusedWindow => true;
		public static event Action? quitting;

		internal static void NotifyQuitting()
		{
			quitting?.Invoke();
		}

		public static string companyName { get; set; } = "";
		public static string version { get; set; } = "1.0";
		public static string unityVersion => "2021.3.0f1"; // compat stub
		public static bool isFocused => true;
		public static bool isMobilePlatform => platform == RuntimePlatform.Android || platform == RuntimePlatform.IPhonePlayer;
		public static SystemLanguage systemLanguage => SystemLanguage.English;
		public static string streamingAssetsPath => "res://StreamingAssets";
		public static string temporaryCachePath => OS.GetCacheDir();
	}


	public enum RuntimePlatform
	{
		OSXEditor,
		OSXPlayer,
		WindowsPlayer,
		OSXDashboardPlayer,
		WindowsEditor = 7,
		IPhonePlayer,
		Android = 11,
		LinuxPlayer = 13,
		LinuxEditor = 16,
		WebGLPlayer,
		WSAPlayerX86 = 18,
		WSAPlayerX64 = 19,
		WSAPlayerARM = 20,
		TizenPlayer,
		PSP2,
		PS4,
		PSM,
		XboxOne,
		SamsungTVPlayer,
		WiiU = 30,
		tvOS,
		Switch
	}
}

namespace UnityEngine.UIElements
{
	public class VisualElement
	{
		public string name { get; set; } = "";
		public bool visible { get; set; } = true;
		public bool enabledSelf { get; set; } = true;
		public VisualElement? parent { get; set; }
		public void Add(VisualElement child) { }
		public void Remove(VisualElement child) { }
		public void Clear() { }
		public T? Q<T>() where T : VisualElement => null;
	}

	public partial class PanelSettings : ScriptableObject
	{
		public float scale { get; set; } = 1f;
	}

	public partial class UIDocument : MonoBehaviour
	{
		public VisualElement rootVisualElement { get; set; } = new VisualElement();
		public PanelSettings? panelSettings { get; set; }
	}

	public class UQueryExtensions
	{
	}
}

namespace Unity.VisualScripting
{
	public class FlowGraph { }
	public partial class ScriptGraphAsset : ScriptableObject { }
	public class StateGraph { }
	public class Variables
	{
		public object? this[string name]
		{
			get => null;
			set { }
		}
	}

	public static class VariablesExtensions
	{
	}

	[AttributeUsage(AttributeTargets.All)]
	public sealed class InspectableAttribute : Attribute { }
}

namespace Steamworks
{
	public struct SteamId : IEquatable<SteamId>
	{
		public ulong Value { get; set; }

		public SteamId(ulong value)
		{
			Value = value;
		}

		public bool IsValid => Value != 0;
		public override string ToString() => Value.ToString();
		public bool Equals(SteamId other) => Value == other.Value;
		public override bool Equals(object? obj) => obj is SteamId other && Equals(other);
		public override int GetHashCode() => Value.GetHashCode();
		public static implicit operator ulong(SteamId id) => id.Value;
		public static implicit operator SteamId(ulong id) => new SteamId(id);
		public static bool operator ==(SteamId a, SteamId b) => a.Value == b.Value;
		public static bool operator !=(SteamId a, SteamId b) => a.Value != b.Value;
	}

	public enum P2PSend
	{
		Unreliable = 0,
		UnreliableNoDelay = 1,
		Reliable = 2,
		ReliableWithBuffering = 3
	}

	public struct P2Packet
	{
		public SteamId SteamId { get; set; }
		public byte[] Data { get; set; }
	}

	public struct Friend
	{
		public SteamId Id { get; set; }
		public string Name { get; set; }
		public bool IsOnline { get; set; }
		public bool IsPlayingThisGame { get; set; }

		public Friend(ulong id)
		{
			Id = new SteamId(id);
			Name = "";
			IsOnline = false;
			IsPlayingThisGame = false;
		}

		public bool InviteToGame(string connectString) => false;
	}

	public static class SteamClient
	{
		public static bool IsValid => false;
		public static bool IsLoggedOn => false;
		public static string Name => "Player";
		public static SteamId SteamId => default;
		public static bool Init(uint appid, bool asyncCallbacks = true) => false;
		public static void Shutdown() { }
		public static void RunCallbacks() { }
	}

	public static class SteamFriends
	{
		public delegate void GameRichPresenceJoinRequested(Friend friend, string connect);

		public static event GameRichPresenceJoinRequested? OnGameRichPresenceJoinRequested;

		public static string GetPersonaName() => "";
		public static void SetRichPresence(string key, string value) { }
		public static void ClearRichPresence() { }
		public static IEnumerable<Friend> GetFriends() => Array.Empty<Friend>();
	}

	public static class SteamNetworking
	{
		public static event Action<SteamId>? OnP2PSessionRequest;

		public static bool AcceptP2PSessionWithUser(SteamId user) => false;
		public static bool CloseP2PSessionWithUser(SteamId user) => false;
		public static bool SendP2PPacket(SteamId steamId, byte[] data, int length, int channel, P2PSend sendType) => false;
		public static bool SendP2PPacket(SteamId steamId, byte[] data, int length, P2PSend sendType) => false;
		public static bool IsP2PPacketAvailable(int channel) => false;
		public static P2Packet? ReadP2PPacket(int channel) => null;
		public static bool ReadP2PPacket(byte[] buffer, out int length, out SteamId steamId, int channel)
		{
			length = 0;
			steamId = default;
			return false;
		}
	}

	public static class SteamMatchmaking
	{
		public static Task<Steamworks.Data.Lobby?> CreateLobbyAsync(int maxMembers = 100) => Task.FromResult<Steamworks.Data.Lobby?>(null);
		public static Task<Steamworks.Data.Lobby?> JoinLobbyAsync(SteamId lobbyId) => Task.FromResult<Steamworks.Data.Lobby?>(null);
)UNITYSRC"
R"UNITYSRC(		public static Task<Steamworks.Data.Lobby?> JoinLobbyAsync(ulong lobbyId) => Task.FromResult<Steamworks.Data.Lobby?>(null);
		public static Task<Steamworks.Data.Lobby[]> GetLobbiesAsync() => Task.FromResult(Array.Empty<Steamworks.Data.Lobby>());
	}
}

namespace Steamworks.Data
{
	public struct Lobby
	{
		public Steamworks.SteamId Id { get; set; }
		public Steamworks.SteamId Owner { get; set; }
		public string Name { get; set; }
		public int MaxMembers { get; set; }
		public int MemberCount { get; set; }

		public Lobby()
		{
			Id = default;
			Owner = default;
			Name = "";
			MaxMembers = 4;
			MemberCount = 0;
		}

		public void Leave() { }
		public void Join() { }
		public void Open() { }
		public void SetFriendsOnly() { }
		public void SetPublic() { }
		public void SetPrivate() { }
		public void SetJoinable(bool joinable) { }
		public void SetData(string key, string value) { }
		public void SetData(string key, string value, int maxBytes) { }
		public string GetData(string key) => "";
		public bool GetData(string key, out string value)
		{
			value = "";
			return false;
		}
		public void Refresh() { }
	}

	public struct SteamIdData
	{
	}
}

namespace NAudio.Wave
{
	public enum PlaybackState
	{
		Stopped = 0,
		Playing = 1,
		Paused = 2
	}

	public interface IWaveProvider
	{
		WaveFormat WaveFormat { get; }
	}

	public interface IWavePlayer : IDisposable
	{
		PlaybackState PlaybackState { get; }
		void Init(IWaveProvider waveProvider);
		void Play();
		void Pause();
		void Stop();
	}

	public class WaveFormat
	{
		public int SampleRate { get; set; } = 44100;
		public int Channels { get; set; } = 2;
		public int BitsPerSample { get; set; } = 32;
		public int AverageBytesPerSecond => SampleRate * Channels * (BitsPerSample / 8);
		public int BlockAlign => Channels * (BitsPerSample / 8);

		public static WaveFormat CreateIeeeFloatWaveFormat(int sampleRate, int channels)
		{
			return new WaveFormat { SampleRate = sampleRate, Channels = channels, BitsPerSample = 32 };
		}
	}

	public class WaveOutEvent : IWavePlayer
	{
		public int DesiredLatency { get; set; } = 100;
		public int NumberOfBuffers { get; set; } = 2;
		public WaveFormat? OutputWaveFormat { get; private set; }
		public PlaybackState PlaybackState { get; private set; } = PlaybackState.Stopped;

		public void Init(IWaveProvider waveProvider)
		{
			OutputWaveFormat = waveProvider?.WaveFormat;
		}

		public void Play()
		{
			PlaybackState = PlaybackState.Playing;
		}

		public void Pause()
		{
			PlaybackState = PlaybackState.Paused;
		}

		public void Stop()
		{
			PlaybackState = PlaybackState.Stopped;
		}

		public void Dispose()
		{
			Stop();
		}
	}

	public class BufferedWaveProvider : IWaveProvider
	{
		private readonly List<byte> _buffer = new List<byte>();

		public WaveFormat WaveFormat { get; }
		public bool DiscardOnBufferOverflow { get; set; }
		public int BufferLength { get; set; } = 65536;
		public int BufferedBytes => _buffer.Count;
		public int BufferDuration => 0;

		public BufferedWaveProvider(WaveFormat waveFormat)
		{
			WaveFormat = waveFormat ?? new WaveFormat();
		}

		public void AddSamples(byte[] buffer, int offset, int count)
		{
			if (buffer == null || count <= 0)
			{
				return;
			}
			int available = Math.Max(0, BufferLength - _buffer.Count);
			int toCopy = Math.Min(available, count);
			for (int i = 0; i < toCopy; i++)
			{
				_buffer.Add(buffer[offset + i]);
			}
		}

		public int Read(byte[] buffer, int offset, int count)
		{
			if (buffer == null || count <= 0 || _buffer.Count == 0)
			{
				return 0;
			}
			int toRead = Math.Min(count, _buffer.Count);
			_buffer.CopyTo(0, buffer, offset, toRead);
			_buffer.RemoveRange(0, toRead);
			return toRead;
		}

		public void ClearBuffer()
		{
			_buffer.Clear();
		}
	}

	public class WaveFileReader : IDisposable
	{
		public WaveFormat WaveFormat { get; } = new WaveFormat();
		public long Length => 0;
		public void Dispose() { }
	}
}

namespace UnityEngine
{
	public enum AudioSpeakerMode
	{
		Raw = 0,
		Mono = 1,
		Stereo = 2,
		Quad = 3,
		Surround = 4,
		Mode5point1 = 5,
		Mode7point1 = 6,
		Prologic = 7
	}

	public struct AudioConfiguration
	{
		public AudioSpeakerMode speakerMode;
		public int dspBufferSize;
		public int sampleRate;
		public int numRealVoices;
		public int numVirtualVoices;
	}

	public static class AudioSettings
	{
		public static int outputSampleRate { get; set; } = 44100;
		public static AudioSpeakerMode speakerMode { get; set; } = AudioSpeakerMode.Stereo;
		public static double dspTime => Time.unscaledTimeAsDouble;

		public static AudioConfiguration GetConfiguration()
		{
			return new AudioConfiguration
			{
				speakerMode = speakerMode,
				dspBufferSize = 1024,
				sampleRate = outputSampleRate,
				numRealVoices = 32,
				numVirtualVoices = 512
			};
		}

		public static bool Reset(AudioConfiguration config)
		{
			if (config.sampleRate > 0)
			{
				outputSampleRate = config.sampleRate;
			}
			speakerMode = config.speakerMode;
			return true;
		}
	}
}

namespace UnityEngine
{
	public static class ColorUtility
	{
		public static bool TryParseHtmlString(string htmlString, out Color color)
		{
			color = Color.white;
			if (string.IsNullOrEmpty(htmlString))
			{
				return false;
			}
			string value = htmlString.Trim();
			if (value.StartsWith("#"))
			{
				value = value.Substring(1);
			}
			if (value.Length == 3)
			{
				value = new string(new[] { value[0], value[0], value[1], value[1], value[2], value[2] });
			}
			else if (value.Length == 4)
			{
				value = new string(new[] { value[0], value[0], value[1], value[1], value[2], value[2], value[3], value[3] });
			}
			if (value.Length != 6 && value.Length != 8)
			{
				return false;
			}
			if (!byte.TryParse(value.Substring(0, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out byte r)
				|| !byte.TryParse(value.Substring(2, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out byte g)
				|| !byte.TryParse(value.Substring(4, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out byte b))
			{
				return false;
			}
			byte a = 255;
			if (value.Length == 8
				&& !byte.TryParse(value.Substring(6, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out a))
			{
				return false;
			}
			color = new Color(r / 255f, g / 255f, b / 255f, a / 255f);
			return true;
		}

		public static string ToHtmlStringRGB(Color color)
		{
			return $"{ToByte(color.r):X2}{ToByte(color.g):X2}{ToByte(color.b):X2}";
		}

		public static string ToHtmlStringRGBA(Color color)
		{
			return $"{ToByte(color.r):X2}{ToByte(color.g):X2}{ToByte(color.b):X2}{ToByte(color.a):X2}";
		}

		private static byte ToByte(float value)
		{
			return (byte)Math.Clamp((int)Math.Round(value * 255f), 0, 255);
		}
	}
}

namespace UnityEngine
{
	public class Display
	{
		private static readonly List<Display> _displays = new List<Display>();

		public static Display main
		{
			get
			{
				if (_displays.Count == 0)
				{
					_displays.Add(new Display(0));
				}
				return _displays[0];
			}
		}

		public static Display[] displays => new[] { main };

		public int displayIndex { get; }

		public Display() : this(0) { }

		internal Display(int index)
		{
			displayIndex = index;
		}

		public int systemWidth
		{
			get
			{
				Godot.Vector2I size = DisplayServer.ScreenGetSize(displayIndex);
				return size.X > 0 ? size.X : GetViewportWidth();
			}
		}

		public int systemHeight
		{
			get
			{
				Godot.Vector2I size = DisplayServer.ScreenGetSize(displayIndex);
				return size.Y > 0 ? size.Y : GetViewportHeight();
			}
		}

		public int renderingWidth => GetViewportWidth();
		public int renderingHeight => GetViewportHeight();

		public RectInt systemExtents => new RectInt(0, 0, systemWidth, systemHeight);
		public bool active => displayIndex == 0;

		public void Activate() { }
		public void SetRenderingResolution(int w, int h) { }
		public void SetParams(int width, int height, int x, int y) { }

		private static int GetViewportWidth()
)UNITYSRC"
R"UNITYSRC(		{
			return UnityEngineAutoLoad.Instance?.GetViewport()?.GetVisibleRect().Size.X is float w && w > 0 ? (int)w : 1280;
		}

		private static int GetViewportHeight()
		{
			return UnityEngineAutoLoad.Instance?.GetViewport()?.GetVisibleRect().Size.Y is float h && h > 0 ? (int)h : 720;
		}
	}
}

namespace UnityEngine
{
	[System.Flags]
	public enum EventModifiers
	{
		None = 0,
		Shift = 1,
		Control = 2,
		Alt = 4,
		Command = 8,
		Numeric = 16,
		CapsLock = 32,
		FunctionKey = 64
	}

	/// <summary>
	/// Lightweight immediate-mode GUI event for IMGUI scripts. Reads the
	/// current Godot input state lazily so patterns such as
	/// GameInput checking Event.current.type/button work at runtime.
	/// </summary>
	public class Event
	{
		private static Event? _current;

		public static Event current => _current ??= new Event();

		public EventType type { get; set; } = EventType.Layout;
		public Vector2 mousePosition { get; set; } = Vector2.zero;
		public Vector2 delta { get; set; } = Vector2.zero;
		public int button { get; set; }
		public int clickCount { get; set; }
		public KeyCode keyCode { get; set; } = KeyCode.None;
		public char character { get; set; }
		public string? commandName { get; set; }
		public EventModifiers modifiers { get; set; }
		public bool shift => (modifiers & EventModifiers.Shift) != 0;
		public bool control => (modifiers & EventModifiers.Control) != 0;
		public bool alt => (modifiers & EventModifiers.Alt) != 0;
		public bool command => (modifiers & EventModifiers.Command) != 0;
		public bool isKey => type == EventType.KeyDown || type == EventType.KeyUp;
		public bool isMouse => type == EventType.MouseDown || type == EventType.MouseUp
			|| type == EventType.MouseMove || type == EventType.MouseDrag;
		public bool isScrollWheel => type == EventType.ScrollWheel;
		public bool used { get; private set; }

		public void Use()
		{
			used = true;
			type = EventType.Used;
		}

		public static Event KeyboardEvent(string key) => new Event { type = EventType.KeyDown };
		public static bool PopEvent(Event outEvent) => false;
		public static bool KeyboardEvent(KeyCode key) => false;

		public static void RefreshInput()
		{
			Event e = current;
			e.used = false;
			Vector2 mouse = (Vector2)(Input.mousePosition);
			e.mousePosition = new Vector2(mouse.x, Screen.height - mouse.y);
			if (Input.GetMouseButtonDown(0))
			{
				e.type = EventType.MouseDown;
				e.button = 0;
			}
			else if (Input.GetMouseButtonUp(0))
			{
				e.type = EventType.MouseUp;
				e.button = 0;
			}
			else if (Input.GetMouseButtonDown(1))
			{
				e.type = EventType.MouseDown;
				e.button = 1;
			}
			else if (Input.GetMouseButtonUp(1))
			{
				e.type = EventType.MouseUp;
				e.button = 1;
			}
			else
			{
				e.type = EventType.Layout;
				e.button = 0;
			}
		}
	}
}

namespace UnityEngine
{
	/// <summary>Layout option passed to GUILayout controls (stub).</summary>
	public class GUILayoutOption
	{
		internal GUILayoutOption() { }
	}

	public static class GUILayout
	{
		public static GUILayoutOption Width(float width) => new GUILayoutOption();
		public static GUILayoutOption Height(float height) => new GUILayoutOption();
		public static GUILayoutOption MinWidth(float minWidth) => new GUILayoutOption();
		public static GUILayoutOption MaxWidth(float maxWidth) => new GUILayoutOption();
		public static GUILayoutOption MinHeight(float minHeight) => new GUILayoutOption();
		public static GUILayoutOption MaxHeight(float maxHeight) => new GUILayoutOption();
		public static GUILayoutOption ExpandWidth(bool expand) => new GUILayoutOption();
		public static GUILayoutOption ExpandHeight(bool expand) => new GUILayoutOption();

		public static void BeginArea(Rect screenRect) { }
		public static void BeginArea(Rect screenRect, string? text) { }
		public static void BeginArea(Rect screenRect, Texture? image) { }
		public static void BeginArea(Rect screenRect, GUIStyle? style) { }
		public static void BeginArea(Rect screenRect, GUIContent? content, GUIStyle? style) { }
		public static void EndArea() { }

		public static void BeginHorizontal(params GUILayoutOption[] options) { }
		public static void BeginHorizontal(GUIStyle? style, params GUILayoutOption[] options) { }
		public static void BeginHorizontal(GUIContent? content, GUIStyle? style, params GUILayoutOption[] options) { }
		public static void EndHorizontal() { }

		public static void BeginVertical(params GUILayoutOption[] options) { }
		public static void BeginVertical(GUIStyle? style, params GUILayoutOption[] options) { }
		public static void EndVertical() { }

		public static void BeginScrollView(Vector2 scrollPosition, params GUILayoutOption[] options) { }
		public static Vector2 BeginScrollView(Vector2 scrollPosition, bool alwaysShowHorizontal, bool alwaysShowVertical, params GUILayoutOption[] options) => scrollPosition;
		public static void EndScrollView() { }

		public static void Label(string text, params GUILayoutOption[] options) { }
		public static void Label(string text, GUIStyle? style, params GUILayoutOption[] options) { }
		public static void Label(Texture? image, params GUILayoutOption[] options) { }
		public static void Label(GUIContent? content, params GUILayoutOption[] options) { }
		public static void Label(GUIContent? content, GUIStyle? style, params GUILayoutOption[] options) { }

		public static void Box(string text, params GUILayoutOption[] options) { }
		public static void Box(string text, GUIStyle? style, params GUILayoutOption[] options) { }
		public static void Box(Texture? image, params GUILayoutOption[] options) { }
		public static void Box(GUIContent? content, params GUILayoutOption[] options) { }
		public static void Box(GUIContent? content, GUIStyle? style, params GUILayoutOption[] options) { }

		public static bool Button(string text, params GUILayoutOption[] options) => false;
		public static bool Button(string text, GUIStyle? style, params GUILayoutOption[] options) => false;
		public static bool Button(Texture? image, params GUILayoutOption[] options) => false;
		public static bool Button(GUIContent? content, params GUILayoutOption[] options) => false;
		public static bool Button(GUIContent? content, GUIStyle? style, params GUILayoutOption[] options) => false;

		public static bool Toggle(bool value, string text, params GUILayoutOption[] options) => value;
		public static bool Toggle(bool value, string text, GUIStyle? style, params GUILayoutOption[] options) => value;
		public static bool Toggle(bool value, GUIContent? content, params GUILayoutOption[] options) => value;

		public static void Space(float pixels) { }
		public static void FlexibleSpace() { }

		public static float HorizontalSlider(float value, float leftValue, float rightValue, params GUILayoutOption[] options) => value;
		public static float HorizontalSlider(float value, float leftValue, float rightValue, GUIStyle? style, params GUILayoutOption[] options) => value;
		public static float VerticalSlider(float value, float topValue, float bottomValue, params GUILayoutOption[] options) => value;
		public static float VerticalSlider(float value, float topValue, float bottomValue, GUIStyle? style, params GUILayoutOption[] options) => value;

		public static float HorizontalScrollbar(float value, float size, float leftValue, float rightValue, params GUILayoutOption[] options) => value;
		public static float VerticalScrollbar(float value, float size, float topValue, float bottomValue, params GUILayoutOption[] options) => value;

		public static string TextField(string text, params GUILayoutOption[] options) => text;
		public static string TextField(string text, GUIStyle? style, params GUILayoutOption[] options) => text;
		public static string TextArea(string text, params GUILayoutOption[] options) => text;
		public static string TextArea(string text, GUIStyle? style, params GUILayoutOption[] options) => text;
		public static string PasswordField(string password, params GUILayoutOption[] options) => password;

)UNITYSRC"
R"UNITYSRC(		public static void BeginToolbar(params GUILayoutOption[] options) { }
		public static void EndToolbar() { }
		public static bool Toolbar(int selected, string[] texts, params GUILayoutOption[] options) => selected != 0;
		public static int Toolbar(int selected, GUIContent[] contents, params GUILayoutOption[] options) => selected;

		public static void BeginScrollView(Rect position, Vector2 scrollPosition, Rect viewRect) { }
	}
}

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

namespace UnityEngine
{
	public static class ScreenCapture
	{
		public static void CaptureScreenshot(string filename)
		{
			CaptureScreenshot(filename, 1);
		}

		public static void CaptureScreenshot(string filename, int superSize)
		{
			try
			{
				Texture2D? tex = CaptureScreenshotAsTexture(superSize);
				if (tex == null)
				{
					return;
				}
				string path = filename.StartsWith("res://") || filename.StartsWith("user://")
					? ProjectSettings.GlobalizePath(filename)
					: filename;
				string? directory = System.IO.Path.GetDirectoryName(path);
				if (!string.IsNullOrEmpty(directory))
				{
					System.IO.Directory.CreateDirectory(directory);
				}
				Image? image = tex.godotTex?.GetImage();
				if (image != null)
				{
					image.SavePng(path);
				}
			}
			catch (Exception e)
			{
				Debug.LogWarning($"ScreenCapture.CaptureScreenshot failed: {e.Message}");
			}
		}

		public static Texture2D CaptureScreenshotAsTexture()
		{
			return CaptureScreenshotAsTexture(1);
		}

		public static Texture2D CaptureScreenshotAsTexture(int superSize)
		{
			try
			{
				Viewport? viewport = UnityEngineAutoLoad.Instance?.GetViewport();
				Godot.Texture2D? viewportTexture = viewport?.GetTexture();
				if (viewportTexture != null)
				{
					Image? image = viewportTexture.GetImage();
					if (image != null)
					{
						if (superSize > 1)
						{
							image.Resize(image.GetWidth() * superSize, image.GetHeight() * superSize, Image.Interpolation.Bilinear);
						}
						return new Texture2D(ImageTexture.CreateFromImage(image));
					}
				}
			}
			catch (Exception e)
			{
				Debug.LogWarning($"ScreenCapture.CaptureScreenshotAsTexture failed: {e.Message}");
			}
			int size = Math.Max(1, superSize);
			return new Texture2D(size, size);
		}

		public static void CaptureScreenshotIntoRenderTexture(RenderTexture renderTexture)
		{
			CaptureScreenshotIntoRenderTexture(renderTexture, 1);
		}

		public static void CaptureScreenshotIntoRenderTexture(RenderTexture renderTexture, int superSize)
		{
			if (renderTexture == null)
			{
				return;
			}
			try
			{
				Viewport? viewport = UnityEngineAutoLoad.Instance?.GetViewport();
				Godot.Texture2D? viewportTexture = viewport?.GetTexture();
				if (viewportTexture != null)
				{
					renderTexture.SetSourceTexture(viewportTexture);
				}
			}
			catch (Exception e)
			{
				Debug.LogWarning($"ScreenCapture.CaptureScreenshotIntoRenderTexture failed: {e.Message}");
			}
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/Cursor.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	public enum CursorMode
	{
		Auto = 0,
		ForceSoftware = 1
	}

	public static class Cursor
	{
		private static bool _visible = true;

		public static CursorLockMode lockState
		{
			get
			{
				if (!_visible)
				{
					return CursorLockMode.Locked;
				}
				return Godot.Input.MouseMode == Godot.Input.MouseModeEnum.Confined ? CursorLockMode.Confined : CursorLockMode.None;
			}
			set
			{
				switch (value)
				{
					case CursorLockMode.Locked:
						_visible = false;
						Godot.Input.MouseMode = Godot.Input.MouseModeEnum.Captured;
						break;
					case CursorLockMode.Confined:
						_visible = true;
						Godot.Input.MouseMode = Godot.Input.MouseModeEnum.Confined;
						break;
					default:
						_visible = true;
						Godot.Input.MouseMode = Godot.Input.MouseModeEnum.Visible;
						break;
				}
			}
		}

		public static bool visible
		{
			get => _visible;
			set
			{
				_visible = value;
				if (!value)
				{
					Godot.Input.MouseMode = Godot.Input.MouseModeEnum.Captured;
				}
				else if (Godot.Input.MouseMode == Godot.Input.MouseModeEnum.Captured)
				{
					Godot.Input.MouseMode = Godot.Input.MouseModeEnum.Visible;
				}
			}
		}

		public static void SetCursor(Texture2D? texture, Vector2 hotspot, CursorMode cursorMode)
		{
			Godot.Texture2D? godotTexture = texture;
			if (godotTexture != null)
			{
				Godot.Input.SetCustomMouseCursor(godotTexture, Godot.Input.CursorShape.Arrow, new Godot.Vector2(hotspot.x, hotspot.y));
			}
			else
			{
				Godot.Input.SetCustomMouseCursor(null);
			}
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/GUI.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	public enum ScaleMode
	{
		StretchToFill = 0,
		ScaleAndCrop = 1,
		ScaleToFit = 2
	}

	public static class GUI
	{
		public static GUISkin skin = new GUISkin();
		public static int depth;
		public static Color color = Color.white;
		public static Color backgroundColor = Color.white;
		public static Color contentColor = Color.white;
		public static Matrix4x4 matrix = Matrix4x4.identity;
		public static bool enabled = true;

		public static void BeginGroup(Rect rect) { }
		public static void BeginGroup(Rect rect, GUIStyle? style) { }
		public static void BeginGroup(Rect rect, string? text) { }
		public static void BeginGroup(Rect rect, Texture? image) { }
		public static void BeginGroup(Rect rect, GUIContent? content, GUIStyle? style) { }
		public static void EndGroup() { }

		public static bool Button(Rect rect, string content) => false;
		public static bool Button(Rect rect, string content, GUIStyle style) => false;
		public static bool Button(Rect rect, Texture image) => false;
		public static bool Button(Rect rect, Texture image, GUIStyle style) => false;
		public static bool Button(Rect rect, GUIContent content) => false;
		public static bool Button(Rect rect, GUIContent content, GUIStyle style) => false;
		public static bool Button(Rect rect, GUIContent content, GUIStyle style, bool dummy) => false;

		public static bool Toggle(Rect rect, bool value, string content) => false;
		public static bool Toggle(Rect rect, bool value, string content, GUIStyle style) => false;
		public static bool Toggle(Rect rect, bool value, GUIContent content, GUIStyle style) => false;
		public static bool Toggle(Rect rect, bool value, Texture image, GUIStyle style) => false;

		public static void Label(Rect rect, string text) { }
		public static void Label(Rect rect, string text, GUIStyle style) { }
		public static void Label(Rect rect, Texture image) { }
		public static void Label(Rect rect, Texture image, GUIStyle style) { }
		public static void Label(Rect rect, GUIContent content) { }
		public static void Label(Rect rect, GUIContent content, GUIStyle style) { }

		public static void Box(Rect rect, string text) { }
		public static void Box(Rect rect, string text, GUIStyle style) { }
		public static void Box(Rect rect, Texture image) { }
		public static void Box(Rect rect, Texture image, GUIStyle style) { }
		public static void Box(Rect rect, GUIContent content) { }
		public static void Box(Rect rect, GUIContent content, GUIStyle style) { }

		public static void DrawTexture(Rect position, Texture image) { }
		public static void DrawTexture(Rect position, Texture image, ScaleMode scaleMode) { }
		public static void DrawTexture(Rect position, Texture image, ScaleMode scaleMode, bool alphaBlend) { }
		public static void DrawTexture(Rect position, Texture image, ScaleMode scaleMode, bool alphaBlend, float imageAspect) { }
		public static void DrawTexture(Rect position, Texture image, ScaleMode scaleMode, bool alphaBlend, float imageAspect, Color color, float borderWidth, float borderRadius) { }
		public static void DrawTexture(Rect position, Texture image, ScaleMode scaleMode, bool alphaBlend, float imageAspect, Color color, Vector4 borderWidths, Vector4 borderRadiuses) { }
		public static void DrawTexture(Rect position, Texture image, ScaleMode scaleMode, bool alphaBlend, float imageAspect, Color color, Vector4 borderWidths, Vector4 borderRadiuses, bool drawSmoothCorners) { }
		public static void DrawTextureWithTexCoords(Rect position, Texture image, Rect texCoords) { }
		public static void DrawTextureWithTexCoords(Rect position, Texture image, Rect texCoords, bool alphaBlend) { }

		public static Vector2 BeginScrollView(Rect position, Vector2 scrollPosition, Rect viewRect) => scrollPosition;
		public static Vector2 BeginScrollView(Rect position, Vector2 scrollPosition, Rect viewRect, bool alwaysShowHorizontal, bool alwaysShowVertical) => scrollPosition;
		public static Vector2 BeginScrollView(Rect position, Vector2 scrollPosition, Rect viewRect, GUIStyle? horizontalScrollbar, GUIStyle? verticalScrollbar) => scrollPosition;
		public static Vector2 BeginScrollView(Rect position, Vector2 scrollPosition, Rect viewRect, bool alwaysShowHorizontal, bool alwaysShowVertical, GUIStyle? horizontalScrollbar, GUIStyle? verticalScrollbar) => scrollPosition;
		public static void EndScrollView() { }
		public static void EndScrollView(bool handleScrollWheel) { }

		public static string TextField(Rect rect, string text) => text;
		public static string TextField(Rect rect, string text, GUIStyle style) => text;
		public static string TextField(Rect rect, string text, int maxLength) => text;
		public static string TextField(Rect rect, string text, int maxLength, GUIStyle style) => text;

		public static string TextArea(Rect rect, string text) => text;
		public static string TextArea(Rect rect, string text, GUIStyle style) => text;

		public static string PasswordField(Rect rect, string password) => password;
		public static string PasswordField(Rect rect, string password, GUIStyle style) => password;

		public static float HorizontalSlider(Rect rect, float value, float leftValue, float rightValue) => value;
		public static float HorizontalSlider(Rect rect, float value, float leftValue, float rightValue, GUIStyle style) => value;
		public static float VerticalSlider(Rect rect, float value, float topValue, float bottomValue, GUIStyle style) => value;
		public static float VerticalScrollbar(Rect rect, float value, float size, float topValue, float bottomValue) => value;
		public static float VerticalScrollbar(Rect rect, float value, float size, float topValue, float bottomValue, GUIStyle style) => value;
		public static float HorizontalScrollbar(Rect rect, float value, float size, float leftValue, float rightValue) => value;
		public static float HorizontalScrollbar(Rect rect, float value, float size, float leftValue, float rightValue, GUIStyle style) => value;

		public static void FocusControl(string name) { }
		public static void SetNextControlName(string name) { }
		public static string GetNameOfFocusedControl() => "";
		public static void Unfocus() { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/Gizmos.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Editor gizmo drawing calls. Redot has no direct equivalent during play,
	/// so these are no-ops that preserve the API for converted scripts.
	/// </summary>
	public static class Gizmos
	{
		public static Color color { get; set; } = Color.white;
		public static Matrix4x4 matrix { get; set; } = Matrix4x4.identity;

		public static void DrawLine(Vector3 from, Vector3 to) { }
		public static void DrawRay(Vector3 from, Vector3 direction) { }
		public static void DrawRay(Ray ray) { }
		public static void DrawRay(Ray ray, float distance) { }
		public static void DrawSphere(Vector3 center, float radius) { }
		public static void DrawWireSphere(Vector3 center, float radius) { }
		public static void DrawCube(Vector3 center, Vector3 size) { }
		public static void DrawWireCube(Vector3 center, Vector3 size) { }
		public static void DrawMesh(Mesh mesh, Vector3 position) { }
		public static void DrawMesh(Mesh mesh, Vector3 position, Quaternion rotation) { }
		public static void DrawMesh(Mesh mesh, Vector3 position, Quaternion rotation, Vector3 scale) { }
		public static void DrawWireMesh(Mesh mesh, Vector3 position) { }
		public static void DrawWireMesh(Mesh mesh, Vector3 position, Quaternion rotation) { }
		public static void DrawWireMesh(Mesh mesh, Vector3 position, Quaternion rotation, Vector3 scale) { }
		public static void DrawIcon(Vector3 center, string name, bool allowScaling = true) { }
		public static void DrawFrustum(Vector3 center, float fov, float maxRange, float minRange, float aspect) { }
		public static void DrawGUITexture(Rect screenRect, Texture texture) { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/Graphics.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	/// <summary>
	/// Graphics compatibility API. Godot does not run Unity's OnRenderImage
	/// callback pipeline, so these entry points validate and record render
	/// target copies instead of issuing immediate-mode draw calls.
	/// </summary>
	public static class Graphics
	{
		public static void Blit(Texture source, RenderTexture dest)
		{
			Blit(source, dest, null, -1);
		}

		public static void Blit(Texture source, RenderTexture dest, Vector2 scale, Vector2 offset)
		{
			Blit(source, dest, null, -1);
		}

		public static void Blit(Texture source, RenderTexture dest, Material? mat, int pass = -1)
		{
			if (dest != null && source != null)
			{
				dest.Create();
				Godot.Texture2D? sourceTex = source.godotTex;
				if (sourceTex != null && dest.godotTex is Godot.ImageTexture imageTexture)
				{
					imageTexture.Update(sourceTex.GetImage());
				}
			}
		}

		public static void Blit(Texture source, Material mat, int pass = -1) { }
		public static void Blit(Texture source, RenderTexture dest, int sourceDepthSlice, int destDepthSlice) { Blit(source, dest); }
		public static void Blit(Texture source, RenderTexture dest, Material mat, int sourceDepthSlice, int destDepthSlice) { Blit(source, dest, mat); }
		public static void Blit(Texture source, RenderTexture dest, Vector2 scale, Vector2 offset, Material mat, int pass = -1) { Blit(source, dest, mat, pass); }

		public static void CopyTexture(Texture src, Texture dst) { }
		public static void CopyTexture(Texture src, int srcElement, Texture dst, int dstElement) { }
		public static void CopyTexture(Texture src, int srcElement, int srcMip, Texture dst, int dstElement, int dstMip) { }
		public static void CopyTexture(Texture src, int srcElement, int srcMip, int srcX, int srcY, int srcWidth, int srcHeight, Texture dst, int dstElement, int dstMip, int dstX, int dstY) { }

		public static void ClearRandomWriteTargets() { }
		public static void SetRenderTarget(RenderTexture? rt) { RenderTexture.active = rt; }
		public static void SetRenderTarget(RenderTexture? rt, int mipLevel) { RenderTexture.active = rt; }
		public static void SetRenderTarget(RenderTexture? rt, int mipLevel, CubemapFace face) { RenderTexture.active = rt; }
		public static void DrawMesh(Mesh mesh, Vector3 position, Quaternion rotation, Material material, int layer) { }
		public static void DrawMesh(Mesh mesh, Vector3 position, Quaternion rotation, Material material, int layer, Camera? camera, int submeshIndex = 0, MaterialPropertyBlock? properties = null, bool castShadows = true, bool receiveShadows = true, bool useLightProbes = true) { }
		public static void DrawMeshNow(Mesh mesh, Vector3 position, Quaternion rotation) { }
		public static void DrawMeshNow(Mesh mesh, Matrix4x4 matrix, int materialIndex) { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/Hash128.cs)UNITYPATH", R"UNITYSRC(using System.Runtime.CompilerServices;
using UnityEngine.Scripting;

namespace UnityEngine
{
	[UsedByNativeCode]
	public struct Hash128
	{
		//
		// Fields
		//
		private uint m_u32_0;

		private uint m_u32_1;

		private uint m_u32_2;

		private uint m_u32_3;

		//
		// Properties
		//
		public bool isValid {
			get {
				return this.m_u32_0 != 0u || this.m_u32_1 != 0u || this.m_u32_2 != 0u || this.m_u32_3 != 0u;
			}
		}

		//
		// Constructors
		//
		public Hash128 (uint u32_0, uint u32_1, uint u32_2, uint u32_3)
		{
			this.m_u32_0 = u32_0;
			this.m_u32_1 = u32_1;
			this.m_u32_2 = u32_2;
			this.m_u32_3 = u32_3;
		}

		//
		// Static Methods
		//
		[GeneratedByOldBindingsGenerator]
		[MethodImpl (MethodImplOptions.InternalCall)]
		private static extern void INTERNAL_CALL_Parse (string hashString, out Hash128 value);

		[GeneratedByOldBindingsGenerator]
		[MethodImpl (MethodImplOptions.InternalCall)]
		internal static extern string Internal_Hash128ToString (uint d0, uint d1, uint d2, uint d3);

		public static Hash128 Parse (string hashString)
		{
			Hash128 result;
			Hash128.INTERNAL_CALL_Parse (hashString, out result);
			return result;
		}

		//
		// Methods
		//
		public override bool Equals (object obj)
		{
			return obj is Hash128 && this == (Hash128)obj;
		}

		public override int GetHashCode ()
		{
			return this.m_u32_0.GetHashCode () ^ this.m_u32_1.GetHashCode () ^ this.m_u32_2.GetHashCode () ^ this.m_u32_3.GetHashCode ();
		}

		public override string ToString ()
		{
			return Hash128.Internal_Hash128ToString (this.m_u32_0, this.m_u32_1, this.m_u32_2, this.m_u32_3);
		}

		//
		// Operators
		//
		public static bool operator == (Hash128 hash1, Hash128 hash2)
		{
			return hash1.m_u32_0 == hash2.m_u32_0 && hash1.m_u32_1 == hash2.m_u32_1 && hash1.m_u32_2 == hash2.m_u32_2 && hash1.m_u32_3 == hash2.m_u32_3;
		}

		public static bool operator != (Hash128 hash1, Hash128 hash2)
		{
			return !(hash1 == hash2);
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(Utilities/Mathf.cs)UNITYPATH", R"UNITYSRC(using System;
using UnityEngine.Internal;
using UnityEngine.Scripting;
using UnityEngineInternal;

namespace UnityEngine
{
	public struct Mathf
	{
		//
		// Static Fields
		//
		public const float PI = 3.14159274f;

		public const float Infinity = float.PositiveInfinity;

		public const float NegativeInfinity = float.NegativeInfinity;

		public const float Deg2Rad = 0.0174532924f;

		public const float Rad2Deg = 57.29578f;

		public static readonly float Epsilon = (!MathfInternal.IsFlushToZeroEnabled) ? MathfInternal.FloatMinDenormal : MathfInternal.FloatMinNormal;

		//
		// Static Methods
		//
		public static int Abs (int value)
		{
			return Math.Abs (value);
		}

		public static float Abs (float f)
		{
			return Math.Abs (f);
		}

		public static float Acos (float f)
		{
			return (float)Math.Acos ((double)f);
		}

		public static bool Approximately (float a, float b)
		{
			return Mathf.Abs (b - a) < Mathf.Max (1E-06f * Mathf.Max (Mathf.Abs (a), Mathf.Abs (b)), Mathf.Epsilon * 8f);
		}

		public static float Asin (float f)
		{
			return (float)Math.Asin ((double)f);
		}

		public static float Atan (float f)
		{
			return (float)Math.Atan ((double)f);
		}

		public static float Atan2 (float y, float x)
		{
			return (float)Math.Atan2 ((double)y, (double)x);
		}

		public static float Ceil (float f)
		{
			return (float)Math.Ceiling ((double)f);
		}

		public static int CeilToInt (float f)
		{
			return (int)Math.Ceiling ((double)f);
		}

		public static float Clamp (float value, float min, float max)
		{
			if (value < min) {
				value = min;
			} else if (value > max) {
				value = max;
			}
			return value;
		}

		public static int Clamp (int value, int min, int max)
		{
			if (value < min) {
				value = min;
			} else if (value > max) {
				value = max;
			}
			return value;
		}

		public static float Clamp01 (float value)
		{
			float result;
			if (value < 0f) {
				result = 0f;
			} else if (value > 1f) {
				result = 1f;
			} else {
				result = value;
			}
			return result;
		}

		[GeneratedByOldBindingsGenerator, ThreadAndSerializationSafe]
		public static int ClosestPowerOfTwo (int value)
		{
			if (value <= 0) return 1;
			int prev = 1; int next = 1;
			while (next < value) { prev = next; next <<= 1; }
			return (value - prev) < (next - value) ? prev : next;
		}

		public static Color CorrelatedColorTemperatureToRGB (float kelvin)
		{
			// Tanner Helland approximation
			float temp = kelvin / 100f;
			float r, g, b;
			if (temp <= 66f) { r = 1f; g = Clamp01((float)(0.39008157876901960784 * Math.Log(temp) - 0.63184144378862745098)); }
			else { r = Clamp01((float)(1.29293618606274509804 * Math.Pow(temp - 60, -0.1332047592))); g = Clamp01((float)(1.12989086089529411765 * Math.Pow(temp - 60, -0.0755148492))); }
			if (temp >= 66f) b = 1f;
			else if (temp <= 19f) b = 0f;
			else b = Clamp01((float)(0.54320678911019607843 * Math.Log(temp - 10) - 1.19625408914));
			return new Color(r, g, b, 1f);
		}

		public static float Cos (float f)
		{
			return (float)Math.Cos ((double)f);
		}

		public static float DeltaAngle (float current, float target)
		{
			float num = Mathf.Repeat (target - current, 360f);
			if (num > 180f) {
				num -= 360f;
			}
			return num;
		}

		public static float Exp (float power)
		{
			return (float)Math.Exp ((double)power);
		}

		public static ushort FloatToHalf (float val)
		{
			// Simple half-float conversion
			uint bits = BitConverter.SingleToUInt32Bits(val);
			uint sign = (bits >> 31) & 1;
			int exp = (int)((bits >> 23) & 0xFF) - 127 + 15;
			uint mant = (bits >> 13) & 0x3FF;
			if (exp <= 0) return (ushort)(sign << 15);
			if (exp >= 31) return (ushort)((sign << 15) | 0x7C00);
			return (ushort)((sign << 15) | (exp << 10) | mant);
		}

		public static float Floor (float f)
		{
			return (float)Math.Floor ((double)f);
		}

		public static int FloorToInt (float f)
		{
			return (int)Math.Floor ((double)f);
		}

		public static float Gamma (float value, float absmax, float gamma)
		{
			bool flag = false;
			if (value < 0f) {
				flag = true;
			}
			float num = Mathf.Abs (value);
			float result;
			if (num > absmax) {
				result = ((!flag) ? num : (-num));
			} else {
				float num2 = Mathf.Pow (num / absmax, gamma) * absmax;
				result = ((!flag) ? num2 : (-num2));
			}
			return result;
		}

		public static float GammaToLinearSpace (float value)
		{
			if (value <= 0.04045f) return value / 12.92f;
			return Pow((value + 0.055f) / 1.055f, 2.4f);
		}

		public static float HalfToFloat (ushort val)
		{
			uint sign = (uint)((val >> 15) & 1);
			int exp = (val >> 10) & 0x1F;
			uint mant = (uint)(val & 0x3FF);
			if (exp == 0) { if (mant == 0) return sign == 0 ? 0f : -0f; exp = 1; }
			else if (exp == 31) return sign == 0 ? float.PositiveInfinity : float.NegativeInfinity;
			uint bits = (sign << 31) | (((uint)(exp - 15 + 127)) << 23) | (mant << 13);
			return BitConverter.UInt32BitsToSingle(bits);
		}

		private static void INTERNAL_CALL_CorrelatedColorTemperatureToRGB (float kelvin, out Color value)
		{
			value = CorrelatedColorTemperatureToRGB(kelvin);
		}

		public static float InverseLerp (float a, float b, float value)
		{
			float result;
			if (a != b) {
				result = Mathf.Clamp01 ((value - a) / (b - a));
			} else {
				result = 0f;
			}
			return result;
		}

		public static bool IsPowerOfTwo (int value)
		{
			return value > 0 && (value & (value - 1)) == 0;
		}

		public static float Lerp (float a, float b, float t)
		{
			return a + (b - a) * Mathf.Clamp01 (t);
		}

		public static float LerpAngle (float a, float b, float t)
		{
			float num = Mathf.Repeat (b - a, 360f);
			if (num > 180f) {
				num -= 360f;
			}
			return a + num * Mathf.Clamp01 (t);
		}

		public static float LerpUnclamped (float a, float b, float t)
		{
			return a + (b - a) * t;
		}

		public static float LinearToGammaSpace (float value)
		{
			if (value <= 0.0031308f) return 12.92f * value;
			return 1.055f * Pow(value, 1f / 2.4f) - 0.055f;
		}

		internal static bool LineIntersection (Vector2 p1, Vector2 p2, Vector2 p3, Vector2 p4, ref Vector2 result)
		{
			float num = p2.x - p1.x;
			float num2 = p2.y - p1.y;
			float num3 = p4.x - p3.x;
			float num4 = p4.y - p3.y;
			float num5 = num * num4 - num2 * num3;
			bool result2;
			if (num5 == 0f) {
				result2 = false;
			} else {
				float num6 = p3.x - p1.x;
				float num7 = p3.y - p1.y;
				float num8 = (num6 * num4 - num7 * num3) / num5;
				result = new Vector2 (p1.x + num8 * num, p1.y + num8 * num2);
				result2 = true;
			}
			return result2;
		}

		internal static bool LineSegmentIntersection (Vector2 p1, Vector2 p2, Vector2 p3, Vector2 p4, ref Vector2 result)
		{
			float num = p2.x - p1.x;
			float num2 = p2.y - p1.y;
			float num3 = p4.x - p3.x;
			float num4 = p4.y - p3.y;
			float num5 = num * num4 - num2 * num3;
			bool result2;
			if (num5 == 0f) {
				result2 = false;
			} else {
				float num6 = p3.x - p1.x;
				float num7 = p3.y - p1.y;
				float num8 = (num6 * num4 - num7 * num3) / num5;
				if (num8 < 0f || num8 > 1f) {
					result2 = false;
				} else {
					float num9 = (num6 * num2 - num7 * num) / num5;
					if (num9 < 0f || num9 > 1f) {
						result2 = false;
					} else {
						result = new Vector2 (p1.x + num8 * num, p1.y + num8 * num2);
						result2 = true;
					}
				}
			}
			return result2;
		}

		public static float Log (float f, float p)
		{
			return (float)Math.Log ((double)f, (double)p);
		}

		public static float Log (float f)
		{
			return (float)Math.Log ((double)f);
		}

		public static float Log10 (float f)
		{
			return (float)Math.Log10 ((double)f);
		}

		public static float Max (float a, float b)
		{
			return (a <= b) ? b : a;
		}

		public static int Max (int a, int b)
		{
			return (a <= b) ? b : a;
		}

		public static int Max (params int[] values)
		{
			int num = values.Length;
			int result;
			if (num == 0) {
				result = 0;
			} else {
				int num2 = values [0];
				for (int i = 1; i < num; i++) {
)UNITYSRC"
R"UNITYSRC(					if (values [i] > num2) {
						num2 = values [i];
					}
				}
				result = num2;
			}
			return result;
		}

		public static float Max (params float[] values)
		{
			int num = values.Length;
			float result;
			if (num == 0) {
				result = 0f;
			} else {
				float num2 = values [0];
				for (int i = 1; i < num; i++) {
					if (values [i] > num2) {
						num2 = values [i];
					}
				}
				result = num2;
			}
			return result;
		}

		public static float Min (float a, float b)
		{
			return (a >= b) ? b : a;
		}

		public static int Min (params int[] values)
		{
			int num = values.Length;
			int result;
			if (num == 0) {
				result = 0;
			} else {
				int num2 = values [0];
				for (int i = 1; i < num; i++) {
					if (values [i] < num2) {
						num2 = values [i];
					}
				}
				result = num2;
			}
			return result;
		}

		public static int Min (int a, int b)
		{
			return (a >= b) ? b : a;
		}

		public static float Min (params float[] values)
		{
			int num = values.Length;
			float result;
			if (num == 0) {
				result = 0f;
			} else {
				float num2 = values [0];
				for (int i = 1; i < num; i++) {
					if (values [i] < num2) {
						num2 = values [i];
					}
				}
				result = num2;
			}
			return result;
		}

		public static float MoveTowards (float current, float target, float maxDelta)
		{
			float result;
			if (Mathf.Abs (target - current) <= maxDelta) {
				result = target;
			} else {
				result = current + Mathf.Sign (target - current) * maxDelta;
			}
			return result;
		}

		public static float MoveTowardsAngle (float current, float target, float maxDelta)
		{
			float num = Mathf.DeltaAngle (current, target);
			float result;
			if (-maxDelta < num && num < maxDelta) {
				result = target;
			} else {
				target = current + num;
				result = Mathf.MoveTowards (current, target, maxDelta);
			}
			return result;
		}

		public static int NextPowerOfTwo (int value)
		{
			if (value <= 0) return 1;
			value--;
			value |= value >> 1; value |= value >> 2;
			value |= value >> 4; value |= value >> 8;
			value |= value >> 16;
			return value + 1;
		}

		public static float PerlinNoise (float x, float y)
		{
			// Simple hash-based approximation (not true Perlin but functional)
			return (float)(0.5 + 0.5 * Math.Sin(x * 1.2f + Math.Cos(y * 0.7f) * 3.1f));
		}

		public static float PingPong (float t, float length)
		{
			t = Mathf.Repeat (t, length * 2f);
			return length - Mathf.Abs (t - length);
		}

		public static float Pow (float f, float p)
		{
			return (float)Math.Pow ((double)f, (double)p);
		}

		internal static long RandomToLong (System.Random r)
		{
			byte[] array = new byte[8];
			r.NextBytes (array);
			return (long)(BitConverter.ToUInt64 (array, 0) & 9223372036854775807uL);
		}

		public static float Repeat (float t, float length)
		{
			return Mathf.Clamp (t - Mathf.Floor (t / length) * length, 0f, length);
		}

		public static float Round (float f)
		{
			return (float)Math.Round ((double)f);
		}

		public static int RoundToInt (float f)
		{
			return (int)Math.Round ((double)f);
		}

		public static float Sign (float f)
		{
			return (f < 0f) ? -1f : 1f;
		}

		public static float Sin (float f)
		{
			return (float)Math.Sin ((double)f);
		}

		[ExcludeFromDocs]
		public static float SmoothDamp (float current, float target, ref float currentVelocity, float smoothTime, float maxSpeed)
		{
			float deltaTime = Time.deltaTime;
			return Mathf.SmoothDamp (current, target, ref currentVelocity, smoothTime, maxSpeed, deltaTime);
		}

		[ExcludeFromDocs]
		public static float SmoothDamp (float current, float target, ref float currentVelocity, float smoothTime)
		{
			float deltaTime = Time.deltaTime;
			float maxSpeed = float.PositiveInfinity;
			return Mathf.SmoothDamp (current, target, ref currentVelocity, smoothTime, maxSpeed, deltaTime);
		}

		public static float SmoothDamp (float current, float target, ref float currentVelocity, float smoothTime, [DefaultValue ("Mathf.Infinity")] float maxSpeed, [DefaultValue ("Time.deltaTime")] float deltaTime)
		{
			smoothTime = Mathf.Max (0.0001f, smoothTime);
			float num = 2f / smoothTime;
			float num2 = num * deltaTime;
			float num3 = 1f / (1f + num2 + 0.48f * num2 * num2 + 0.235f * num2 * num2 * num2);
			float num4 = current - target;
			float num5 = target;
			float num6 = maxSpeed * smoothTime;
			num4 = Mathf.Clamp (num4, -num6, num6);
			target = current - num4;
			float num7 = (currentVelocity + num * num4) * deltaTime;
			currentVelocity = (currentVelocity - num * num7) * num3;
			float num8 = target + (num4 + num7) * num3;
			if (num5 - current > 0f == num8 > num5) {
				num8 = num5;
				currentVelocity = (num8 - num5) / deltaTime;
			}
			return num8;
		}

		[ExcludeFromDocs]
		public static float SmoothDampAngle (float current, float target, ref float currentVelocity, float smoothTime, float maxSpeed)
		{
			float deltaTime = Time.deltaTime;
			return Mathf.SmoothDampAngle (current, target, ref currentVelocity, smoothTime, maxSpeed, deltaTime);
		}

		[ExcludeFromDocs]
		public static float SmoothDampAngle (float current, float target, ref float currentVelocity, float smoothTime)
		{
			float deltaTime = Time.deltaTime;
			float maxSpeed = float.PositiveInfinity;
			return Mathf.SmoothDampAngle (current, target, ref currentVelocity, smoothTime, maxSpeed, deltaTime);
		}

		public static float SmoothDampAngle (float current, float target, ref float currentVelocity, float smoothTime, [DefaultValue ("Mathf.Infinity")] float maxSpeed, [DefaultValue ("Time.deltaTime")] float deltaTime)
		{
			target = current + Mathf.DeltaAngle (current, target);
			return Mathf.SmoothDamp (current, target, ref currentVelocity, smoothTime, maxSpeed, deltaTime);
		}

		public static float SmoothStep (float from, float to, float t)
		{
			t = Mathf.Clamp01 (t);
			t = -2f * t * t * t + 3f * t * t;
			return to * t + from * (1f - t);
		}

		public static float Sqrt (float f)
		{
			return (float)Math.Sqrt ((double)f);
		}

		public static float Tan (float f)
		{
			return (float)Math.Tan ((double)f);
		}

		public static float LinearToDb (float value)
		{
			return 20f * (float)Math.Log10 (Math.Max (value, 0.0001f));
		}

		public static float DbToLinear (float value)
		{
			return (float)Math.Pow (10.0, value / 20.0);
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/MathfInternal.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Runtime.InteropServices;

namespace UnityEngineInternal
{
	[StructLayout (LayoutKind.Sequential, Size = 1)]
	public struct MathfInternal
	{
		//
		// Static Fields
		//
		public static volatile float FloatMinNormal = 1.17549435E-38f;

		public static volatile float FloatMinDenormal = 1.401298E-45f;

		public static bool IsFlushToZeroEnabled = MathfInternal.FloatMinDenormal == 0f;
	}
})UNITYSRC" },
	{ R"UNITYPATH(Utilities/Physics.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections.Generic;
using Godot;

namespace UnityEngine
{
	public enum QueryTriggerInteraction
	{
		UseGlobal = 0,
		Ignore = 1,
		Collide = 2
	}

	public static class Physics
	{
		public const int DefaultRaycastLayers = ~(1 << 5);
		public const int AllLayers = ~0;
		public static Vector3 gravity { get; set; } = new Vector3(0f, -9.81f, 0f);
		public static bool queriesHitTriggers { get; set; } = true;
		public static bool queriesHitBackfaces { get; set; } = false;

		private static Godot.World3D? GetWorld3D()
		{
			SceneTree? tree = Engine.GetMainLoop() as SceneTree;
			Window? root = tree?.Root;
			return root?.FindWorld3D();
		}

		internal static bool ShouldCollideTriggers(QueryTriggerInteraction queryTriggerInteraction)
		{
			if (queryTriggerInteraction == QueryTriggerInteraction.Ignore)
			{
				return false;
			}
			if (queryTriggerInteraction == QueryTriggerInteraction.Collide)
			{
				return true;
			}
			return queriesHitTriggers;
		}

		private static bool MatchesLayerMask(Node node, int layerMask)
		{
			if (layerMask == ~0 || layerMask == AllLayers)
			{
				return true;
			}
			if (node is CollisionObject3D collisionObject)
			{
				ulong layers = collisionObject.CollisionLayer;
				if (layers == 0)
				{
					return true;
				}
				for (int i = 0; i < 32; i++)
				{
					if ((layerMask & (1 << i)) != 0 && (layers & (1UL << i)) != 0)
					{
						return true;
					}
				}
				return false;
			}
			return true;
		}

		private static bool TryRaycastInternal(Ray ray, out RaycastHit hitInfo, float maxDistance, bool collideTriggers, int layerMask, HashSet<Godot.Rid>? exclude)
		{
			hitInfo = default;
			Godot.World3D? world = GetWorld3D();
			if (world == null)
			{
				return false;
			}
			Vector3 direction = ray.direction.sqrMagnitude > 0.000001f ? ray.direction.normalized : Vector3.forward;
			float distance = float.IsInfinity(maxDistance) || maxDistance <= 0f ? 10000f : maxDistance;
			Godot.Vector3 from = Transform.ToGodotPosition(ray.origin);
			Godot.Vector3 to = Transform.ToGodotPosition(ray.origin + direction * distance);
			Godot.PhysicsRayQueryParameters3D query = Godot.PhysicsRayQueryParameters3D.Create(from, to);
			query.CollideWithAreas = collideTriggers;
			query.CollideWithBodies = true;
			query.CollisionMask = (uint)layerMask;
			if (exclude != null && exclude.Count > 0)
			{
				query.Exclude = new Godot.Collections.Array<Godot.Rid>(exclude);
			}
			Godot.Collections.Dictionary result = world.DirectSpaceState.IntersectRay(query);
			if (result.Count == 0)
			{
				return false;
			}
			Godot.Vector3 hitPosition = result["position"].AsVector3();
			Godot.Vector3 hitNormal = result.Count > 0 && result.ContainsKey("normal") ? result["normal"].AsVector3() : Godot.Vector3.Up;
			GodotObject? colliderObject = result.ContainsKey("collider") ? result["collider"].AsGodotObject() : null;
			Vector3 unityPoint = Transform.FromGodotPosition(hitPosition);
			hitInfo = new RaycastHit
			{
				point = unityPoint,
				normal = Transform.FromGodotDirection(hitNormal),
				distance = (unityPoint - ray.origin).magnitude,
				collider = colliderObject is Node colliderNode ? GameObject.ForNode(colliderNode)?.GetComponent<Collider>() : null
			};
			return true;
		}

		private static bool TryRaycast(Ray ray, out RaycastHit hitInfo, float maxDistance, bool ignoreTriggers)
		{
			return TryRaycastInternal(ray, out hitInfo, maxDistance, !ignoreTriggers, DefaultRaycastLayers, null);
		}

		public static bool Raycast(Ray ray, out RaycastHit hitInfo, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return TryRaycastInternal(ray, out hitInfo, maxDistance, ShouldCollideTriggers(queryTriggerInteraction), layerMask, null);
		}

		public static bool Raycast(Vector3 origin, Vector3 direction, out RaycastHit hitInfo, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return Raycast(new Ray(origin, direction), out hitInfo, maxDistance, layerMask, queryTriggerInteraction);
		}

		public static bool Raycast(Ray ray, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return Raycast(ray, out _, maxDistance, layerMask, queryTriggerInteraction);
		}

		public static bool Raycast(Vector3 origin, Vector3 direction, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return Raycast(new Ray(origin, direction), out _, maxDistance, layerMask, queryTriggerInteraction);
		}

		public static RaycastHit[] RaycastAll(Ray ray)
		{
			return RaycastAll(ray, float.PositiveInfinity, DefaultRaycastLayers, QueryTriggerInteraction.UseGlobal);
		}

		public static RaycastHit[] RaycastAll(Ray ray, float distance)
		{
			return RaycastAll(ray, distance, DefaultRaycastLayers, QueryTriggerInteraction.UseGlobal);
		}

		public static RaycastHit[] RaycastAll(Ray ray, float distance, int layerMask)
		{
			return RaycastAll(ray, distance, layerMask, QueryTriggerInteraction.UseGlobal);
		}

		public static RaycastHit[] RaycastAll(Ray ray, float distance, int layerMask, QueryTriggerInteraction queryTriggerInteraction)
		{
			List<RaycastHit> hits = new List<RaycastHit>();
			HashSet<Godot.Rid> exclude = new HashSet<Godot.Rid>();
			Godot.World3D? world = GetWorld3D();
			if (world == null)
			{
				return Array.Empty<RaycastHit>();
			}
			Vector3 direction = ray.direction.sqrMagnitude > 0.000001f ? ray.direction.normalized : Vector3.forward;
			float remaining = float.IsInfinity(distance) || distance <= 0f ? 10000f : distance;
			bool collideTriggers = ShouldCollideTriggers(queryTriggerInteraction);
			for (int guard = 0; guard < 256; guard++)
			{
				if (!TryRaycastInternal(ray, out RaycastHit hit, remaining, collideTriggers, layerMask, exclude))
				{
					break;
				}
				hits.Add(hit);
				GodotObject? colliderObject = hit.collider?.gameObject?.godot;
				if (colliderObject is CollisionObject3D collisionObject)
				{
					exclude.Add(collisionObject.GetRid());
				}
				else
				{
					break;
				}
				float advance = hit.distance + 0.001f;
				if (advance > remaining)
				{
					break;
				}
				ray = new Ray(ray.origin + direction * advance, direction);
				remaining -= advance;
			}
			hits.Sort((a, b) => a.distance.CompareTo(b.distance));
			return hits.ToArray();
		}

		public static RaycastHit[] RaycastAll(Vector3 origin, Vector3 direction, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return RaycastAll(new Ray(origin, direction), maxDistance, layerMask, queryTriggerInteraction);
		}

		private static bool CheckColliderOverlap(Vector3 center, Vector3 halfExtents, int layerMask, QueryTriggerInteraction queryTriggerInteraction)
		{
			bool collideTriggers = ShouldCollideTriggers(queryTriggerInteraction);
			foreach (Collider collider in CollectColliders())
			{
				if (collider == null)
				{
					continue;
				}
				if (!collideTriggers && collider.isTrigger)
				{
					continue;
				}
				if (collider.gameObject?.godot is Node node && !MatchesLayerMask(node, layerMask))
				{
					continue;
				}
				Vector3 delta = collider.transform.position - center;
				float radius = EstimateColliderRadius(collider);
				Vector3 extents = halfExtents + new Vector3(radius, radius, radius);
				if (Mathf.Abs(delta.x) <= extents.x && Mathf.Abs(delta.y) <= extents.y && Mathf.Abs(delta.z) <= extents.z)
				{
					return true;
				}
			}
			return false;
		}

)UNITYSRC"
R"UNITYSRC(		public static bool CheckBox(Vector3 center, Vector3 halfExtents, Quaternion orientation, int layerMask = AllLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return CheckColliderOverlap(center, halfExtents, layerMask, queryTriggerInteraction);
		}

		public static bool CheckBox(Vector3 center, Vector3 halfExtents, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return CheckColliderOverlap(center, halfExtents, layerMask, queryTriggerInteraction);
		}

		public static bool CheckSphere(Vector3 position, float radius, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return CheckColliderOverlap(position, new Vector3(radius, radius, radius), layerMask, queryTriggerInteraction);
		}

		public static bool SphereCast(Ray ray, float radius, out RaycastHit hitInfo, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			hitInfo = default;
			float remaining = float.IsInfinity(maxDistance) || maxDistance <= 0f ? 10000f : maxDistance;
			Vector3 direction = ray.direction.sqrMagnitude > 0.000001f ? ray.direction.normalized : Vector3.forward;
			List<RaycastHit> hits = new List<RaycastHit>(RaycastAll(new Ray(ray.origin - direction * radius, direction), remaining, layerMask, queryTriggerInteraction));
			hits.Sort((a, b) => a.distance.CompareTo(b.distance));
			if (hits.Count > 0)
			{
				hitInfo = hits[0];
				hitInfo.distance = Mathf.Max(0f, hitInfo.distance - radius);
				hitInfo.point = ray.origin + direction * hitInfo.distance;
				return true;
			}
			bool collideTriggers = ShouldCollideTriggers(queryTriggerInteraction);
			foreach (Collider collider in CollectColliders())
			{
				if (collider == null || (!collideTriggers && collider.isTrigger))
				{
					continue;
				}
				if (collider.gameObject?.godot is Node node && !MatchesLayerMask(node, layerMask))
				{
					continue;
				}
				Vector3 center = collider.transform.position;
				Vector3 relative = center - ray.origin;
				float projected = Vector3.Dot(relative, direction);
				if (projected < 0f || projected > remaining)
				{
					continue;
				}
				float combined = radius + EstimateColliderRadius(collider);
				Vector3 closest = ray.origin + direction * projected;
				if ((center - closest).sqrMagnitude > combined * combined)
				{
					continue;
				}
				hitInfo = new RaycastHit
				{
					collider = collider,
					point = closest,
					normal = (closest - center).sqrMagnitude > 0.000001f ? (closest - center).normalized : -direction,
					distance = projected
				};
				return true;
			}
			return false;
		}

		public static bool SphereCast(Ray ray, float radius, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return SphereCast(ray, radius, out _, maxDistance, layerMask, queryTriggerInteraction);
		}

		public static bool SphereCast(Vector3 origin, float radius, Vector3 direction, out RaycastHit hitInfo, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return SphereCast(new Ray(origin, direction), radius, out hitInfo, maxDistance, layerMask, queryTriggerInteraction);
		}

		public static bool SphereCast(Vector3 origin, float radius, Vector3 direction, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return SphereCast(new Ray(origin, direction), radius, out _, maxDistance, layerMask, queryTriggerInteraction);
		}

		public static int SphereCastNonAlloc(Ray ray, float radius, RaycastHit[] results, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			if (results == null)
			{
				return 0;
			}
			List<RaycastHit> hits = new List<RaycastHit>();
			Vector3 direction = ray.direction.sqrMagnitude > 0.000001f ? ray.direction.normalized : Vector3.forward;
			float remaining = float.IsInfinity(maxDistance) || maxDistance <= 0f ? 10000f : maxDistance;
			bool collideTriggers = ShouldCollideTriggers(queryTriggerInteraction);
			foreach (Collider collider in CollectColliders())
			{
				if (collider == null || (!collideTriggers && collider.isTrigger))
				{
					continue;
				}
				if (collider.gameObject?.godot is Node node && !MatchesLayerMask(node, layerMask))
				{
					continue;
				}
				Vector3 center = collider.transform.position;
				Vector3 relative = center - ray.origin;
				float projected = Vector3.Dot(relative, direction);
				if (projected < 0f || projected > remaining)
				{
					continue;
				}
				float combined = radius + EstimateColliderRadius(collider);
				Vector3 closest = ray.origin + direction * projected;
				if ((center - closest).sqrMagnitude > combined * combined)
				{
					continue;
				}
				hits.Add(new RaycastHit
				{
					collider = collider,
					point = closest,
					normal = (closest - center).sqrMagnitude > 0.000001f ? (closest - center).normalized : -direction,
					distance = projected
				});
			}
			hits.Sort((a, b) => a.distance.CompareTo(b.distance));
			int count = Math.Min(hits.Count, results.Length);
			for (int i = 0; i < count; i++)
			{
				results[i] = hits[i];
			}
			return count;
		}

		public static bool ComputePenetration(Collider colliderA, Vector3 positionA, Quaternion rotationA, Collider colliderB, Vector3 positionB, Quaternion rotationB, out Vector3 direction, out float distance)
		{
			direction = Vector3.zero;
			distance = 0f;
			if (colliderA == null || colliderB == null)
			{
				return false;
			}
			Vector3 delta = positionB - positionA;
			float threshold = EstimateColliderRadius(colliderA) + EstimateColliderRadius(colliderB);
			float separation = delta.magnitude;
			if (separation >= threshold || separation <= 0.000001f)
			{
				return false;
			}
			direction = -delta / separation;
			distance = threshold - separation;
			return true;
		}

		public static bool Linecast(Vector3 start, Vector3 end, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return Linecast(start, end, out _, layerMask, queryTriggerInteraction);
		}

		public static bool Linecast(Vector3 start, Vector3 end, out RaycastHit hitInfo, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			Vector3 delta = end - start;
			float distance = delta.magnitude;
			if (distance <= 0.000001f)
			{
				hitInfo = default;
				return false;
			}
			return Raycast(start, delta / distance, out hitInfo, distance, layerMask, queryTriggerInteraction);
		}

		private static float EstimateColliderRadius(Collider collider)
		{
			switch (collider)
			{
				case SphereCollider sphere:
					return Mathf.Max(0.01f, sphere.radius);
				case CapsuleCollider capsule:
					return Mathf.Max(0.01f, capsule.radius);
				case BoxCollider box:
					Vector3 size = box.size;
					return Mathf.Max(0.01f, Mathf.Max(size.x, Mathf.Max(size.y, size.z)) * 0.5f);
				default:
					return 0.5f;
			}
		}

		private static void CollectCollidersRecursive(Node node, List<Collider> results, HashSet<Collider> seen)
		{
			bool hasShape = false;
			foreach (Node child in node.GetChildren())
			{
				if (child is CollisionShape3D || child is CollisionPolygon3D)
				{
					hasShape = true;
					break;
				}
			}
			if (hasShape || node is CollisionObject3D)
			{
				Collider? collider = GameObject.ForNode(node)?.GetComponent<Collider>();
)UNITYSRC"
R"UNITYSRC(				if (collider != null && seen.Add(collider))
				{
					results.Add(collider);
				}
			}
			foreach (Node child in node.GetChildren())
			{
				CollectCollidersRecursive(child, results, seen);
			}
		}

		private static List<Collider> CollectColliders()
		{
			List<Collider> results = new List<Collider>();
			SceneTree? tree = Engine.GetMainLoop() as SceneTree;
			Node? root = tree?.Root;
			if (root != null)
			{
				CollectCollidersRecursive(root, results, new HashSet<Collider>());
			}
			return results;
		}

		public static Collider[] OverlapSphere(Vector3 position, float radius, int layerMask = AllLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			List<Collider> hits = new List<Collider>();
			if (radius <= 0f)
			{
				return hits.ToArray();
			}
			foreach (Collider collider in CollectCollidersInternal())
			{
				Vector3 delta = collider.transform.position - position;
				float effectiveRadius = radius + EstimateColliderRadius(collider);
				if (delta.sqrMagnitude <= effectiveRadius * effectiveRadius)
				{
					hits.Add(collider);
				}
			}
			return hits.ToArray();
		}

		private static List<Collider> CollectCollidersInternal() => CollectColliders();

		public static int OverlapSphereNonAlloc(Vector3 position, float radius, Collider[] results, int layerMask = AllLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			if (results == null)
			{
				return 0;
			}
			Collider[] hits = OverlapSphere(position, radius, layerMask, queryTriggerInteraction);
			int count = Math.Min(hits.Length, results.Length);
			for (int i = 0; i < count; i++)
			{
				results[i] = hits[i];
			}
			return count;
		}

		public static int SphereCastNonAlloc(Vector3 origin, float radius, Vector3 direction, RaycastHit[] results, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			if (results == null || direction.sqrMagnitude <= 0.000001f)
			{
				return 0;
			}
			Vector3 dir = direction.normalized;
			float maxDist = float.IsInfinity(maxDistance) || maxDistance <= 0f ? 10000f : maxDistance;
			List<RaycastHit> hits = new List<RaycastHit>();
			foreach (Collider collider in CollectColliders())
			{
				Vector3 center = collider.transform.position;
				Vector3 relative = center - origin;
				float projected = Vector3.Dot(relative, dir);
				if (projected < 0f || projected > maxDist)
				{
					continue;
				}
				float combined = radius + EstimateColliderRadius(collider);
				Vector3 closest = origin + dir * projected;
				if ((center - closest).sqrMagnitude > combined * combined)
				{
					continue;
				}
				hits.Add(new RaycastHit
				{
					collider = collider,
					point = closest,
					normal = (origin - closest).sqrMagnitude > 0.000001f ? (closest - origin).normalized : -dir,
					distance = projected
				});
			}
			hits.Sort((a, b) => a.distance.CompareTo(b.distance));
			int count = Math.Min(hits.Count, results.Length);
			for (int i = 0; i < count; i++)
			{
				results[i] = hits[i];
			}
			return count;
		}

		public static int OverlapSphereNonAlloc(Vector3 position, float radius, Collider[] results, int layerMask, QueryTriggerInteraction queryTriggerInteraction, bool unused)
		{
			return OverlapSphereNonAlloc(position, radius, results, layerMask, queryTriggerInteraction);
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/Physics2D.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	public struct ContactFilter2D
	{
		public bool useTriggers;
		public bool useLayerMask;
		public bool useDepth;
		public bool useOutsideDepth;
		public bool useNormalAngle;
		public bool useOutsideNormalAngle;
		public LayerMask layerMask;
		public float minDepth;
		public float maxDepth;
		public float minNormalAngle;
		public float maxNormalAngle;
		public bool isFiltering => useTriggers || useLayerMask || useDepth || useNormalAngle;

		public ContactFilter2D NoFilter()
		{
			return default;
		}

		public void SetLayerMask(LayerMask layerMask)
		{
			this.layerMask = layerMask;
			useLayerMask = true;
		}

		public void ClearLayerMask()
		{
			useLayerMask = false;
		}

		public void SetDepth(float minDepth, float maxDepth)
		{
			this.minDepth = minDepth;
			this.maxDepth = maxDepth;
		}

		public void ClearDepth() { }
		public void SetNormalAngle(float minNormalAngle, float maxNormalAngle)
		{
			this.minNormalAngle = minNormalAngle;
			this.maxNormalAngle = maxNormalAngle;
		}
		public void ClearNormalAngle() { }
	}

	/// <summary>
	/// 2D physics queries. The compatibility layer keeps the API surface so
	/// converted scripts compile; queries that need physics space integration
	/// return empty results unless a matching Godot 2D space is present.
	/// </summary>
	public static class Physics2D
	{
		public const int DefaultRaycastLayers = -5;
		public const int AllLayers = -1;
		public const int IgnoreRaycastLayer = 4;

		public static Vector2 gravity { get; set; } = new Vector2(0f, -9.81f);
		public static bool queriesHitTriggers { get; set; } = true;
		public static bool queriesStartInColliders { get; set; } = true;
		public static bool autoSyncTransforms { get; set; } = false;
		public static bool callbacksOnDisable { get; set; } = true;
		public static int velocityIterations { get; set; } = 8;
		public static int positionIterations { get; set; } = 3;
		public static bool reuseCollisionCallbacks { get; set; } = true;

		public static void Simulate(float step) { }
		public static void SyncTransforms() { }
		public static bool IgnoreCollision(Collider2D collider1, Collider2D collider2, bool ignore = true) => false;
		public static bool GetIgnoreCollision(Collider2D collider1, Collider2D collider2) => false;
		public static void IgnoreLayerCollision(int layer1, int layer2, bool ignore = true) { }
		public static bool GetIgnoreLayerCollision(int layer1, int layer2) => false;

		private static RaycastHit2D EmptyHit() => default;

		public static Collider2D? OverlapCircle(Vector2 point, float radius, int layerMask = DefaultRaycastLayers) => null;
		public static Collider2D? OverlapCircle(Vector2 point, float radius, int layerMask, float minDepth) => null;
		public static Collider2D? OverlapCircle(Vector2 point, float radius, int layerMask, float minDepth, float maxDepth) => null;

		public static Collider2D[] OverlapCircleAll(Vector2 point, float radius, int layerMask = DefaultRaycastLayers) => Array.Empty<Collider2D>();
		public static int OverlapCircle(Vector2 point, float radius, ContactFilter2D contactFilter, Collider2D[] results) => 0;
		public static int OverlapCircle(Vector2 point, float radius, ContactFilter2D contactFilter, System.Collections.Generic.List<Collider2D> results) => 0;
		public static int OverlapCircleNonAlloc(Vector2 point, float radius, Collider2D[] results, int layerMask = DefaultRaycastLayers) => 0;

		public static Collider2D? OverlapBox(Vector2 point, Vector2 size, float angle, int layerMask = DefaultRaycastLayers) => null;
		public static Collider2D? OverlapBox(Vector2 point, Vector2 size, float angle, int layerMask, float minDepth) => null;
		public static Collider2D? OverlapBox(Vector2 point, Vector2 size, float angle, int layerMask, float minDepth, float maxDepth) => null;
		public static Collider2D[] OverlapBoxAll(Vector2 point, Vector2 size, float angle, int layerMask = DefaultRaycastLayers) => Array.Empty<Collider2D>();
		public static int OverlapBox(Vector2 point, Vector2 size, float angle, ContactFilter2D contactFilter, Collider2D[] results) => 0;
		public static int OverlapBoxNonAlloc(Vector2 point, Vector2 size, float angle, Collider2D[] results, int layerMask = DefaultRaycastLayers) => 0;

		public static Collider2D? OverlapArea(Vector2 pointA, Vector2 pointB, int layerMask = DefaultRaycastLayers) => null;
		public static Collider2D[] OverlapAreaAll(Vector2 pointA, Vector2 pointB, int layerMask = DefaultRaycastLayers) => Array.Empty<Collider2D>();

		public static Collider2D? OverlapPoint(Vector2 point, int layerMask = DefaultRaycastLayers) => null;
		public static Collider2D[] OverlapPointAll(Vector2 point, int layerMask = DefaultRaycastLayers) => Array.Empty<Collider2D>();

		public static Collider2D? OverlapCapsule(Vector2 point, Vector2 size, CapsuleDirection2D direction, float angle, int layerMask = DefaultRaycastLayers) => null;
		public static Collider2D[] OverlapCapsuleAll(Vector2 point, Vector2 size, CapsuleDirection2D direction, float angle, int layerMask = DefaultRaycastLayers) => Array.Empty<Collider2D>();

		public static RaycastHit2D Raycast(Vector2 origin, Vector2 direction) => EmptyHit();
		public static RaycastHit2D Raycast(Vector2 origin, Vector2 direction, float distance) => EmptyHit();
		public static RaycastHit2D Raycast(Vector2 origin, Vector2 direction, float distance, int layerMask) => EmptyHit();
		public static RaycastHit2D Raycast(Vector2 origin, Vector2 direction, float distance, int layerMask, float minDepth) => EmptyHit();
		public static RaycastHit2D Raycast(Vector2 origin, Vector2 direction, float distance, int layerMask, float minDepth, float maxDepth) => EmptyHit();
		public static int Raycast(Vector2 origin, Vector2 direction, ContactFilter2D contactFilter, RaycastHit2D[] results) => 0;
		public static int Raycast(Vector2 origin, Vector2 direction, ContactFilter2D contactFilter, RaycastHit2D[] results, float distance) => 0;
		public static int Raycast(Vector2 origin, Vector2 direction, ContactFilter2D contactFilter, System.Collections.Generic.List<RaycastHit2D> results, float distance = Mathf.Infinity) => 0;
		public static int RaycastNonAlloc(Vector2 origin, Vector2 direction, RaycastHit2D[] results) => 0;
		public static int RaycastNonAlloc(Vector2 origin, Vector2 direction, RaycastHit2D[] results, float distance) => 0;
		public static int RaycastNonAlloc(Vector2 origin, Vector2 direction, RaycastHit2D[] results, float distance, int layerMask) => 0;
		public static RaycastHit2D[] RaycastAll(Vector2 origin, Vector2 direction) => Array.Empty<RaycastHit2D>();
		public static RaycastHit2D[] RaycastAll(Vector2 origin, Vector2 direction, float distance) => Array.Empty<RaycastHit2D>();
		public static RaycastHit2D[] RaycastAll(Vector2 origin, Vector2 direction, float distance, int layerMask) => Array.Empty<RaycastHit2D>();

		public static RaycastHit2D Linecast(Vector2 start, Vector2 end) => EmptyHit();
		public static RaycastHit2D Linecast(Vector2 start, Vector2 end, int layerMask) => EmptyHit();
		public static RaycastHit2D Linecast(Vector2 start, Vector2 end, int layerMask, bool includeTriggers) => EmptyHit();
		public static RaycastHit2D[] LinecastAll(Vector2 start, Vector2 end, int layerMask = DefaultRaycastLayers) => Array.Empty<RaycastHit2D>();
		public static int LinecastNonAlloc(Vector2 start, Vector2 end, RaycastHit2D[] results, int layerMask = DefaultRaycastLayers) => 0;

		public static RaycastHit2D CircleCast(Vector2 origin, float radius, Vector2 direction) => EmptyHit();
		public static RaycastHit2D CircleCast(Vector2 origin, float radius, Vector2 direction, float distance) => EmptyHit();
		public static RaycastHit2D CircleCast(Vector2 origin, float radius, Vector2 direction, float distance, int layerMask) => EmptyHit();
		public static RaycastHit2D[] CircleCastAll(Vector2 origin, float radius, Vector2 direction, float distance = Mathf.Infinity, int layerMask = DefaultRaycastLayers) => Array.Empty<RaycastHit2D>();

)UNITYSRC"
R"UNITYSRC(		public static RaycastHit2D BoxCast(Vector2 origin, Vector2 size, float angle, Vector2 direction) => EmptyHit();
		public static RaycastHit2D BoxCast(Vector2 origin, Vector2 size, float angle, Vector2 direction, float distance) => EmptyHit();
		public static RaycastHit2D BoxCast(Vector2 origin, Vector2 size, float angle, Vector2 direction, float distance, int layerMask) => EmptyHit();
		public static RaycastHit2D[] BoxCastAll(Vector2 origin, Vector2 size, float angle, Vector2 direction, float distance = Mathf.Infinity, int layerMask = DefaultRaycastLayers) => Array.Empty<RaycastHit2D>();

		public static RaycastHit2D CapsuleCast(Vector2 origin, Vector2 size, CapsuleDirection2D direction, float angle, Vector2 castDirection, float distance = Mathf.Infinity, int layerMask = DefaultRaycastLayers) => EmptyHit();
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/PlayerPrefs.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Stores and accesses player preferences between game sessions.
	/// Uses Godot's ConfigFile for persistence.
	/// </summary>
	public static class PlayerPrefs
	{
		private static readonly ConfigFile _config = new();
		private static readonly string _path = "user://playerprefs.cfg";
		private static bool _loaded = false;
		private const string Section = "PlayerPrefs";

		private static void EnsureLoaded()
		{
			if (_loaded) return;
			_loaded = true;
			if (FileAccess.FileExists(_path))
				_config.Load(_path);
		}

		public static void SetInt(string key, int value)
		{
			EnsureLoaded();
			_config.SetValue(Section, key, value);
		}

		public static int GetInt(string key, int defaultValue = 0)
		{
			EnsureLoaded();
			if (_config.HasSectionKey(Section, key))
				return (int)_config.GetValue(Section, key);
			return defaultValue;
		}

		public static void SetFloat(string key, float value)
		{
			EnsureLoaded();
			_config.SetValue(Section, key, value);
		}

		public static float GetFloat(string key, float defaultValue = 0f)
		{
			EnsureLoaded();
			if (_config.HasSectionKey(Section, key))
				return (float)_config.GetValue(Section, key);
			return defaultValue;
		}

		public static void SetString(string key, string value)
		{
			EnsureLoaded();
			_config.SetValue(Section, key, value);
		}

		public static string GetString(string key, string defaultValue = "")
		{
			EnsureLoaded();
			if (_config.HasSectionKey(Section, key))
				return (string)_config.GetValue(Section, key);
			return defaultValue;
		}

		public static bool HasKey(string key)
		{
			EnsureLoaded();
			return _config.HasSectionKey(Section, key);
		}

		public static void DeleteKey(string key)
		{
			EnsureLoaded();
			if (_config.HasSectionKey(Section, key))
				_config.EraseSectionKey(Section, key);
		}

		public static void DeleteAll()
		{
			_config.Clear();
			Save();
		}

		public static void Save()
		{
			EnsureLoaded();
			_config.Save(_path);
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/Profiler.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine.Profiling
{
	public static class Profiler
	{
		public static void BeginSample(string label)
		{
			Debug.Log("Profiler.BeginSample not implemented");
		}


		public static void EndSample()
		{
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(Utilities/QualitySettings.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	public enum ShadowQuality
	{
		Disable = 0,
		HardOnly = 1,
		All = 2
	}

	public enum ShadowResolution
	{
		Low = 0,
		Medium = 1,
		High = 2,
		VeryHigh = 3
	}

	public enum ColorSpace
	{
		Uninitialized = -1,
		Gamma = 0,
		Linear = 1
	}

	public enum SkinWeights
	{
		None = 0,
		OneBone = 1,
		TwoBones = 2,
		FourBones = 4,
		Unlimited = 5
	}

	public static class QualitySettings
	{
		public static int vSyncCount { get; set; } = 1;
		public static int antiAliasing { get; set; } = 0;
		public static ColorSpace activeColorSpace { get; set; } = ColorSpace.Linear;
		public static SkinWeights skinWeights { get; set; } = SkinWeights.FourBones;
		public static float meshLodThreshold { get; set; } = 1f;
		public static int masterTextureLimit { get; set; } = 0;
		public static int globalTextureMipmapLimit { get; set; } = 0;
		public static int pixelLightCount { get; set; } = 4;
		public static float shadowDistance { get; set; } = 150f;
		public static float lodBias { get; set; } = 1f;
		public static int maximumLODLevel { get; set; } = 0;
		public static int shadowCascades { get; set; } = 4;
		public static ShadowQuality shadows { get; set; } = ShadowQuality.All;
		public static ShadowResolution shadowResolution { get; set; } = ShadowResolution.High;
		public static AnisotropicFiltering anisotropicFiltering { get; set; } = AnisotropicFiltering.Enable;
		public static bool softParticles { get; set; } = false;
		public static bool realtimeReflectionProbes { get; set; } = true;
		public static bool billboardsFaceCameraPosition { get; set; } = true;

		public static string[] names => new string[] { "Default" };

		public static void SetQualityLevel(int index) { }
		public static void SetQualityLevel(int index, bool applyExpensiveChanges) { }
		public static int GetQualityLevel() => 0;
		public static int AddQualityLevel() => 0;
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/Random.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	public sealed class Random
	{
		private static System.Random _rng = new System.Random();

		//
		// Static Properties
		//
		public static float value
		{
			get { return (float)_rng.NextDouble(); }
		}

		public static Vector2 insideUnitCircle
		{
			get
			{
				float angle = value * Mathf.PI * 2f;
				float r = Mathf.Sqrt(value);
				return new Vector2(Mathf.Cos(angle) * r, Mathf.Sin(angle) * r);
			}
		}

		public static Vector3 insideUnitSphere
		{
			get
			{
				float theta = value * Mathf.PI * 2f;
				float phi = Mathf.Acos(2f * value - 1f);
				float r = Mathf.Pow(value, 1f / 3f);
				float sinPhi = Mathf.Sin(phi);
				return new Vector3(
					r * sinPhi * Mathf.Cos(theta),
					r * sinPhi * Mathf.Sin(theta),
					r * Mathf.Cos(phi));
			}
		}

		public static Vector3 onUnitSphere
		{
			get
			{
				float theta = value * Mathf.PI * 2f;
				float phi = Mathf.Acos(2f * value - 1f);
				float sinPhi = Mathf.Sin(phi);
				return new Vector3(
					sinPhi * Mathf.Cos(theta),
					sinPhi * Mathf.Sin(theta),
					Mathf.Cos(phi));
			}
		}

		public static Quaternion rotation
		{
			get
			{
				return Quaternion.Euler(value * 360f, value * 360f, value * 360f);
			}
		}

		public static Quaternion rotationUniform
		{
			get
			{
				float u1 = value;
				float u2 = value;
				float u3 = value;
				float sqrt1MinusU1 = Mathf.Sqrt(1f - u1);
				float sqrtU1 = Mathf.Sqrt(u1);
				return new Quaternion(
					sqrt1MinusU1 * Mathf.Sin(2f * Mathf.PI * u2),
					sqrt1MinusU1 * Mathf.Cos(2f * Mathf.PI * u2),
					sqrtU1 * Mathf.Sin(2f * Mathf.PI * u3),
					sqrtU1 * Mathf.Cos(2f * Mathf.PI * u3));
			}
		}

		public static Random.State state { get; set; }

		//
		// Static Methods
		//
		public static void InitState(int seed)
		{
			_rng = new System.Random(seed);
		}

		public static float Range(float min, float max)
		{
			return min + (float)_rng.NextDouble() * (max - min);
		}

		public static int Range(int min, int max)
		{
			return _rng.Next(min, max);
		}

		[Obsolete("Use Random.Range instead")]
		public static float RandomRange(float min, float max) => Range(min, max);

		[Obsolete("Use Random.Range instead")]
		public static int RandomRange(int min, int max) => Range(min, max);

		public static Color ColorHSV(float hueMin, float hueMax, float saturationMin, float saturationMax, float valueMin, float valueMax, float alphaMin, float alphaMax)
		{
			float h = Mathf.Lerp(hueMin, hueMax, Random.value);
			float s = Mathf.Lerp(saturationMin, saturationMax, Random.value);
			float v = Mathf.Lerp(valueMin, valueMax, Random.value);
			Color result = Color.HSVToRGB(h, s, v, true);
			result.a = Mathf.Lerp(alphaMin, alphaMax, Random.value);
			return result;
		}

		public static Color ColorHSV(float hueMin, float hueMax, float saturationMin, float saturationMax, float valueMin, float valueMax)
			=> ColorHSV(hueMin, hueMax, saturationMin, saturationMax, valueMin, valueMax, 1f, 1f);

		public static Color ColorHSV(float hueMin, float hueMax, float saturationMin, float saturationMax)
			=> ColorHSV(hueMin, hueMax, saturationMin, saturationMax, 0f, 1f, 1f, 1f);

		public static Color ColorHSV(float hueMin, float hueMax)
			=> ColorHSV(hueMin, hueMax, 0f, 1f, 0f, 1f, 1f, 1f);

		public static Color ColorHSV()
			=> ColorHSV(0f, 1f, 0f, 1f, 0f, 1f, 1f, 1f);

		//
		// Nested Types
		//
		[Serializable]
		public struct State
		{
			[SerializeField]
			private int s0;

			[SerializeField]
			private int s1;

			[SerializeField]
			private int s2;

			[SerializeField]
			private int s3;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/RectTransformUtility.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public static class RectTransformUtility
	{
		public static bool ScreenPointToWorldPointInRectangle(RectTransform rect, Vector2 screenPoint, Camera? cam, out Vector3 worldPoint)
		{
			if (rect == null)
			{
				worldPoint = Vector3.zero;
				return false;
			}
			Vector3 world = cam != null ? cam.ScreenToWorldPoint(new Vector3(screenPoint.x, screenPoint.y, 0f)) : new Vector3(screenPoint.x, screenPoint.y, 0f);
			worldPoint = world;
			return true;
		}

		public static bool ScreenPointToLocalPointInRectangle(RectTransform rect, Vector2 screenPoint, Camera? cam, out Vector2 localPoint)
		{
			if (!ScreenPointToWorldPointInRectangle(rect, screenPoint, cam, out Vector3 world))
			{
				localPoint = Vector2.zero;
				return false;
			}
			Vector3 local = rect.InverseTransformPoint(world);
			localPoint = new Vector2(local.x, local.y);
			return true;
		}

		public static bool RectangleContainsScreenPoint(RectTransform rect, Vector2 screenPoint, Camera? cam)
		{
			if (rect == null)
			{
				return false;
			}
			if (!ScreenPointToLocalPointInRectangle(rect, screenPoint, cam, out Vector2 local))
			{
				return false;
			}
			Rect r = rect.rect;
			return r.Contains(local);
		}

		public static Ray ScreenPointToRay(RectTransform rect, Vector2 screenPoint, Camera? cam)
		{
			if (cam != null)
			{
				return cam.ScreenPointToRay(new Vector3(screenPoint.x, screenPoint.y, 0f));
			}
			return new Ray(new Vector3(screenPoint.x, screenPoint.y, 0f), new Vector3(0f, 0f, 1f));
		}

		public static Vector2 WorldToScreenPoint(Camera cam, Vector3 worldPoint)
		{
			if (cam == null)
			{
				return new Vector2(worldPoint.x, worldPoint.y);
			}
			Vector3 screen = cam.WorldToScreenPoint(worldPoint);
			return new Vector2(screen.x, screen.y);
		}

		public static Bounds CalculateRelativeRectTransformBounds(Transform root)
		{
			return new Bounds(root != null ? root.position : Vector3.zero, Vector3.zero);
		}

		public static Bounds CalculateRelativeRectTransformBounds(Transform trans, Transform child) => CalculateRelativeRectTransformBounds(child);
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/SystemInfo.cs)UNITYPATH", R"UNITYSRC(using System;
using UnityEngine.Rendering;

namespace UnityEngine
{
	public static class SystemInfo
	{
		public static int processorCount => Environment.ProcessorCount;
		public static string processorType => Environment.GetEnvironmentVariable("PROCESSOR_IDENTIFIER") ?? "Unknown";
		public static string graphicsDeviceName => "Redot Renderer";
		public static int graphicsMemorySize => 0;
		public static GraphicsDeviceType graphicsDeviceType => GraphicsDeviceType.Vulkan;
		public static bool graphicsUVStartsAtTop => true;
		public static string operatingSystem => Environment.OSVersion.ToString();
		public static string deviceModel => "PC";
		public static string deviceName => Environment.MachineName;
		public static int systemMemorySize => 0;
		public static int graphicsShaderLevel => 50;
		public static bool supportsComputeShaders => true;
		public static bool supportsInstancing => true;
		public static int maxTextureSize => 4096;
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/Time.cs)UNITYPATH", R"UNITYSRC(using Godot;
using System;
using System.Collections;
using System.Collections.Generic;
using Unity.Collections;


namespace UnityEngine
{
	public static class Time
	{
		public static float time { get; internal set; }
		public static double timeAsDouble => time;
		public static float unscaledTime { get; internal set; }
		public static double unscaledTimeAsDouble => unscaledTime;
		public static float unscaledDeltaTime = 0.0f;
		public static float realtimeSinceStartup { get { return Godot.Time.GetTicksMsec() / 1000.0f; } }
		public static double realtimeSinceStartupAsDouble => Godot.Time.GetTicksMsec() / 1000.0;
		public static int captureFramerate { get; set; } = 0;
		public static float smoothDeltaTime => deltaTime;
		public static float maximumDeltaTime { get; set; } = 0.3333333f;
		public static float captureDeltaTime { get; set; } = 1f;
		public static float timeSinceLevelLoad => time;
		public static float fixedTime => time;
		public static int sleepTimeout { get; set; } = -1;
		public static int targetFrameRate { get; set; } = -1;
		public static int renderedFrameCount => frameCount;
		public static float fixedUnscaledDeltaTime => fixedDeltaTime;
		public static float fixedUnscaledTime => time;
		public static double fixedTimeAsDouble => fixedDeltaTime;
		public static float timeScale { get { return (float)Engine.TimeScale; } set { Engine.TimeScale = value; } }
		public static int frameCount { get { return Engine.GetFramesDrawn(); } }
		public static float deltaTime = 0.0f;
		public static float fixedDeltaTime = 0.0f;
	}
}

namespace Unity.Collections
{
	public enum Allocator
	{
		Invalid = 0,
		None = 1,
		Temp = 2,
		TempJob = 3,
		Persistent = 4
	}

	public enum NativeArrayOptions
	{
		UninitializedMemory = 0,
		ClearMemory = 1
	}

	[AttributeUsage(AttributeTargets.Field | AttributeTargets.Parameter)]
	public sealed class ReadOnlyAttribute : Attribute
	{
	}

	[AttributeUsage(AttributeTargets.Field | AttributeTargets.Parameter)]
	public sealed class WriteOnlyAttribute : Attribute
	{
	}

	[AttributeUsage(AttributeTargets.Field)]
	public sealed class DeallocateOnJobCompletionAttribute : Attribute
	{
	}

	[AttributeUsage(AttributeTargets.Field)]
	public sealed class NativeDisableParallelForRestrictionAttribute : Attribute
	{
	}

	[AttributeUsage(AttributeTargets.Field)]
	public sealed class NativeDisableContainerSafetyRestrictionAttribute : Attribute
	{
	}

	/// <summary>
	/// Managed stand-in for Unity's unmanaged NativeArray. It keeps the same
	/// value-type semantics and indexing surface while backing storage with a
	/// regular array so converted scripts can run without native interop.
	/// </summary>
	public struct NativeArray<T> : IDisposable, IEnumerable<T>, IEquatable<NativeArray<T>> where T : struct
	{
		private T[]? _data;

		public NativeArray(int length, Allocator allocator, NativeArrayOptions options = NativeArrayOptions.ClearMemory)
		{
			_data = new T[Math.Max(0, length)];
		}

		public NativeArray(T[] array, Allocator allocator)
		{
			_data = array ?? Array.Empty<T>();
		}

		public NativeArray(NativeArray<T> array, Allocator allocator)
		{
			_data = array._data == null ? Array.Empty<T>() : (T[])array._data.Clone();
		}

		public int Length => _data?.Length ?? 0;

		public bool IsCreated => _data != null;

		public ref T this[int index]
		{
			get
			{
				if (_data == null)
				{
					throw new ObjectDisposedException(nameof(NativeArray<T>));
				}
				return ref _data[index];
			}
		}

		public void Dispose()
		{
			_data = null;
		}

		public T[] ToArray()
		{
			if (_data == null)
			{
				return Array.Empty<T>();
			}
			T[] copy = new T[_data.Length];
			Array.Copy(_data, copy, _data.Length);
			return copy;
		}

		public void CopyFrom(T[] array)
		{
			if (_data == null || array == null)
			{
				return;
			}
			Array.Copy(array, _data, Math.Min(array.Length, _data.Length));
		}

		public void CopyFrom(NativeArray<T> array)
		{
			if (_data == null || array._data == null)
			{
				return;
			}
			Array.Copy(array._data, _data, Math.Min(array._data.Length, _data.Length));
		}

		public void CopyTo(T[] array)
		{
			if (_data == null || array == null)
			{
				return;
			}
			Array.Copy(_data, array, Math.Min(array.Length, _data.Length));
		}

		public void CopyTo(NativeArray<T> array)
		{
			array.CopyFrom(this);
		}

		public NativeArray<T> GetSubArray(int start, int length)
		{
			if (_data == null)
			{
				return default;
			}
			T[] sub = new T[Math.Max(0, length)];
			Array.Copy(_data, start, sub, 0, Math.Min(sub.Length, Math.Max(0, _data.Length - start)));
			return new NativeArray<T>(sub, Allocator.None);
		}

		public NativeArray<U> Reinterpret<U>() where U : struct
		{
			int count = Length * System.Runtime.InteropServices.Marshal.SizeOf<T>() / Math.Max(1, System.Runtime.InteropServices.Marshal.SizeOf<U>());
			return new NativeArray<U>(new U[count], Allocator.None);
		}

		public NativeArray<T> AsReadOnly() => this;

		public IEnumerator<T> GetEnumerator()
		{
			if (_data == null)
			{
				yield break;
			}
			for (int i = 0; i < _data.Length; i++)
			{
				yield return _data[i];
			}
		}

		IEnumerator IEnumerable.GetEnumerator() => GetEnumerator();

		public bool Equals(NativeArray<T> other) => ReferenceEquals(_data, other._data);

		public override bool Equals(object? obj) => obj is NativeArray<T> other && Equals(other);

		public override int GetHashCode() => _data?.GetHashCode() ?? 0;

		public static bool operator ==(NativeArray<T> left, NativeArray<T> right) => left.Equals(right);

		public static bool operator !=(NativeArray<T> left, NativeArray<T> right) => !left.Equals(right);

		public static implicit operator NativeArray<T>(T[] array) => new NativeArray<T>(array, Allocator.None);
	}

	public struct NativeSlice<T> where T : struct
	{
		private T[]? _data;
		private int _start;
		private int _length;

		public NativeSlice(NativeArray<T> array, int start, int length)
		{
			_data = array.ToArray();
			_start = start;
			_length = length;
		}

		public int Length => _length;
		public T this[int index] => _data![_start + index];
	}

	public static class NativeArrayExtensions
	{
		public static bool IsCreated<T>(this NativeArray<T> array) where T : struct => array.IsCreated;
	}

	public static class NativeSortExtension
	{
		public static void Sort<T>(this NativeArray<T> array) where T : struct, IComparable<T>
		{
			T[] values = array.ToArray();
			Array.Sort(values);
			array.CopyFrom(values);
		}
	}
}

namespace Unity.Collections.LowLevel.Unsafe
{
	[AttributeUsage(AttributeTargets.Field | AttributeTargets.Parameter)]
	public sealed class NativeDisableUnsafePtrRestrictionAttribute : Attribute
	{
	}

	[AttributeUsage(AttributeTargets.Struct)]
	public sealed class NativeContainerAttribute : Attribute
	{
	}

	[AttributeUsage(AttributeTargets.Struct)]
	public sealed class NativeContainerIsReadOnlyAttribute : Attribute
	{
	}

	public static class NativeArrayUnsafeUtility
	{
		public static unsafe NativeArray<T> ConvertExistingDataToNativeArray<T>(void* dataPointer, int length, Unity.Collections.Allocator allocator) where T : struct
		{
			return new NativeArray<T>(length, allocator);
		}

		public static unsafe void* GetUnsafePtr<T>(this Unity.Collections.NativeArray<T> array) where T : struct
		{
			return null;
		}

		public static unsafe void* GetUnsafeReadOnlyPtr<T>(this Unity.Collections.NativeArray<T> array) where T : struct
		{
			return null;
		}
	}
}

namespace Unity.Jobs
{
	public interface IJob
	{
		void Execute();
	}

	public interface IJobParallelFor
	{
		void Execute(int index);
	}

	public interface IJobParallelForTransform
	{
		void Execute(int index, TransformAccess transform);
	}

	public struct TransformAccess
	{
		public UnityEngine.Vector3 position { get; set; }
		public UnityEngine.Quaternion rotation { get; set; }
		public UnityEngine.Vector3 localPosition { get; set; }
		public UnityEngine.Quaternion localRotation { get; set; }
	}

	public struct JobHandle : IEquatable<JobHandle>
)UNITYSRC"
R"UNITYSRC(	{
		public bool IsCompleted => true;

		public void Complete() { }

		public static void ScheduleBatchedJobs() { }

		public bool Equals(JobHandle other) => true;
		public override bool Equals(object? obj) => obj is JobHandle;
		public override int GetHashCode() => 0;
	}

	public static class IJobExtensions
	{
		public static JobHandle Schedule<T>(this T jobData, JobHandle dependsOn = default) where T : struct, IJob
		{
			jobData.Execute();
			return default;
		}

		public static void Run<T>(this T jobData) where T : struct, IJob
		{
			jobData.Execute();
		}
	}

	public static class IJobParallelForExtensions
	{
		public static JobHandle Schedule<T>(this T jobData, int arrayLength, int innerloopBatchCount, JobHandle dependsOn = default) where T : struct, IJobParallelFor
		{
			for (int i = 0; i < arrayLength; i++)
			{
				jobData.Execute(i);
			}
			return default;
		}

		public static void Run<T>(this T jobData, int arrayLength) where T : struct, IJobParallelFor
		{
			for (int i = 0; i < arrayLength; i++)
			{
				jobData.Execute(i);
			}
		}
	}
}

namespace Unity.Burst
{
	public enum FloatPrecision
	{
		Standard = 0,
		High = 1,
		Medium = 2,
		Low = 3
	}

	public enum FloatMode
	{
		Default = 0,
		Strict = 1,
		Deterministic = 2,
		Fast = 3
	}

	[AttributeUsage(AttributeTargets.Class | AttributeTargets.Struct | AttributeTargets.Method | AttributeTargets.Assembly, AllowMultiple = false)]
	public sealed class BurstCompileAttribute : Attribute
	{
		public FloatPrecision FloatPrecision { get; set; } = FloatPrecision.Standard;
		public FloatMode FloatMode { get; set; } = FloatMode.Default;
		public bool CompileSynchronously { get; set; }

		public BurstCompileAttribute() { }
		public BurstCompileAttribute(FloatPrecision floatPrecision, FloatMode floatMode)
		{
			FloatPrecision = floatPrecision;
			FloatMode = floatMode;
		}
	}

	[AttributeUsage(AttributeTargets.Method)]
	public sealed class BurstDiscardAttribute : Attribute
	{
	}

	public static class BurstCompiler
	{
		public static bool IsEnabled => false;
		public static bool CompileSynchronously { get; set; }
		public static void Compile<T>(T jobData) where T : struct { }
		public static void CompileFunctionPointer<T>(T fnPtr) where T : Delegate { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(Utilities/UnityString.cs)UNITYPATH", R"UNITYSRC(using System;

namespace UnityEngine
{
	internal sealed class UnityString
	{
		//
		// Static Methods
		//
		public static string Format (string fmt, params object[] args)
		{
			return string.Format (fmt, args);
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(WWW/WWW.cs)UNITYPATH", R"UNITYSRC(using System.Collections.Generic;
using Godot;

namespace UnityEngine
{
	public partial class WWW : CustomYieldInstruction, System.IDisposable
	{
		HttpRequest? requestNode;

		public string url { get { return _url; } }
		string _url = "";

		byte[] _bytes = new byte[0];
		public byte[] bytes { get { return _bytes; } }
		public string text { get { return System.Text.Encoding.Default.GetString(_bytes); } }
		public Texture2D texture { get { return new Texture2D(bytes); } }
		public string? error { get; private set; }

		bool _isDone = false;
		public bool isDone { get { return _isDone; } }

		UnityWebRequestMethod _method = UnityWebRequestMethod.Get;


		public override bool keepWaiting
		{
			get { return !_isDone; }
		}


		public Dictionary<string, string> responseHeaders
		{
			get
			{
				Debug.Log("WWW.responseHeaders not implemented");
				return new Dictionary<string, string>();
			}
		}


		public WWW(string url)
		{
			_url = url;
			SendRequest();
		}


		public WWW(string url, WWWForm form)
		{
			_url = url;
			_method = UnityWebRequestMethod.Post;
			SendRequest(System.Text.Encoding.Default.GetString(form.data));
		}


		void SendRequest(string requestData = "")
		{
			if ( _url.StartsWith("file://") )
			{
				string path = _url.Substring(7);
				Debug.Log(_url);

				if ( System.IO.File.Exists(path) )
				{
					_bytes = System.IO.File.ReadAllBytes(path);
				}
				else
				{
					error = "Couldn't find file at path: " + path;
				}

				_isDone = true;
			}
			else
			{
				requestNode = new HttpRequest()
				{
					UseThreads = true
				};
				UnityEngineAutoLoad.Instance?.AddChild(requestNode);

				requestNode.RequestCompleted += OnRequestCompleted;

				string[] headers = new string[]
				{
					"Content-Type: application/x-www-form-urlencoded",
					"Content-Length: " + requestData.Length
				};

				requestNode.Request(_url, headers, HttpClient.Method.Get, requestData);
			}
		}


		void OnRequestCompleted(long result, long responseCode, string[] headers, byte[] body)
		{
			_bytes = body;
			_isDone = true;

			requestNode?.QueueFree();
		}


		public void Dispose()
		{
			requestNode?.QueueFree();
			requestNode = null;
		}


		internal enum UnityWebRequestMethod
		{
			Get,
			Head,
			Post,
			Put,
			Delete,
			Options,
			Trace,
			Connect,
			Max
		}


		public static string EscapeURL(string s)
		{
            return s.URIEncode();
		}


		public static string UnEscapeURL(string s)
		{
            return s.URIDecode();
		}


		public AudioClip? GetAudioClip()
		{
			Debug.Log("Implement getting audio clips");
			return null;
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(WWW/WWWForm.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using UnityEngine.Internal;

namespace UnityEngine
{
	public class WWWForm
	{
		//
		// Fields
		//
		private List<byte[]> formData;

		private List<string> fieldNames;

		private List<string> fileNames;

		private List<string> types;

		private byte[] boundary;

		private bool containsFiles = false;

		//
		// Static Properties
		//
		internal static Encoding DefaultEncoding {
			get {
				return Encoding.ASCII;
			}
		}

		//
		// Properties
		//
		public byte[] data {
			get {
				byte[] result;
				if (this.containsFiles) {
					byte[] bytes = DefaultEncoding.GetBytes ("--");
					byte[] bytes2 = DefaultEncoding.GetBytes ("\r\n");
					byte[] bytes3 = DefaultEncoding.GetBytes ("Content-Type: ");
					byte[] bytes4 = DefaultEncoding.GetBytes ("Content-disposition: form-data; name=\"");
					byte[] bytes5 = DefaultEncoding.GetBytes ("\"");
					byte[] bytes6 = DefaultEncoding.GetBytes ("; filename=\"");
					using (MemoryStream memoryStream = new MemoryStream (1024)) {
						for (int i = 0; i < this.formData.Count; i++) {
							memoryStream.Write (bytes2, 0, bytes2.Length);
							memoryStream.Write (bytes, 0, bytes.Length);
							memoryStream.Write (this.boundary, 0, this.boundary.Length);
							memoryStream.Write (bytes2, 0, bytes2.Length);
							memoryStream.Write (bytes3, 0, bytes3.Length);
							byte[] bytes7 = Encoding.UTF8.GetBytes (this.types [i]);
							memoryStream.Write (bytes7, 0, bytes7.Length);
							memoryStream.Write (bytes2, 0, bytes2.Length);
							memoryStream.Write (bytes4, 0, bytes4.Length);
							string text = "";
							string text2 = this.fieldNames [i];
							if (!WWWTranscoder.SevenBitClean (text2, Encoding.UTF8) || text2.IndexOf ("=?") > -1) {
								text2 = string.Concat (new string[] {
									"=?",
									text,
									"?Q?",
									WWWTranscoder.QPEncode (text2, Encoding.UTF8),
									"?="
								});
							}
							byte[] bytes8 = Encoding.UTF8.GetBytes (text2);
							memoryStream.Write (bytes8, 0, bytes8.Length);
							memoryStream.Write (bytes5, 0, bytes5.Length);
							if (this.fileNames [i] != null) {
								string text3 = this.fileNames [i];
								if (!WWWTranscoder.SevenBitClean (text3, Encoding.UTF8) || text3.IndexOf ("=?") > -1) {
									text3 = string.Concat (new string[] {
										"=?",
										text,
										"?Q?",
										WWWTranscoder.QPEncode (text3, Encoding.UTF8),
										"?="
									});
								}
								byte[] bytes9 = Encoding.UTF8.GetBytes (text3);
								memoryStream.Write (bytes6, 0, bytes6.Length);
								memoryStream.Write (bytes9, 0, bytes9.Length);
								memoryStream.Write (bytes5, 0, bytes5.Length);
							}
							memoryStream.Write (bytes2, 0, bytes2.Length);
							memoryStream.Write (bytes2, 0, bytes2.Length);
							byte[] array = this.formData [i];
							memoryStream.Write (array, 0, array.Length);
						}
						memoryStream.Write (bytes2, 0, bytes2.Length);
						memoryStream.Write (bytes, 0, bytes.Length);
						memoryStream.Write (this.boundary, 0, this.boundary.Length);
						memoryStream.Write (bytes, 0, bytes.Length);
						memoryStream.Write (bytes2, 0, bytes2.Length);
						result = memoryStream.ToArray ();
						return result;
					}
				}
				byte[] bytes10 = DefaultEncoding.GetBytes ("&");
				byte[] bytes11 = DefaultEncoding.GetBytes ("=");
				using (MemoryStream memoryStream2 = new MemoryStream (1024)) {
					for (int j = 0; j < this.formData.Count; j++) {
						byte[] array2 = WWWTranscoder.URLEncode (Encoding.UTF8.GetBytes (this.fieldNames [j]));
						byte[] toEncode = this.formData [j];
						byte[] array3 = WWWTranscoder.URLEncode (toEncode);
						if (j > 0) {
							memoryStream2.Write (bytes10, 0, bytes10.Length);
						}
						memoryStream2.Write (array2, 0, array2.Length);
						memoryStream2.Write (bytes11, 0, bytes11.Length);
						memoryStream2.Write (array3, 0, array3.Length);
					}
					result = memoryStream2.ToArray ();
				}
				return result;
			}
		}

		public Dictionary<string, string> headers {
			get {
				Dictionary<string, string> dictionary = new Dictionary<string, string> ();
				if (this.containsFiles) {
					dictionary ["Content-Type"] = "multipart/form-data; boundary=\"" + Encoding.UTF8.GetString (this.boundary, 0, this.boundary.Length) + "\"";
				} else {
					dictionary ["Content-Type"] = "application/x-www-form-urlencoded";
				}
				return dictionary;
			}
		}

		//
		// Constructors
		//
		public WWWForm ()
		{
			this.formData = new List<byte[]> ();
			this.fieldNames = new List<string> ();
			this.fileNames = new List<string> ();
			this.types = new List<string> ();
			this.boundary = new byte[40];
			for (int i = 0; i < 40; i++) {
				int num = Random.Range (48, 110);
				if (num > 57) {
					num += 7;
				}
				if (num > 90) {
					num += 6;
				}
				boundary [i] = (byte)num;
			}
		}

		//
		// Methods
		//
		[ExcludeFromDocs]
		public void AddBinaryData (string fieldName, byte[] contents)
		{
			this.AddBinaryData (fieldName, contents, null, null);
		}

		[ExcludeFromDocs]
		public void AddBinaryData (string fieldName, byte[] contents, string fileName)
		{
			this.AddBinaryData (fieldName, contents, fileName, null);
		}

		public void AddBinaryData (string fieldName, byte[] contents, [DefaultValue ("null")] string fileName, [DefaultValue ("null")] string mimeType)
		{
			this.containsFiles = true;
			bool flag = contents.Length > 8 && contents [0] == 137 && contents [1] == 80 && contents [2] == 78 && contents [3] == 71 && contents [4] == 13 && contents [5] == 10 && contents [6] == 26 && contents [7] == 10;
			if (fileName == null) {
				fileName = fieldName + ((!flag) ? ".dat" : ".png");
			}
			if (mimeType == null) {
				if (flag) {
					mimeType = "image/png";
				} else {
					mimeType = "application/octet-stream";
				}
			}
			this.fieldNames.Add (fieldName);
			this.fileNames.Add (fileName);
			this.formData.Add (contents);
			this.types.Add (mimeType);
		}

		public void AddField (string fieldName, string value)
		{
			this.AddField (fieldName, value, Encoding.UTF8);
		}

		public void AddField (string fieldName, string value, Encoding e)
		{
			this.fieldNames.Add (fieldName);
			this.fileNames.Add (null);
			this.formData.Add (e.GetBytes (value));
			this.types.Add ("text/plain; charset=\"" + e.WebName + "\"");
		}

		public void AddField (string fieldName, int i)
		{
			this.AddField (fieldName, i.ToString ());
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(WWW/WWWTranscoder.cs)UNITYPATH", R"UNITYSRC(using System;
using System.IO;
using System.Text;

namespace UnityEngine
{
	internal class WWWTranscoder
	{
		//
		// Static Fields
		//
		private static byte[] ucHexChars = WWWForm.DefaultEncoding.GetBytes ("0123456789ABCDEF");

		private static byte[] lcHexChars = WWWForm.DefaultEncoding.GetBytes ("0123456789abcdef");

		private static byte urlEscapeChar = 37;

		private static byte urlSpace = 43;

		private static byte[] urlForbidden = WWWForm.DefaultEncoding.GetBytes ("@&;:<>=?\"'/\\!#%+$,{}|^[]`");

		private static byte qpEscapeChar = 61;

		private static byte qpSpace = 95;

		private static byte[] qpForbidden = WWWForm.DefaultEncoding.GetBytes ("&;=?\"'%+_");

		//
		// Static Methods
		//
		private static byte[] Byte2Hex (byte b, byte[] hexChars)
		{
			return new byte[] {
				hexChars [b >> 4],
				hexChars [(int)(b & 15)]
			};
		}

		private static bool ByteArrayContains (byte[] array, byte b)
		{
			int num = array.Length;
			bool result;
			for (int i = 0; i < num; i++) {
				if (array [i] == b) {
					result = true;
					return result;
				}
			}
			result = false;
			return result;
		}

		public static byte[] Decode (byte[] input, byte escapeChar, byte space)
		{
			byte[] result;
			using (MemoryStream memoryStream = new MemoryStream (input.Length)) {
				for (int i = 0; i < input.Length; i++) {
					if (input [i] == space) {
						memoryStream.WriteByte (32);
					} else if (input [i] == escapeChar && i + 2 < input.Length) {
						i++;
						memoryStream.WriteByte (WWWTranscoder.Hex2Byte (input, i++));
					} else {
						memoryStream.WriteByte (input [i]);
					}
				}
				result = memoryStream.ToArray ();
			}
			return result;
		}

		public static byte[] Encode (byte[] input, byte escapeChar, byte space, byte[] forbidden, bool uppercase)
		{
			byte[] result;
			using (MemoryStream memoryStream = new MemoryStream (input.Length * 2)) {
				for (int i = 0; i < input.Length; i++) {
					if (input [i] == 32) {
						memoryStream.WriteByte (space);
					} else if (input [i] < 32 || input [i] > 126 || WWWTranscoder.ByteArrayContains (forbidden, input [i])) {
						memoryStream.WriteByte (escapeChar);
						memoryStream.Write (WWWTranscoder.Byte2Hex (input [i], (!uppercase) ? WWWTranscoder.lcHexChars : WWWTranscoder.ucHexChars), 0, 2);
					} else {
						memoryStream.WriteByte (input [i]);
					}
				}
				result = memoryStream.ToArray ();
			}
			return result;
		}

		private static byte Hex2Byte (byte[] b, int offset)
		{
			byte b2 = 0;
			byte result;
			for (int i = offset; i < offset + 2; i++) {
				b2 *= 16;
				int num = (int)b [i];
				if (num >= 48 && num <= 57) {
					num -= 48;
				} else if (num >= 65 && num <= 75) {
					num -= 55;
				} else if (num >= 97 && num <= 102) {
					num -= 87;
				}
				if (num > 15) {
					result = 63;
					return result;
				}
				b2 += (byte)num;
			}
			result = b2;
			return result;
		}

		public static byte[] QPDecode (byte[] toEncode)
		{
			return WWWTranscoder.Decode (toEncode, WWWTranscoder.qpEscapeChar, WWWTranscoder.qpSpace);
		}

		public static string QPDecode (string toEncode, Encoding e)
		{
			byte[] array = WWWTranscoder.Decode (WWWForm.DefaultEncoding.GetBytes (toEncode), WWWTranscoder.qpEscapeChar, WWWTranscoder.qpSpace);
			return e.GetString (array, 0, array.Length);
		}

		public static string QPDecode (string toEncode)
		{
			return WWWTranscoder.QPDecode (toEncode, Encoding.UTF8);
		}

		public static string QPEncode (string toEncode)
		{
			return WWWTranscoder.QPEncode (toEncode, Encoding.UTF8);
		}

		public static string QPEncode (string toEncode, Encoding e)
		{
			byte[] array = WWWTranscoder.Encode (e.GetBytes (toEncode), WWWTranscoder.qpEscapeChar, WWWTranscoder.qpSpace, WWWTranscoder.qpForbidden, true);
			return WWWForm.DefaultEncoding.GetString (array, 0, array.Length);
		}

		public static byte[] QPEncode (byte[] toEncode)
		{
			return WWWTranscoder.Encode (toEncode, WWWTranscoder.qpEscapeChar, WWWTranscoder.qpSpace, WWWTranscoder.qpForbidden, true);
		}

		public static bool SevenBitClean (string s, Encoding e)
		{
			return WWWTranscoder.SevenBitClean (e.GetBytes (s));
		}

		public static bool SevenBitClean (string s)
		{
			return WWWTranscoder.SevenBitClean (s, Encoding.UTF8);
		}

		public static bool SevenBitClean (byte[] input)
		{
			bool result;
			for (int i = 0; i < input.Length; i++) {
				if (input [i] < 32 || input [i] > 126) {
					result = false;
					return result;
				}
			}
			result = true;
			return result;
		}

		public static string URLDecode (string toEncode)
		{
			return WWWTranscoder.URLDecode (toEncode, Encoding.UTF8);
		}

		public static string URLDecode (string toEncode, Encoding e)
		{
			byte[] array = WWWTranscoder.Decode (WWWForm.DefaultEncoding.GetBytes (toEncode), WWWTranscoder.urlEscapeChar, WWWTranscoder.urlSpace);
			return e.GetString (array, 0, array.Length);
		}

		public static byte[] URLDecode (byte[] toEncode)
		{
			return WWWTranscoder.Decode (toEncode, WWWTranscoder.urlEscapeChar, WWWTranscoder.urlSpace);
		}

		public static byte[] URLEncode (byte[] toEncode)
		{
			return WWWTranscoder.Encode (toEncode, WWWTranscoder.urlEscapeChar, WWWTranscoder.urlSpace, WWWTranscoder.urlForbidden, false);
		}

		public static string URLEncode (string toEncode, Encoding e)
		{
			byte[] array = WWWTranscoder.Encode (e.GetBytes (toEncode), WWWTranscoder.urlEscapeChar, WWWTranscoder.urlSpace, WWWTranscoder.urlForbidden, false);
			return WWWForm.DefaultEncoding.GetString (array, 0, array.Length);
		}

		public static string URLEncode (string toEncode)
		{
			return WWWTranscoder.URLEncode (toEncode, Encoding.UTF8);
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(WWW/WebRequestUtils.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Text.RegularExpressions;
using UnityEngine.Scripting;

namespace UnityEngineInternal
{
	internal static class WebRequestUtils
	{
		//
		// Static Fields
		//
		private static Regex domainRegex = new Regex ("^\\s*\\w+(?:\\.\\w+)+\\s*$");

		//
		// Static Methods
		//
		internal static string MakeInitialUrl (string targetUrl, string localUrl)
		{
			string result;
			if (targetUrl.StartsWith ("jar:file://")) {
				result = targetUrl;
			} else {
				Uri uri = new Uri (localUrl);
				if (targetUrl.StartsWith ("//")) {
					targetUrl = uri.Scheme + ":" + targetUrl;
				}
				if (targetUrl.StartsWith ("/")) {
					targetUrl = uri.Scheme + "://" + uri.Host + targetUrl;
				}
				if (WebRequestUtils.domainRegex.IsMatch (targetUrl)) {
					targetUrl = uri.Scheme + "://" + targetUrl;
				}
				Uri uri2 = null;
				try {
					uri2 = new Uri (targetUrl);
				} catch (FormatException ex) {
					try {
						uri2 = new Uri (uri, targetUrl);
					} catch (FormatException) {
						throw ex;
					}
				}
				result = ((!targetUrl.Contains ("%")) ? uri2.AbsoluteUri : uri2.OriginalString);
			}
			return result;
		}

		[RequiredByNativeCode]
		internal static string RedirectTo (string baseUri, string redirectUri)
		{
			Uri uri;
			if (redirectUri [0] == '/') {
				uri = new Uri (redirectUri, UriKind.Relative);
			} else {
				uri = new Uri (redirectUri, UriKind.RelativeOrAbsolute);
			}
			string absoluteUri;
			if (uri.IsAbsoluteUri) {
				absoluteUri = uri.AbsoluteUri;
			} else {
				Uri baseUri2 = new Uri (baseUri, UriKind.Absolute);
				Uri uri2 = new Uri (baseUri2, uri);
				absoluteUri = uri2.AbsoluteUri;
			}
			return absoluteUri;
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(YieldInstructions/AsyncOperation.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using UnityEngine.Scripting;

namespace UnityEngine
{
	[RequiredByNativeCode]
	[StructLayout (LayoutKind.Sequential)]
	public class AsyncOperation : YieldInstruction
	{
		//
		// Fields
		//
		internal IntPtr m_Ptr;

		//
		// Properties
		//
		public bool allowSceneActivation
		{
			get;
			set;
		}

		public bool isDone
		{
			get;
			internal set;
		}

		public int priority
		{
			get;
			set;
		}

		public float progress
		{
			get;
			internal set;
		}

		//
		// Constructors
		//
		~AsyncOperation ()
		{
			this.InternalDestroy ();
		}

		//
		// Methods
		//
		private void InternalDestroy ()
		{
			Debug.Log("Destroy me here");
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(YieldInstructions/Coroutine.cs)UNITYPATH", R"UNITYSRC(using System.Collections;
using System.Runtime.InteropServices;
using UnityEngine.Scripting;

namespace UnityEngine
{
	[RequiredByNativeCode]
	[StructLayout (LayoutKind.Sequential)]
	public sealed class Coroutine : CustomYieldInstruction
	{
		internal IEnumerator enumerator;


		public Coroutine (IEnumerator routine)
		{
			this.enumerator = routine;
		}


		public override bool keepWaiting
		{
			get
			{
				return enumerator.MoveNext();
			}
		}
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(YieldInstructions/CustomYieldInstruction.cs)UNITYPATH", R"UNITYSRC(using Godot;
using System.Collections;

namespace UnityEngine
{
	public abstract class CustomYieldInstruction : Object, IEnumerator
	{
		//
		// Properties
		//
		public object Current {
			get {
				return null;
			}
		}

		public abstract bool keepWaiting {
			get;
		}

		//
		// Methods
		//
		public bool MoveNext ()
		{
			return keepWaiting;
		}

		public void Reset ()
		{
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(YieldInstructions/WaitForEndOfFrame.cs)UNITYPATH", R"UNITYSRC(using System.Collections;

namespace UnityEngine
{
	/// <summary>
	/// Waits until the end of the frame after all rendering has completed.
	/// In Godot, this is equivalent to a single frame yield.
	/// </summary>
	public sealed class WaitForEndOfFrame : IEnumerator
	{
		public object Current => null!;
		public bool MoveNext() => false;
		public void Reset() { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(YieldInstructions/WaitForFixedUpdate.cs)UNITYPATH", R"UNITYSRC(using System.Collections;

namespace UnityEngine
{
	/// <summary>
	/// Suspends the coroutine until the next fixed-rate frame update.
	/// In Godot, yields one physics frame.
	/// </summary>
	public sealed class WaitForFixedUpdate : IEnumerator
	{
		public object Current => null!;
		public bool MoveNext() => false;
		public void Reset() { }
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(YieldInstructions/WaitForSeconds.cs)UNITYPATH", R"UNITYSRC(namespace UnityEngine
{
	public class WaitForSeconds : CustomYieldInstruction
	{
		public float finishTime;


		public WaitForSeconds (float seconds)
		{
			finishTime = Time.time + seconds;
		}


		public override bool keepWaiting
		{
			get
			{
				return finishTime > Time.time;
			}
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(YieldInstructions/WaitForSecondsRealtime.cs)UNITYPATH", R"UNITYSRC(using Godot;

namespace UnityEngine
{
	public class WaitForSecondsRealtime : CustomYieldInstruction
	{
		public float finishTime;


		public WaitForSecondsRealtime (float seconds)
		{
			finishTime = Time.realtimeSinceStartup + seconds;
		}


		public override bool keepWaiting
		{
			get
			{
				return finishTime > Time.realtimeSinceStartup;
			}
		}
	}
})UNITYSRC" },
	{ R"UNITYPATH(YieldInstructions/WaitUntil.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections;

namespace UnityEngine
{
	/// <summary>
	/// Suspends the coroutine execution until the supplied delegate evaluates to true.
	/// </summary>
	public sealed class WaitUntil : CustomYieldInstruction
	{
		private readonly Func<bool> _predicate;

		public WaitUntil(Func<bool> predicate)
		{
			_predicate = predicate ?? throw new ArgumentNullException(nameof(predicate));
		}

		public override bool keepWaiting => !_predicate();
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(YieldInstructions/WaitWhile.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Collections;

namespace UnityEngine
{
	/// <summary>
	/// Suspends the coroutine execution until the supplied delegate evaluates to false.
	/// </summary>
	public sealed class WaitWhile : CustomYieldInstruction
	{
		private readonly Func<bool> _predicate;

		public WaitWhile(Func<bool> predicate)
		{
			_predicate = predicate ?? throw new ArgumentNullException(nameof(predicate));
		}

		public override bool keepWaiting => _predicate();
	}
}
)UNITYSRC" },
	{ R"UNITYPATH(YieldInstructions/YieldInstruction.cs)UNITYPATH", R"UNITYSRC(using System;
using System.Runtime.InteropServices;
using UnityEngine.Scripting;

namespace UnityEngine
{
	[UsedByNativeCode]
	[StructLayout (LayoutKind.Sequential)]
	public class YieldInstruction
	{
	}
}
)UNITYSRC" },
};
static const int kFileCount = 180;

static const char *const kLicense = R"UNITYLIC(MIT License

Copyright (c) 2017 Nathan Warden

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
)UNITYLIC";

} // namespace UnityCompatData

// clang-format on

namespace UnityCompat {

String make_assembly_name(const String &p_project_name) {
	String name;
	for (int i = 0; i < p_project_name.length(); i++) {
		const char32_t c = p_project_name[i];
		const bool valid = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
		name += valid ? String::chr(c) : String("_");
	}
	if (name.is_empty()) {
		name = "RedotProject";
	}
	if (name[0] >= '0' && name[0] <= '9') {
		name = "_" + name;
	}
	return name;
}

String autoload_script_path() {
	return "res://Scripts/GodotCompatibility/UnityEngineAutoLoad.cs";
}

Error write_sources(const String &p_project_dir, Ref<ProjectImportReport> p_report, const String &p_scripts_folder) {
	const String scripts_root = p_project_dir.path_join(p_scripts_folder);
	Error err = ProjectImportUtils::ensure_dir(scripts_root);
	ERR_FAIL_COND_V(err != OK, err);

	int written = 0;
	for (int i = 0; i < UnityCompatData::kFileCount; i++) {
		const UnityCompatData::SourceFile &file = UnityCompatData::kFiles[i];
		const String destination = scripts_root.path_join(String::utf8(file.path));
		err = ProjectImportUtils::ensure_dir(destination.get_base_dir());
		if (err != OK) {
			continue;
		}
		if (ProjectImportUtils::write_text(destination, String::utf8(file.contents)) == OK) {
			written++;
		}
	}
	ProjectImportUtils::write_text(scripts_root.path_join("UnityEngineCompat.LICENSE"), String::utf8(UnityCompatData::kLicense));
	ProjectImportUtils::write_text(scripts_root.path_join("UnityEngineCompat.md"),
			"# UnityEngine Compatibility Layer\n\n"
			"These C# sources provide a UnityEngine/UnityEngine.UI API layer on top of Redot for scripts\n"
			"converted from Unity by the Redot project converter. They are based on the MIT-licensed\n"
			"unity-godot-compat project (Copyright (c) 2017 Nathan Warden) and adapted for Redot's\n"
			"direct node attachment model. See UnityEngineCompat.LICENSE for the full license text.\n");
	if (p_report.is_valid()) {
		if (written == UnityCompatData::kFileCount) {
			p_report->info(vformat("Folded the UnityEngine compatibility layer (%d C# files) into %s.", written, p_scripts_folder));
		} else {
			p_report->warning(vformat("Only %d of %d UnityEngine compatibility files could be written.", written, UnityCompatData::kFileCount), scripts_root);
		}
	}
	return written == UnityCompatData::kFileCount ? OK : ERR_CANT_CREATE;
}

static String _solution_guid(const String &p_seed) {
	const String md5 = p_seed.md5_text().to_upper();
	return vformat("%s-%s-%s-%s-%s", md5.substr(0, 8), md5.substr(8, 4), md5.substr(12, 4), md5.substr(16, 4), md5.substr(20, 12));
}

static String _csproj_text(const String &p_assembly_name, const String &p_project_name) {
	return vformat(
			"<Project Sdk=\"Redot.NET.Sdk/26.1.0\">\n"
			"  <PropertyGroup>\n"
			"    <TargetFramework>net10.0</TargetFramework>\n"
			"    <EnableDynamicLoading>true</EnableDynamicLoading>\n"
			"    <Nullable>disable</Nullable>\n"
			"    <AllowUnsafeBlocks>true</AllowUnsafeBlocks>\n"
			"    <AssemblyName>%s</AssemblyName>\n"
			"    <RootNamespace>%s</RootNamespace>\n"
			"    <DefineConstants>$(DefineConstants);UNITY_5_3_OR_NEWER;UNITY_2017_1_OR_NEWER;UNITY_2018_1_OR_NEWER;UNITY_2019_1_OR_NEWER;UNITY_2020_1_OR_NEWER;UNITY_2021_1_OR_NEWER;UNITY_2022_1_OR_NEWER;UNITY_2022_2_OR_NEWER;UNITY_2022_3_OR_NEWER;UNITY_2023_1_OR_NEWER;UNITY_STANDALONE;UNITY_STANDALONE_WIN;UNITY_64</DefineConstants>\n"
			"    <NoWarn>$(NoWarn);CS8632;CS0618</NoWarn>\n"
			"  </PropertyGroup>\n"
			"  <ItemGroup>\n"
			"    <!-- Unity source scripts are kept untouched in Assets/ for reference; only converted scripts compile. -->\n"
			"    <Compile Remove=\"Assets/**/*.cs\" />\n"
			"    <Compile Remove=\"Assets/**/*.asmdef\" />\n"
			"  </ItemGroup>\n"
			"</Project>\n",
			p_assembly_name, p_assembly_name);
}

static String _solution_text(const String &p_assembly_name, const String &p_project_dir) {
	const String guid = _solution_guid(p_project_dir);
	return vformat(
			"Microsoft Visual Studio Solution File, Format Version 12.00\n"
			"# Visual Studio Version 17\n"
			"VisualStudioVersion = 17.0.31903.59\n"
			"MinimumVisualStudioVersion = 10.0.40219.1\n"
			"Project(\"{FAE04EC0-301F-11D3-BF4B-00C04F79EFBC}\") = \"%s\", \"%s.csproj\", \"{%s}\"\n"
			"EndProject\n"
			"Global\n"
			"\tGlobalSection(SolutionConfigurationPlatforms) = preSolution\n"
			"\t\tDebug|Any CPU = Debug|Any CPU\n"
			"\t\tExportDebug|Any CPU = ExportDebug|Any CPU\n"
			"\t\tExportRelease|Any CPU = ExportRelease|Any CPU\n"
			"\tEndGlobalSection\n"
			"\tGlobalSection(ProjectConfigurationPlatforms) = postSolution\n"
			"\t\t{%s}.Debug|Any CPU.ActiveCfg = Debug|Any CPU\n"
			"\t\t{%s}.Debug|Any CPU.Build.0 = Debug|Any CPU\n"
			"\t\t{%s}.ExportDebug|Any CPU.ActiveCfg = ExportDebug|Any CPU\n"
			"\t\t{%s}.ExportDebug|Any CPU.Build.0 = ExportDebug|Any CPU\n"
			"\t\t{%s}.ExportRelease|Any CPU.ActiveCfg = ExportRelease|Any CPU\n"
			"\t\t{%s}.ExportRelease|Any CPU.Build.0 = ExportRelease|Any CPU\n"
			"\tEndGlobalSection\n"
			"EndGlobal\n",
			p_assembly_name, p_assembly_name, guid,
			guid, guid, guid, guid, guid, guid);
}

Error write_project_files(const String &p_project_dir, const String &p_assembly_name) {
	const String name = make_assembly_name(p_assembly_name);
	Error err = ProjectImportUtils::write_text(p_project_dir.path_join(name + ".csproj"), _csproj_text(name, p_assembly_name));
	if (err != OK) {
		return err;
	}
	return ProjectImportUtils::write_text(p_project_dir.path_join(name + ".sln"), _solution_text(name, p_project_dir));
}

} // namespace UnityCompat

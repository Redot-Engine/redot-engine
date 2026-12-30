using System;
using System.Collections.Generic;
using System.Linq;
using System.Runtime.CompilerServices;
using Godot;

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
			}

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

using System;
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

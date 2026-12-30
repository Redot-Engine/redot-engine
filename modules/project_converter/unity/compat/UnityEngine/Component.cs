namespace UnityEngine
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

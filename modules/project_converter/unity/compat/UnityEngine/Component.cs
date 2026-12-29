namespace UnityEngine
{
	/// <summary>
	/// Base class for everything attached to a GameObject.
	/// </summary>
	public class Component : Object, IComponent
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

		public T? GetComponent<T>() where T : class, IComponent, new()
			=> gameObject.GetComponent<T>();

		public T[] GetComponents<T>() where T : class, IComponent, new()
			=> gameObject.GetComponents<T>();

		public T? GetComponentInChildren<T>() where T : class, IComponent, new()
			=> gameObject.GetComponentInChildren<T>();

		public T? GetComponentInChildren<T>(bool includeInactive) where T : class, IComponent, new()
			=> gameObject.GetComponentInChildren<T>(includeInactive);

		public T[] GetComponentsInChildren<T>() where T : class, IComponent, new()
			=> gameObject.GetComponentsInChildren<T>();

		public T[] GetComponentsInChildren<T>(bool includeInactive) where T : class, IComponent, new()
			=> gameObject.GetComponentsInChildren<T>(includeInactive);

		public T? GetComponentInParent<T>() where T : class, IComponent, new()
			=> gameObject.GetComponentInParent<T>();

		public T[] GetComponentsInParent<T>() where T : class, IComponent, new()
			=> gameObject.GetComponentsInParent<T>();
	}
}

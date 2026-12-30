using System;
using System.Collections.Generic;
using UnityEngine;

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
			foreach (VolumeComponent value in _components.Values)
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

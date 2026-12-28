using System;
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

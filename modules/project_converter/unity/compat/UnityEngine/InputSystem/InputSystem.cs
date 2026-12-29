using System;
using System.Collections.Generic;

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
		F12 = 75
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

		public IReadOnlyList<InputActionMap> actionMaps => _actionMaps;
		public bool enabled { get; private set; }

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
			return null;
		}

		public InputActionMap? FindActionMap(string name)
		{
			foreach (InputActionMap map in _actionMaps)
			{
				if (map.name == name)
				{
					return map;
				}
			}
			return null;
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

	public partial class PlayerInput : Component
	{
		public InputActionAsset? actions { get; set; }
		public string defaultControlMapName { get; set; } = "";
		public bool inputEnabled { get; set; } = true;
		public void ActivateInput() { inputEnabled = true; }
		public void DeactivateInput() { inputEnabled = false; }
		public void SwitchCurrentControlScheme(params string[] controlSchemes) { }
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

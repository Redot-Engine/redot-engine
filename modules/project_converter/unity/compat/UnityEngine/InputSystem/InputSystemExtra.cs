using System;
using System.Collections;
using System.Collections.Generic;
using UnityEngine.InputSystem.Utilities;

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
		public KeyControl? equalsKey { get; set; } = MakeKey(Key.Equals);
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
		public PlayerInput? playerPrefab { get; set; }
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

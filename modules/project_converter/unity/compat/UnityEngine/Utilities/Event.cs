using Godot;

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

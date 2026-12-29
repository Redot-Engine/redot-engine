using Godot;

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

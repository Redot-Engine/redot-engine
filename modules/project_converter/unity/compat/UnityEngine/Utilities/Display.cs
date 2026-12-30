using System.Collections.Generic;
using Godot;

namespace UnityEngine
{
	public class Display
	{
		private static readonly List<Display> _displays = new List<Display>();

		public static Display main
		{
			get
			{
				if (_displays.Count == 0)
				{
					_displays.Add(new Display(0));
				}
				return _displays[0];
			}
		}

		public static Display[] displays => new[] { main };

		public int displayIndex { get; }

		public Display() : this(0) { }

		internal Display(int index)
		{
			displayIndex = index;
		}

		public int systemWidth
		{
			get
			{
				Godot.Vector2I size = DisplayServer.ScreenGetSize(displayIndex);
				return size.X > 0 ? size.X : GetViewportWidth();
			}
		}

		public int systemHeight
		{
			get
			{
				Godot.Vector2I size = DisplayServer.ScreenGetSize(displayIndex);
				return size.Y > 0 ? size.Y : GetViewportHeight();
			}
		}

		public int renderingWidth => GetViewportWidth();
		public int renderingHeight => GetViewportHeight();

		public RectInt systemExtents => new RectInt(0, 0, systemWidth, systemHeight);
		public bool active => displayIndex == 0;

		public void Activate() { }
		public void SetRenderingResolution(int w, int h) { }
		public void SetParams(int width, int height, int x, int y) { }

		private static int GetViewportWidth()
		{
			return UnityEngineAutoLoad.Instance?.GetViewport()?.GetVisibleRect().Size.X is float w && w > 0 ? (int)w : 1280;
		}

		private static int GetViewportHeight()
		{
			return UnityEngineAutoLoad.Instance?.GetViewport()?.GetVisibleRect().Size.Y is float h && h > 0 ? (int)h : 720;
		}
	}
}

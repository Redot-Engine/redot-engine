using Godot;

namespace UnityEngine
{
	public class Sprite : Object
	{
		public Texture2D? texture { get; set; }
		public Rect rect { get; set; }
		public Vector2 pivot { get; set; } = new Vector2(0.5f, 0.5f);
		public float pixelsPerUnit { get; set; } = 100f;
		public Bounds bounds => new Bounds(Vector3.zero, Vector3.one);
	}
}

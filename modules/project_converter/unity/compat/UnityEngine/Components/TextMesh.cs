namespace UnityEngine
{
	public enum TextAlignment
	{
		Left = 0,
		Center = 1,
		Right = 2
	}

	/// <summary>
	/// Legacy 3D text mesh component. Provides the common API surface and keeps
	/// its state so converted scripts can create and configure it safely.
	/// </summary>
	public class TextMesh : ComponentBase
	{
		public string text { get; set; } = "";
		public Font? font { get; set; }
		public int fontSize { get; set; } = 0;
		public FontStyle fontStyle { get; set; } = FontStyle.Normal;
		public TextAnchor anchor { get; set; } = TextAnchor.UpperLeft;
		public TextAlignment alignment { get; set; } = TextAlignment.Left;
		public float characterSize { get; set; } = 1f;
		public float lineSpacing { get; set; } = 1f;
		public float tabSize { get; set; } = 4f;
		public bool richText { get; set; } = false;
		public Color color { get; set; } = Color.white;
		public float offsetZ { get; set; } = 0f;
	}
}

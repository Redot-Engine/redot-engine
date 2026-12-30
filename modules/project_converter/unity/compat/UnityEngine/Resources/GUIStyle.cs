using System;

namespace UnityEngine
{
	public class GUIStyleState
	{
		public Color textColor { get; set; } = new Color(0.5f, 0.5f, 0.5f, 1f);
		public Texture2D? background { get; set; }
	}

	public class GUIStyle
	{
		public Font? font { get; set; }
		public FontStyle fontStyle { get; set; } = FontStyle.Normal;
		public bool wordWrap { get; set; } = false;
		public TextAnchor alignment { get; set; } = TextAnchor.UpperLeft;
		public int fontSize { get; set; } = 0;
		public bool richText { get; set; } = true;
		public bool stretchWidth { get; set; } = false;
		public bool stretchHeight { get; set; } = false;
		public TextClipping clipping { get; set; } = TextClipping.Overflow;
		public float fixedWidth { get; set; } = 0f;
		public float fixedHeight { get; set; } = 0f;
		public RectOffset border { get; set; } = new RectOffset();
		public RectOffset margin { get; set; } = new RectOffset();
		public RectOffset padding { get; set; } = new RectOffset();
		public RectOffset overflow { get; set; } = new RectOffset();
		public GUIStyleState normal { get; set; } = new GUIStyleState();
		public GUIStyleState hover { get; set; } = new GUIStyleState();
		public GUIStyleState active { get; set; } = new GUIStyleState();
		public GUIStyleState focused { get; set; } = new GUIStyleState();
		public GUIStyleState onNormal { get; set; } = new GUIStyleState();
		public GUIStyleState onHover { get; set; } = new GUIStyleState();
		public GUIStyleState onActive { get; set; } = new GUIStyleState();
		public GUIContent? imagePosition { get; set; }
		public TextClipping textClipping { get => clipping; set => clipping = value; }

		public GUIStyle() { }

		public GUIStyle(GUIStyle original)
		{
			if (original != null)
			{
				font = original.font;
				fontStyle = original.fontStyle;
				wordWrap = original.wordWrap;
				alignment = original.alignment;
				fontSize = original.fontSize;
				richText = original.richText;
			}
		}

		public float CalcHeight(GUIContent content, float width)
		{
			return fontSize > 0 ? fontSize + 4f : 16f;
		}

		public Vector2 CalcSize(GUIContent content)
		{
			float height = fontSize > 0 ? fontSize + 4f : 16f;
			string text = content?.text ?? "";
			return new Vector2(text.Length * height * 0.5f, height);
		}
	}

	public enum TextClipping
	{
		Overflow = 0,
		Clip = 1
	}
}

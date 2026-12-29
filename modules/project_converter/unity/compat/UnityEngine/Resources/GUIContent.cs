using System;

namespace UnityEngine
{
	public class GUIContent
	{
		public string text { get; set; } = "";
		public Texture2D? image { get; set; }
		public string tooltip { get; set; } = "";

		public GUIContent() { }

		public GUIContent(string text)
		{
			this.text = text ?? "";
		}

		public GUIContent(string text, Texture2D? image)
		{
			this.text = text ?? "";
			this.image = image;
		}

		public GUIContent(string text, string? tooltip)
		{
			this.text = text ?? "";
			this.tooltip = tooltip ?? "";
		}

		public GUIContent(GUIContent src)
		{
			if (src != null)
			{
				text = src.text;
				image = src.image;
				tooltip = src.tooltip;
			}
		}

		public GUIContent(Texture2D image)
		{
			this.image = image;
		}

		public GUIContent(Texture2D image, string? tooltip)
		{
			this.image = image;
			this.tooltip = tooltip ?? "";
		}

		public static GUIContent none => new GUIContent();
	}
}

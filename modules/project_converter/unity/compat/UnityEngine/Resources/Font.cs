using System;

namespace UnityEngine
{
	public struct CharacterInfo
	{
		public int index;
		public float advance;
		public float bearing;
		public float glyphWidth;
		public float glyphHeight;
		public float size;
		public bool flipped;
		public FontStyle style;
		public int minX;
		public int maxX;
		public int minY;
		public int maxY;
	}

	public class Font : Object
	{
		public Font() { }

		public Font(string name)
		{
			this.name = name;
		}

		internal Godot.Font? godot;

		public Font(Godot.Font godotFont)
		{
			godot = godotFont;
			name = godotFont.ResourcePath;
		}

		public Material? material { get; set; }
		public string[] fontNames { get; set; } = new string[0];
		public bool dynamic { get; set; } = true;
		public bool lineHeight { get; set; } = true;
		public int fontSize { get; set; } = 16;
		public CharacterInfo[] characterInfo { get; set; } = new CharacterInfo[0];
		public Texture2D? texture { get; set; }

		public bool HasCharacter(char c) => true;

		public void RequestCharactersInTexture(string characters, int size = 0, FontStyle style = FontStyle.Normal) { }

		public bool GetCharacterInfo(char ch, out CharacterInfo info, int size = 0, FontStyle style = FontStyle.Normal)
		{
			info = new CharacterInfo { index = ch, advance = 8f, glyphWidth = 8f, glyphHeight = size > 0 ? size : fontSize };
			return true;
		}

		public static string[] GetOSInstalledFontNames() => Array.Empty<string>();
	}
}

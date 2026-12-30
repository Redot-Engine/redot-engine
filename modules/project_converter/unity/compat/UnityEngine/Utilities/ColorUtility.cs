using System;
using System.Globalization;

namespace UnityEngine
{
	public static class ColorUtility
	{
		public static bool TryParseHtmlString(string htmlString, out Color color)
		{
			color = Color.white;
			if (string.IsNullOrEmpty(htmlString))
			{
				return false;
			}
			string value = htmlString.Trim();
			if (value.StartsWith("#"))
			{
				value = value.Substring(1);
			}
			if (value.Length == 3)
			{
				value = new string(new[] { value[0], value[0], value[1], value[1], value[2], value[2] });
			}
			else if (value.Length == 4)
			{
				value = new string(new[] { value[0], value[0], value[1], value[1], value[2], value[2], value[3], value[3] });
			}
			if (value.Length != 6 && value.Length != 8)
			{
				return false;
			}
			if (!byte.TryParse(value.Substring(0, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out byte r)
				|| !byte.TryParse(value.Substring(2, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out byte g)
				|| !byte.TryParse(value.Substring(4, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out byte b))
			{
				return false;
			}
			byte a = 255;
			if (value.Length == 8
				&& !byte.TryParse(value.Substring(6, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out a))
			{
				return false;
			}
			color = new Color(r / 255f, g / 255f, b / 255f, a / 255f);
			return true;
		}

		public static string ToHtmlStringRGB(Color color)
		{
			return $"{ToByte(color.r):X2}{ToByte(color.g):X2}{ToByte(color.b):X2}";
		}

		public static string ToHtmlStringRGBA(Color color)
		{
			return $"{ToByte(color.r):X2}{ToByte(color.g):X2}{ToByte(color.b):X2}{ToByte(color.a):X2}";
		}

		private static byte ToByte(float value)
		{
			return (byte)Math.Clamp((int)Math.Round(value * 255f), 0, 255);
		}
	}
}

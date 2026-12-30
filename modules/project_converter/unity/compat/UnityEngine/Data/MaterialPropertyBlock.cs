using System.Collections.Generic;

namespace UnityEngine
{
	public enum CubemapFace
	{
		Unknown = -1,
		PositiveX = 0,
		NegativeX = 1,
		PositiveY = 2,
		NegativeY = 3,
		PositiveZ = 4,
		NegativeZ = 5
	}

	public class MaterialPropertyBlock
	{
		private readonly Dictionary<string, object?> _values = new();

		public bool isEmpty => _values.Count == 0;

		internal IEnumerable<KeyValuePair<string, object?>> Values => _values;

		internal void CopyFrom(MaterialPropertyBlock? other)
		{
			_values.Clear();
			if (other == null)
			{
				return;
			}
			foreach (KeyValuePair<string, object?> pair in other._values)
			{
				_values[pair.Key] = pair.Value;
			}
		}

		private static string ResolveName(int nameID) => Shader.NameFromID(nameID) ?? nameID.ToString();

		public void Clear() => _values.Clear();
		public void SetFloat(string name, float value) => _values[name] = value;
		public void SetFloat(int nameID, float value) => _values[ResolveName(nameID)] = value;
		public void SetInt(string name, int value) => _values[name] = value;
		public void SetInt(int nameID, int value) => _values[ResolveName(nameID)] = value;
		public void SetColor(string name, Color value) => _values[name] = value;
		public void SetColor(int nameID, Color value) => _values[ResolveName(nameID)] = value;
		public void SetVector(string name, Vector4 value) => _values[name] = value;
		public void SetVector(int nameID, Vector4 value) => _values[ResolveName(nameID)] = value;
		public void SetTexture(string name, Texture? value) => _values[name] = value;
		public void SetTexture(int nameID, Texture? value) => _values[ResolveName(nameID)] = value;
		public float GetFloat(string name) => _values.TryGetValue(name, out object? value) && value is float f ? f : 0f;
		public float GetFloat(int nameID) => GetFloat(ResolveName(nameID));
		public Color GetColor(string name) => _values.TryGetValue(name, out object? value) && value is Color c ? c : Color.white;
		public Color GetColor(int nameID) => GetColor(ResolveName(nameID));
		public Vector4 GetVector(string name) => _values.TryGetValue(name, out object? value) && value is Vector4 v ? v : Vector4.zero;
		public Vector4 GetVector(int nameID) => GetVector(ResolveName(nameID));
		public Texture? GetTexture(string name) => _values.TryGetValue(name, out object? value) ? value as Texture : null;
		public Texture? GetTexture(int nameID) => GetTexture(ResolveName(nameID));
	}
}

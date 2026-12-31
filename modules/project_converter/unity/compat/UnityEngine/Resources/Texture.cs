using Godot;
using System;

namespace UnityEngine
{
	public class Texture : Object
	{
		public virtual int width  => 0;
		public virtual int height => 0;

		public FilterMode filterMode { get; set; } = FilterMode.Bilinear;
		public TextureWrapMode wrapMode { get; set; } = TextureWrapMode.Repeat;
		public int anisoLevel { get; set; } = 1;

		public virtual Godot.Texture2D? godotTex => null;

		public static AnisotropicFiltering anisotropicFiltering { get; set; } = AnisotropicFiltering.Enable;
		public static int masterTextureLimit { get; set; } = 0;
	}
}

namespace UnityEngine
{
	public class PhysicMaterial : Object
	{
		public float dynamicFriction { get; set; } = 0.6f;
		public float staticFriction { get; set; } = 0.6f;
		public float bounciness { get; set; } = 0f;
		public PhysicMaterialCombine frictionCombine { get; set; } = PhysicMaterialCombine.Average;
		public PhysicMaterialCombine bounceCombine { get; set; } = PhysicMaterialCombine.Average;

		public PhysicMaterial() { }

		public PhysicMaterial(string name)
		{
			this.name = name;
		}
	}

	public enum PhysicMaterialCombine
	{
		Average = 0,
		Multiply = 1,
		Minimum = 2,
		Maximum = 3
	}
}

namespace UnityEngine
{
	/// <summary>
	/// Volume texture compatibility type. Converted scripts can construct and
	/// fill Texture3D data (for example procedural noise masks); the data is
	/// retained in managed memory and exposed to Godot through GetPixels32.
	/// </summary>
	public class Texture3D : Texture
	{
		private int _width;
		private int _height;
		private int _depth;
		private Color32[]? _pixels;

		public override int width => _width;
		public override int height => _height;
		public int depth => _depth;
		public TextureFormat format { get; private set; } = TextureFormat.RGBA32;
		public bool isReadable => true;
		public int mipmapCount => 1;

		public Texture3D(int width, int height, int depth, TextureFormat textureFormat, bool mipChain)
		{
			_width = Math.Max(1, width);
			_height = Math.Max(1, height);
			_depth = Math.Max(1, depth);
			format = textureFormat;
			_pixels = new Color32[_width * _height * _depth];
		}

		public void SetPixels32(Color32[] colors, int miplevel = 0)
		{
			if (colors == null)
			{
				return;
			}
			_pixels = (Color32[])colors.Clone();
		}

		public Color32[] GetPixels32(int miplevel = 0)
		{
			return _pixels != null ? (Color32[])_pixels.Clone() : Array.Empty<Color32>();
		}

		public void SetPixels(Color[] colors, int miplevel = 0)
		{
			if (colors == null)
			{
				return;
			}
			var converted = new Color32[colors.Length];
			for (int i = 0; i < colors.Length; i++)
			{
				converted[i] = colors[i];
			}
			_pixels = converted;
		}

		public void Apply(bool updateMipmaps = true, bool makeNoLongerReadable = false)
		{
		}
	}
}

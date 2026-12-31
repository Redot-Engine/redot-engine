using System;
using System.Collections.Generic;
using Godot;
using Unity.Collections;

namespace UnityEngine
{
	public class Texture2D : Texture
	{
		/// <summary>EXR output flags (used by ImageConversion).</summary>
		[Flags]
		public enum EXRFlags
		{
			None = 0,
			OutputAsFloat = 1,
			CompressZIP = 2,
			CompressRLE = 4,
			CompressPIZ = 8
		}

		private Godot.Texture2D? _tex;

		public override int width  => _tex?.GetWidth()  ?? _width;
		public override int height => _tex?.GetHeight() ?? _height;
		private int _width;
		private int _height;

		public override Godot.Texture2D? godotTex => _tex;

		// Internal Godot texture for material usage
		public Godot.Texture2D? godot
		{
			get => _tex;
			set => _tex = value;
		}

		public TextureFormat format { get; private set; } = TextureFormat.RGBA32;
		public bool alphaIsTransparency { get; set; } = true;
		public int mipmapCount => 1;
		public bool isReadable { get; private set; } = true;

		// ---- Constructors ----
		public Texture2D() : this(1, 1) { }

		public Texture2D(int width, int height, TextureFormat format = TextureFormat.RGBA32, bool mipmap = false, bool linear = false)
		{
			_width = width;
			_height = height;
			this.format = format;
			var img = Image.Create(width, height, mipmap, Image.Format.Rgba8);
			_tex = ImageTexture.CreateFromImage(img);
		}

		internal Texture2D(Godot.Texture2D godotTexture)
		{
			_tex = godotTexture;
		}

		internal Texture2D(byte[] data)
		{
			LoadRawTextureData(data);
		}

		// ---- Static helpers ----
		public static Texture2D? whiteTexture
		{
			get
			{
				var t = new Texture2D(4, 4, TextureFormat.RGBA32);
				t.SetPixels(new Color[] { Color.white, Color.white, Color.white, Color.white });
				t.Apply();
				return t;
			}
		}

		public static Texture2D? blackTexture
		{
			get
			{
				var t = new Texture2D(4, 4, TextureFormat.RGBA32);
				t.SetPixels(new Color[] { Color.black, Color.black, Color.black, Color.black });
				t.Apply();
				return t;
			}
		}

		// ---- Pixel operations ----
		private Color[]? _pixelData;

		public void SetPixel(int x, int y, Color color)
		{
			EnsurePixelData();
			int idx = y * _width + x;
			if (idx >= 0 && idx < _pixelData!.Length)
				_pixelData[idx] = color;
		}

		public Color GetPixel(int x, int y)
		{
			EnsurePixelData();
			int idx = y * _width + x;
			if (idx >= 0 && idx < _pixelData!.Length)
				return _pixelData[idx];
			return Color.black;
		}

		public Color GetPixelBilinear(float u, float v)
		{
			int x = Mathf.FloorToInt(u * (_width - 1));
			int y = Mathf.FloorToInt(v * (_height - 1));
			return GetPixel(x, y);
		}

		public Color[] GetPixels(int miplevel = 0)
		{
			EnsurePixelData();
			return _pixelData ?? Array.Empty<Color>();
		}

		public Color[] GetPixels(int x, int y, int blockWidth, int blockHeight, int miplevel = 0)
		{
			EnsurePixelData();
			var result = new Color[blockWidth * blockHeight];
			for (int j = 0; j < blockHeight; j++)
				for (int i = 0; i < blockWidth; i++)
					result[j * blockWidth + i] = GetPixel(x + i, y + j);
			return result;
		}

		public void SetPixels(Color[] colors, int miplevel = 0)
		{
			EnsurePixelData();
			int count = Math.Min(colors.Length, _pixelData!.Length);
			Array.Copy(colors, _pixelData, count);
		}

		public void SetPixels(int x, int y, int blockWidth, int blockHeight, Color[] colors, int miplevel = 0)
		{
			for (int j = 0; j < blockHeight; j++)
				for (int i = 0; i < blockWidth; i++)
				{
					int idx = j * blockWidth + i;
					if (idx < colors.Length)
						SetPixel(x + i, y + j, colors[idx]);
				}
		}

		public void SetPixels32(Color32[] colors, int miplevel = 0)
		{
			if (colors == null)
			{
				return;
			}
			EnsurePixelData();
			int count = Math.Min(colors.Length, _pixelData!.Length);
			for (int i = 0; i < count; i++)
			{
				_pixelData[i] = colors[i];
			}
		}

		public void SetPixels32(int x, int y, int blockWidth, int blockHeight, Color32[] colors, int miplevel = 0)
		{
			if (colors == null)
			{
				return;
			}
			EnsurePixelData();
			for (int j = 0; j < blockHeight; j++)
			{
				for (int i = 0; i < blockWidth; i++)
				{
					int idx = j * blockWidth + i;
					if (idx >= colors.Length)
					{
						continue;
					}
					int px = x + i;
					int py = y + j;
					if (px >= 0 && px < _width && py >= 0 && py < _height)
					{
						_pixelData![py * _width + px] = colors[idx];
					}
				}
			}
		}

		public Color32[] GetPixels32(int miplevel = 0)
		{
			Color[] pixels = GetPixels(miplevel);
			Color32[] result = new Color32[pixels.Length];
			for (int i = 0; i < pixels.Length; i++)
			{
				result[i] = pixels[i];
			}
			return result;
		}

		public void GetPixels32(Color32[] colors)
		{
			if (colors == null)
			{
				return;
			}
			Color32[] all = GetPixels32();
			Array.Copy(all, colors, Math.Min(all.Length, colors.Length));
		}

		public void ReadPixels(Rect source, int destX, int destY)
		{
			ReadPixels(source, destX, destY, true);
		}

		public void ReadPixels(Rect source, int destX, int destY, bool recalculateMipMaps)
		{
			EnsurePixelData();
			int sx = Mathf.RoundToInt(source.x);
			int sy = Mathf.RoundToInt(source.y);
			int sw = Mathf.Max(0, Mathf.RoundToInt(source.width));
			int sh = Mathf.Max(0, Mathf.RoundToInt(source.height));

			int sourceW = _width;
			int sourceH = _height;
			Color[]? sourcePixels = null;
			RenderTexture? active = RenderTexture.active;
			if (active?.godotTex != null)
			{
				try
				{
					Godot.Image? image = active.godotTex.GetImage();
					if (image != null)
					{
						int iw = image.GetWidth();
						int ih = image.GetHeight();
						sourcePixels = new Color[iw * ih];
						for (int y = 0; y < ih; y++)
						{
							for (int x = 0; x < iw; x++)
							{
								Godot.Color c = image.GetPixel(x, y);
								sourcePixels[y * iw + x] = new Color(c.R, c.G, c.B, c.A);
							}
						}
						sourceW = iw;
						sourceH = ih;
					}
				}
				catch
				{
					sourcePixels = null;
				}
			}
			if (sourcePixels == null)
			{
				sourcePixels = _pixelData;
			}
			if (sourcePixels == null)
			{
				return;
			}
			for (int j = 0; j < sh; j++)
			{
				for (int i = 0; i < sw; i++)
				{
					int srcX = sx + i;
					int srcY = sourceH - 1 - (sy + j);
					int dstX = destX + i;
					int dstY = destY + j;
					if (srcX < 0 || srcX >= sourceW || srcY < 0 || srcY >= sourceH)
					{
						continue;
					}
					if (dstX < 0 || dstX >= _width || dstY < 0 || dstY >= _height)
					{
						continue;
					}
					_pixelData![dstY * _width + dstX] = sourcePixels[srcY * sourceW + srcX];
				}
			}
		}

		public void Apply(bool updateMipmaps = true, bool makeNoLongerReadable = false)
		{
			if (_pixelData == null) return;
			var bytes = new byte[_pixelData.Length * 4];
			for (int i = 0; i < _pixelData.Length; i++)
			{
				bytes[i * 4]     = (byte)Mathf.RoundToInt(_pixelData[i].r * 255);
				bytes[i * 4 + 1] = (byte)Mathf.RoundToInt(_pixelData[i].g * 255);
				bytes[i * 4 + 2] = (byte)Mathf.RoundToInt(_pixelData[i].b * 255);
				bytes[i * 4 + 3] = (byte)Mathf.RoundToInt(_pixelData[i].a * 255);
			}
			var img = Image.CreateFromData(_width, _height, false, Image.Format.Rgba8, bytes);
			_tex = ImageTexture.CreateFromImage(img);
			if (makeNoLongerReadable) isReadable = false;
		}

		public void LoadRawTextureData(byte[] data)
		{
			try
			{
				var img = new Image();
				var err = img.LoadJpgFromBuffer(data);
				if (err != Error.Ok)
					err = img.LoadPngFromBuffer(data);
				if (err == Error.Ok)
				{
					_width  = img.GetWidth();
					_height = img.GetHeight();
					var tex = ImageTexture.CreateFromImage(img);
					_tex = tex;
				}
				else
				{
					Debug.LogWarning("Texture2D.LoadRawTextureData: failed to load image data.");
				}
			}
			catch (Exception e)
			{
				Debug.LogError($"Texture2D.LoadRawTextureData error: {e.Message}");
			}
		}

		public byte[] GetRawTextureData()
		{
			if (_tex is ImageTexture it)
			{
				var img = it.GetImage();
				if (img != null)
					return img.GetData();
			}
			return Array.Empty<byte>();
		}

		public NativeArray<T> GetRawTextureData<T>() where T : struct
		{
			int bytesPerElement = Math.Max(1, System.Runtime.InteropServices.Marshal.SizeOf<T>());
			int elementCount = Math.Max(1, (_width * _height * 4) / bytesPerElement);
			return new NativeArray<T>(elementCount, Allocator.Persistent);
		}

		public bool Resize(int width, int height, TextureFormat format = TextureFormat.RGBA32, bool hasMipMap = false)
		{
			_width = width;
			_height = height;
			this.format = format;
			_pixelData = null;
			var img = Image.Create(width, height, hasMipMap, Image.Format.Rgba8);
			_tex = ImageTexture.CreateFromImage(img);
			return true;
		}

		private void EnsurePixelData()
		{
			if (_pixelData == null)
				_pixelData = new Color[_width * _height];
		}

		// ---- Implicit conversions ----
		public static implicit operator Godot.Texture2D?(Texture2D? t) => t?._tex;

		public static implicit operator Texture2D?(Godot.Texture2D? t)
			=> t == null ? null : new Texture2D(t);

		public static bool GenerateAtlas(Vector2[] sizes, int padding, int atlasSize, List<Rect> results)
		{
			if (sizes == null) throw new ArgumentException("sizes cannot be null");
			if (results == null) throw new ArgumentException("results cannot be null");
			results.Clear();
			return sizes.Length == 0;
		}
	}
}

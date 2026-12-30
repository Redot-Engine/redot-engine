using Godot;
using UnityEngine.Rendering;

namespace UnityEngine
{
	public enum RenderTextureFormat
	{
		ARGB32 = 0,
		Depth = 1,
		ARGBHalf = 2,
		Shadowmap = 3,
		RGB565 = 4,
		ARGB4444 = 5,
		ARGB1555 = 6,
		Default = 7,
		ARGB2101010 = 8,
		DefaultHDR = 9,
		ARGB64 = 10,
		ARGBFloat = 11,
		RGFloat = 12,
		RGHalf = 13,
		RFloat = 14,
		RHalf = 15,
		R8 = 16,
		ARGBInt = 17,
		RGInt = 18,
		RInt = 19,
		BGRA32 = 20,
		RGB111110Float = 22,
		RG32 = 23,
		RGBAUShort = 24,
		RG16 = 25,
		BGRA10101010_XR = 26,
		BGR101010_XR = 27,
		R16 = 28
	}

	public enum RenderTextureReadWrite
	{
		Default = 0,
		Linear = 1,
		sRGB = 2
	}

	public struct RenderTextureDescriptor
	{
		public int width;
		public int height;
		public int msaaSamples;
		public int volumeDepth;
		public int mipCount;
		public RenderTextureFormat colorFormat;
		public int depthBufferBits;
		public bool sRGB;
		public bool useMipMap;
		public bool autoGenerateMips;
		public bool enableRandomWrite;
		public bool bindMS;
		public TextureDimension dimension;
		public GraphicsFormat graphicsFormat;
		public bool useDynamicScale;

		public RenderTextureDescriptor(int width, int height)
			: this(width, height, RenderTextureFormat.Default, 24) { }

		public RenderTextureDescriptor(int width, int height, RenderTextureFormat colorFormat, int depthBufferBits = 24)
		{
			this.width = width;
			this.height = height;
			this.colorFormat = colorFormat;
			this.depthBufferBits = depthBufferBits;
			msaaSamples = 1;
			volumeDepth = 1;
			mipCount = 1;
			dimension = TextureDimension.Tex2D;
			sRGB = true;
			useMipMap = false;
			autoGenerateMips = true;
			enableRandomWrite = false;
			bindMS = false;
			useDynamicScale = false;
			graphicsFormat = GraphicsFormat.R8G8B8A8_SRGB;
		}
	}

	/// <summary>
	/// Off-screen render target wrapper. Godot scripts rarely need to drive
	/// OnRenderImage directly, so this class models the Unity render-target
	/// lifecycle (temporary pooling, descriptors and texture properties) and
	/// exposes a placeholder Godot texture for material bindings.
	/// </summary>
	public class RenderTexture : Texture
	{
		private static int _nextTemporaryId = 1;
		private static readonly System.Collections.Generic.Dictionary<int, RenderTexture> _temporaries = new();

		private int _width;
		private int _height;
		private Godot.Texture2D? _texture;

		public int depth { get; set; } = 24;
		public int antiAliasing { get; set; } = 1;
		public RenderTextureFormat format { get; set; } = RenderTextureFormat.Default;
		public bool useMipMap { get; set; } = false;
		public bool autoGenerateMips { get; set; } = true;
		public bool enableRandomWrite { get; set; } = false;
		public bool bindTextureMS { get; set; } = false;
		public bool useDynamicScale { get; set; } = false;
		public bool sRGB { get; set; } = true;
		public string name { get; set; } = "";
		public TextureDimension dimension { get; set; } = TextureDimension.Tex2D;
		public GraphicsFormat graphicsFormat { get; set; } = GraphicsFormat.R8G8B8A8_SRGB;
		public int volumeDepth { get; set; } = 1;
		public bool IsCreated() => _texture != null;

		public static RenderTexture? active { get; set; }

		public override int width => _width;
		public override int height => _height;
		public override Godot.Texture2D? godotTex => _texture;

		public RenderTextureDescriptor descriptor => new RenderTextureDescriptor(_width, _height, format, depth);

		public RenderTexture() : this(256, 256, 24) { }

		public RenderTexture(int width, int height, int depth)
			: this(width, height, depth, RenderTextureFormat.Default) { }

		public RenderTexture(int width, int height, int depth, RenderTextureFormat format)
		{
			_width = width > 0 ? width : 1;
			_height = height > 0 ? height : 1;
			this.depth = depth;
			this.format = format;
		}

		public RenderTexture(int width, int height, int depth, RenderTextureFormat format, RenderTextureReadWrite readWrite)
			: this(width, height, depth, format)
		{
			sRGB = readWrite != RenderTextureReadWrite.Linear;
		}

		public RenderTexture(RenderTextureDescriptor desc)
		{
			_width = desc.width > 0 ? desc.width : 1;
			_height = desc.height > 0 ? desc.height : 1;
			depth = desc.depthBufferBits;
			format = desc.colorFormat;
			antiAliasing = desc.msaaSamples;
			useMipMap = desc.useMipMap;
			autoGenerateMips = desc.autoGenerateMips;
			enableRandomWrite = desc.enableRandomWrite;
			sRGB = desc.sRGB;
			dimension = desc.dimension;
			graphicsFormat = desc.graphicsFormat;
			volumeDepth = desc.volumeDepth;
		}

		public RenderTexture(RenderTexture textureToCopy)
			: this(textureToCopy != null ? textureToCopy.width : 1, textureToCopy != null ? textureToCopy.height : 1, textureToCopy?.depth ?? 24, textureToCopy?.format ?? RenderTextureFormat.Default) { }

		public bool Create()
		{
			if (_texture == null)
			{
				Image image = Image.CreateEmpty(1, 1, false, Image.Format.Rgba8);
				_texture = ImageTexture.CreateFromImage(image);
			}
			return true;
		}

		public void Release()
		{
			_texture = null;
		}

		internal void SetSourceTexture(Godot.Texture2D? texture)
		{
			_texture = texture;
		}

		public void DiscardContents() { }

		public void GenerateMips() { }

		public static RenderTexture GetTemporary(RenderTextureDescriptor desc)
		{
			RenderTexture rt = new RenderTexture(desc);
			rt.Create();
			_temporaries[_nextTemporaryId++] = rt;
			return rt;
		}

		public static RenderTexture GetTemporary(int width, int height, int depthBuffer = 0, RenderTextureFormat format = RenderTextureFormat.Default, RenderTextureReadWrite readWrite = RenderTextureReadWrite.Default, int antiAliasing = 1, bool enableRandomWrite = false, bool useMipMap = false, bool autoGenerateMips = true)
		{
			RenderTexture rt = new RenderTexture(width, height, depthBuffer, format, readWrite)
			{
				antiAliasing = antiAliasing,
				enableRandomWrite = enableRandomWrite,
				useMipMap = useMipMap,
				autoGenerateMips = autoGenerateMips
			};
			rt.Create();
			_temporaries[_nextTemporaryId++] = rt;
			return rt;
		}

		public static void ReleaseTemporary(RenderTexture temp)
		{
			if (temp == null)
			{
				return;
			}
			foreach (System.Collections.Generic.KeyValuePair<int, RenderTexture> entry in _temporaries)
			{
				if (ReferenceEquals(entry.Value, temp))
				{
					_temporaries.Remove(entry.Key);
					break;
				}
			}
			temp.Release();
		}

		public static void SetGlobalShaderProperty(string propertyName) { }
	}
}

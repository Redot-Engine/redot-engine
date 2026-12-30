using Godot;

namespace UnityEngine
{
	public enum LightType
	{
		Spot = 0,
		Directional = 1,
		Point = 2,
		Area = 3,
		Rectangle = 3,
		Disc = 4,
		Pyramid = 5,
		Box = 6
	}

	public enum LightShadows
	{
		None = 0,
		Hard = 1,
		Soft = 2
	}

	public enum LightShadowResolution
	{
		FromQualitySettings = -1,
		Low = 0,
		Medium = 1,
		High = 2,
		VeryHigh = 3
	}

	public enum LightRenderMode
	{
		Auto = 0,
		ForcePixel = 1,
		ForceVertex = 2
	}

	public class Light : ComponentBase
	{
		private Color _color = Color.white;
		private float _intensity = 1f;
		private float _range = 10f;
		private float _spotAngle = 30f;
		private float _innerSpotAngle = 21.8f;
		private LightType _type = LightType.Point;
		private LightShadows _shadows = LightShadows.None;
		private float _shadowStrength = 1f;
		private float _shadowBias = 0.05f;
		private float _shadowNormalBias = 0.4f;
		private float _shadowNearPlane = 0.2f;
		private int _cullingMask = ~0;
		private float _bounceIntensity = 1f;
		private bool _useColorTemperature = false;
		private float _colorTemperature = 6570f;
		private int _renderingLayerMask = 1;

		private Godot.Light3D? GodotLight => gameObject?.godot?.GetNodeOrNull<Godot.Light3D>("Light");

		public Color color
		{
			get => _color;
			set { _color = value; if (GodotLight != null) GodotLight.LightColor = value.toGodot(); }
		}

		public float intensity
		{
			get => _intensity;
			set { _intensity = value; if (GodotLight != null) GodotLight.LightEnergy = value; }
		}

		public float range
		{
			get => _range;
			set
			{
				_range = value;
				if (GodotLight is OmniLight3D omni)
				{
					omni.OmniRange = value;
				}
				else if (GodotLight is SpotLight3D spot)
				{
					spot.SpotRange = value;
				}
			}
		}

		public float spotAngle
		{
			get => _spotAngle;
			set { _spotAngle = value; if (GodotLight is SpotLight3D spot) spot.SpotAngle = value; }
		}

		public float innerSpotAngle
		{
			get => _innerSpotAngle;
			set => _innerSpotAngle = value;
		}

		public LightType type
		{
			get => _type;
			set => _type = value;
		}

		public LightShadows shadows
		{
			get => _shadows;
			set
			{
				_shadows = value;
				if (GodotLight != null)
				{
					GodotLight.ShadowEnabled = value != LightShadows.None;
				}
			}
		}

		public float shadowStrength { get => _shadowStrength; set => _shadowStrength = value; }
		public float shadowBias { get => _shadowBias; set { _shadowBias = value; if (GodotLight != null) GodotLight.ShadowBias = value; } }
		public float shadowNormalBias { get => _shadowNormalBias; set { _shadowNormalBias = value; if (GodotLight != null) GodotLight.ShadowNormalBias = value; } }
		public float shadowNearPlane { get => _shadowNearPlane; set => _shadowNearPlane = value; }
		public int cullingMask { get => _cullingMask; set => _cullingMask = value; }
		public float bounceIntensity { get => _bounceIntensity; set => _bounceIntensity = value; }
		public bool useColorTemperature { get => _useColorTemperature; set => _useColorTemperature = value; }
		public float colorTemperature { get => _colorTemperature; set => _colorTemperature = value; }
		public int renderingLayerMask { get => _renderingLayerMask; set => _renderingLayerMask = value; }
		public LightShadowResolution shadowResolution { get; set; } = LightShadowResolution.FromQualitySettings;
		public LightRenderMode renderMode { get; set; } = LightRenderMode.Auto;
		public float shadowRadius { get; set; } = 1f;
		public Vector2 areaSize { get; set; } = new Vector2(1f, 1f);
		public Texture? cookie { get; set; }
		public UnityEngine.Rendering.LightUnit lightUnit { get; set; } = UnityEngine.Rendering.LightUnit.Lumen;
	}
}

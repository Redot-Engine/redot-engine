using UnityEngine;
using UnityEngine.Rendering;

namespace UnityEngine.Rendering.HighDefinition
{
	public enum SkyType
	{
		Gradient = 0,
		HDRI = 1,
		PhysicallyBased = 2,
		Skybox = 3
	}

	public enum SkyAmbientMode
	{
		Static = 0,
		Dynamic = 1
	}

	public enum SkyIntensityMode
	{
		Exposure = 0,
		Multiplier = 1
	}

	public enum ExposureMode
	{
		Automatic = 0,
		Fixed = 1,
		Curve = 2,
		UsePhysicalCamera = 3
	}

	public enum FilmGrainLookup
	{
		Thin1 = 0,
		Thin2 = 1,
		Medium1 = 2,
		Medium2 = 3,
		Medium3 = 4,
		Medium4 = 5,
		Medium5 = 6,
		Medium6 = 7,
		Large01 = 8,
		Large02 = 9,
		Custom = 10
	}

	public enum FogColorMode
	{
		SkyColor = 0,
		ConstantColor = 1
	}

	public enum FogControlMode
	{
		Manual = 0,
		Automatic = 1
	}

	public partial class VisualEnvironment : VolumeComponent
	{
		public VolumeParameter<int> skyType = new VolumeParameter<int>();
		public VolumeParameter<int> skyAmbientMode = new VolumeParameter<int>();
		public VolumeParameter<float> windOrientation = new VolumeParameter<float>();
		public VolumeParameter<float> windSpeed = new VolumeParameter<float>();
	}

	public partial class GradientSky : VolumeComponent
	{
		public VolumeParameter<Color> top = new VolumeParameter<Color>(Color.gray);
		public VolumeParameter<Color> middle = new VolumeParameter<Color>(Color.gray);
		public VolumeParameter<Color> bottom = new VolumeParameter<Color>(Color.gray);
		public VolumeParameter<float> gradientDiffusion = new VolumeParameter<float>(1f);
		public VolumeParameter<SkyIntensityMode> skyIntensityMode = new VolumeParameter<SkyIntensityMode>(SkyIntensityMode.Exposure);
		public VolumeParameter<float> exposure = new VolumeParameter<float>(0f);
		public VolumeParameter<float> multiplier = new VolumeParameter<float>(1f);
		public VolumeParameter<float> rotation = new VolumeParameter<float>(0f);
		public VolumeParameter<bool> updateMode = new VolumeParameter<bool>(true);
	}

	public partial class Exposure : VolumeComponent
	{
		public VolumeParameter<ExposureMode> mode = new VolumeParameter<ExposureMode>(ExposureMode.Automatic);
		public VolumeParameter<float> fixedExposure = new VolumeParameter<float>(0f);
		public VolumeParameter<float> compensation = new VolumeParameter<float>(0f);
		public VolumeParameter<float> limitMin = new VolumeParameter<float>(-10f);
		public VolumeParameter<float> limitMax = new VolumeParameter<float>(20f);
		public VolumeParameter<float> adaptationSpeedDarkToLight = new VolumeParameter<float>(3f);
		public VolumeParameter<float> adaptationSpeedLightToDark = new VolumeParameter<float>(1f);
		public VolumeParameter<float> curveRemap = new VolumeParameter<float>(0f);
	}

	public partial class ColorAdjustments : VolumeComponent
	{
		public VolumeParameter<float> postExposure = new VolumeParameter<float>(0f);
		public VolumeParameter<float> contrast = new VolumeParameter<float>(0f);
		public VolumeParameter<Color> colorFilter = new VolumeParameter<Color>(Color.white);
		public VolumeParameter<float> hueShift = new VolumeParameter<float>(0f);
		public VolumeParameter<float> saturation = new VolumeParameter<float>(0f);
	}

	public partial class LensDistortion : VolumeComponent
	{
		public VolumeParameter<float> intensity = new VolumeParameter<float>(0f);
		public VolumeParameter<float> xMultiplier = new VolumeParameter<float>(1f);
		public VolumeParameter<float> yMultiplier = new VolumeParameter<float>(1f);
		public VolumeParameter<Vector2> center = new VolumeParameter<Vector2>(new Vector2(0.5f, 0.5f));
		public VolumeParameter<float> scale = new VolumeParameter<float>(1f);
	}

	public partial class FilmGrain : VolumeComponent
	{
		public VolumeParameter<FilmGrainLookup> type = new VolumeParameter<FilmGrainLookup>(FilmGrainLookup.Thin1);
		public VolumeParameter<float> intensity = new VolumeParameter<float>(0f);
		public VolumeParameter<float> response = new VolumeParameter<float>(0.8f);
		public VolumeParameter<Texture?> texture = new VolumeParameter<Texture?>(null);
	}

	public partial class ChromaticAberration : VolumeComponent
	{
		public VolumeParameter<float> intensity = new VolumeParameter<float>(0f);
		public VolumeParameter<int> quality = new VolumeParameter<int>(1);
	}

	public partial class Vignette : VolumeComponent
	{
		public VolumeParameter<Color> color = new VolumeParameter<Color>(Color.black);
		public VolumeParameter<Vector2> center = new VolumeParameter<Vector2>(new Vector2(0.5f, 0.5f));
		public VolumeParameter<float> intensity = new VolumeParameter<float>(0f);
		public VolumeParameter<float> smoothness = new VolumeParameter<float>(0.2f);
		public VolumeParameter<bool> rounded = new VolumeParameter<bool>(false);
	}

	public partial class Fog : VolumeComponent
	{
		public VolumeParameter<bool> enabled = new VolumeParameter<bool>(true);
		public VolumeParameter<FogColorMode> colorMode = new VolumeParameter<FogColorMode>(FogColorMode.SkyColor);
		public VolumeParameter<Color> color = new VolumeParameter<Color>(Color.gray);
		public VolumeParameter<Color> tint = new VolumeParameter<Color>(Color.white);
		public VolumeParameter<float> density = new VolumeParameter<float>(0.02f);
		public VolumeParameter<float> meanFreePath = new VolumeParameter<float>(400f);
		public VolumeParameter<float> baseHeight = new VolumeParameter<float>(0f);
		public VolumeParameter<float> maximumHeight = new VolumeParameter<float>(0f);
		public VolumeParameter<float> maxFogDistance = new VolumeParameter<float>(5000f);
		public VolumeParameter<bool> enableVolumetricFog = new VolumeParameter<bool>(false);
		public VolumeParameter<int> quality = new VolumeParameter<int>(1);
		public VolumeParameter<Color> albedo = new VolumeParameter<Color>(Color.white);
		public VolumeParameter<float> anisotropy = new VolumeParameter<float>(0f);
		public VolumeParameter<float> depthExtent = new VolumeParameter<float>(64f);
		public VolumeParameter<float> globalLightProbeDimmer = new VolumeParameter<float>(1f);
	}

	public partial class Bloom : VolumeComponent
	{
		public VolumeParameter<float> intensity = new VolumeParameter<float>(0f);
		public VolumeParameter<float> threshold = new VolumeParameter<float>(0f);
		public VolumeParameter<float> scatter = new VolumeParameter<float>(0.7f);
		public VolumeParameter<Color> tint = new VolumeParameter<Color>(Color.white);
		public VolumeParameter<Texture?> dirtTexture = new VolumeParameter<Texture?>(null);
		public VolumeParameter<float> dirtIntensity = new VolumeParameter<float>(0f);
		public VolumeParameter<int> quality = new VolumeParameter<int>(1);
		public VolumeParameter<bool> anamorphic = new VolumeParameter<bool>(false);
	}

	public partial class HDAdditionalCameraData : MonoBehaviour
	{
		public Color backgroundColorHDR { get; set; } = Color.black;
		public LayerMask volumeLayerMask { get; set; } = ~0;
		public bool allowDynamicResolution { get; set; }
		public bool dithering { get; set; } = true;
		public bool stopNaNs { get; set; }
		public bool allowDeepLearningSuperSampling { get; set; }
		public bool allowTemporalAntialiasing { get; set; }
		public bool volumetricFrameSettings { get; set; } = true;
		public int antialiasing { get; set; }
		public int clearColorMode { get; set; }
		public int volumeAnchorOverride { get; set; }
		public int probeLayerMask { get; set; }
	}

	public partial class HDAdditionalLightData : MonoBehaviour
	{
		public float lightDimmer { get; set; } = 1f;
		public float volumetricDimmer { get; set; } = 1f;
		public float shadowDimmer { get; set; } = 1f;
		public bool affectsVolumetric { get; set; } = true;
		public bool useContactShadow { get; set; }
		public float fadeDistance { get; set; }
		public float range { get; set; }
		public float shapeRadius { get; set; }
	}

	public partial class LocalVolumetricFog : MonoBehaviour
	{
		public struct Parameters
		{
			public Color albedo;
			public Color tint;
			public Vector3 size;
			public float meanFreePath;
			public Texture? volumeMask;
			public float positiveFade;
			public float negativeFade;
			public float textureScrollingSpeed;
			public Vector3 textureTiling;
			public int seed;
			public float anisotropy;

			public static Parameters @default => new Parameters
			{
				albedo = Color.white,
				tint = Color.white,
				size = Vector3.one,
				meanFreePath = 100f,
				volumeMask = null,
				positiveFade = 0.5f,
				negativeFade = 0.5f,
				textureScrollingSpeed = 0f,
				textureTiling = Vector3.one,
				seed = 0,
				anisotropy = 0f
			};
		}

		public Parameters parameters = Parameters.@default;
		public Color albedo { get; set; } = Color.white;
		public Color tint { get; set; } = Color.white;
		public float density { get; set; } = 1f;
		public float maxFogDistance { get; set; } = 5000f;
		public float distanceFadeStart { get; set; }
		public float distanceFadeEnd { get; set; } = 5000f;
		public LayerMask volumeLayerMask { get; set; } = ~0;
	}
}

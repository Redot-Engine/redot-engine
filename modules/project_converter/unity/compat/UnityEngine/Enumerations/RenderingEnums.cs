using System;
using UnityEngine;
using UnityEngine.Rendering;
using System.Collections.Generic;
namespace UnityEngine.Rendering
{
	public enum ShadowCastingMode
	{
		Off = 0,
		On = 1,
		TwoSided = 2,
		ShadowsOnly = 3
	}

	public enum AmbientMode
	{
		Skybox = 0,
		Trilight = 1,
		Flat = 3,
		Custom = 4
	}

	public enum BlendMode
	{
		Zero = 0,
		One = 1,
		DstColor = 2,
		SrcColor = 3,
		OneMinusDstColor = 4,
		SrcAlpha = 5,
		OneMinusSrcColor = 6,
		DstAlpha = 7,
		OneMinusDstAlpha = 8,
		SrcAlphaSaturate = 9,
		OneMinusSrcAlpha = 10
	}

	public enum RenderQueue
	{
		Background = 1000,
		Geometry = 2000,
		AlphaTest = 2450,
		GeometryLast = 2500,
		Transparent = 3000,
		Overlay = 4000
	}

	public enum CompareFunction
	{
		Disabled = 0,
		Never = 1,
		Less = 2,
		Equal = 3,
		LessEqual = 4,
		Greater = 5,
		NotEqual = 6,
		GreaterEqual = 7,
		Always = 8
	}

	public enum CullMode
	{
		Off = 0,
		Front = 1,
		Back = 2
	}

	public enum LightProbeUsage
	{
		Off = 0,
		BlendProbes = 1,
		UseProxyVolume = 2,
		CustomProvided = 4
	}

	public enum ReflectionProbeUsage
	{
		Off = 0,
		BlendProbes = 1,
		BlendProbesAndSkybox = 2,
		Simple = 3
	}

	public enum IndexFormat
	{
		UInt16 = 0,
		UInt32 = 1
	}

	public enum DefaultReflectionMode
	{
		Skybox = 0,
		Custom = 1
	}

	public enum ReflectionMode
	{
		Baked = 0,
		Realtime = 1
	}
}

namespace UnityEngine.Rendering
{
	public enum GraphicsDeviceType
	{
		OpenGL2 = 0,
		Direct3D9 = 1,
		Direct3D11 = 2,
		PlayStation3 = 3,
		Null = 4,
		Xbox360 = 6,
		OpenGLES2 = 8,
		OpenGLES3 = 11,
		PlayStationVita = 12,
		PlayStation4 = 13,
		XboxOne = 14,
		Metal = 16,
		OpenGLCore = 17,
		Direct3D12 = 18,
		PlayStation5 = 22,
		Vulkan = 21,
		WebGL2 = 24
	}

	public partial class RenderPipelineAsset : ScriptableObject
	{
	}

	public static class GraphicsSettings
	{
		public static RenderPipelineAsset? currentRenderPipeline { get; set; }
		public static RenderPipelineAsset? renderPipelineAsset { get; set; }
		public static RenderPipelineAsset? defaultRenderPipeline { get; set; }
		public static bool lightsUseLinearIntensity { get; set; } = false;
		public static bool useScriptableRenderPipelineBatching { get; set; } = false;
		public static bool TryGetCurrentRenderPipeline(out RenderPipelineAsset pipelineAsset)
		{
			pipelineAsset = currentRenderPipeline ?? renderPipelineAsset ?? defaultRenderPipeline!;
			return pipelineAsset != null;
		}
	}

	public static class RenderPipelineManager
	{
		public static event Action<ScriptableRenderContext, Camera>? beginCameraRendering;
		public static event Action<ScriptableRenderContext, Camera>? endCameraRendering;
		public static event Action<ScriptableRenderContext, Camera[]>? beginFrameRendering;
		public static event Action<ScriptableRenderContext, Camera[]>? endFrameRendering;

		internal static void InvokeBeginCameraRendering(ScriptableRenderContext context, Camera camera) => beginCameraRendering?.Invoke(context, camera);
		internal static void InvokeEndCameraRendering(ScriptableRenderContext context, Camera camera) => endCameraRendering?.Invoke(context, camera);
		internal static void InvokeBeginFrameRendering(ScriptableRenderContext context, Camera[] cameras) => beginFrameRendering?.Invoke(context, cameras);
		internal static void InvokeEndFrameRendering(ScriptableRenderContext context, Camera[] cameras) => endFrameRendering?.Invoke(context, cameras);
	}

	/// <summary>
	/// Minimal scriptable render context stub so scripts that declare URP/SRP
	/// callbacks compile. Redot drives rendering through its own renderer.
	/// </summary>
	public struct ScriptableRenderContext
	{
		public void Submit() { }
		public void BeginSample(string name) { }
		public void EndSample(string name) { }
		public void DrawGizmos() { }
	}
}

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

namespace UnityEngine.Rendering
{
	public enum DynamicResScalePolicyType
	{
		ReturnsPercentage = 0,
		ReturnsMinMaxScalar = 1
	}

	public enum LightUnit
	{
		Lumen = 0,
		Lux = 1,
		Candela = 2,
		Nits = 3,
		Ev100 = 4
	}

	public static class DynamicResolutionHandler
	{
		private static Func<float>? _scaler;
		private static DynamicResScalePolicyType _policy = DynamicResScalePolicyType.ReturnsPercentage;
		public static float currentScale { get; set; } = 1f;

		public static void SetDynamicResScaler(Func<float>? scaler, DynamicResScalePolicyType policy = DynamicResScalePolicyType.ReturnsPercentage)
		{
			_scaler = scaler;
			_policy = policy;
		}

		public static void SetDynamicResScaler(Func<float>? scaler)
		{
			SetDynamicResScaler(scaler, DynamicResScalePolicyType.ReturnsPercentage);
		}

		public static float GetDynamicResScaler()
		{
			if (_scaler == null)
			{
				return 1f;
			}
			float value = _scaler();
			return _policy == DynamicResScalePolicyType.ReturnsPercentage ? value / 100f : value;
		}

		public static void ResetDynamicResScaler()
		{
			_scaler = null;
			currentScale = 1f;
		}
	}
}

namespace UnityEngine.Rendering
{
	public class VolumeParameter<T>
	{
		private T _value;

		public virtual T value
		{
			get => _value;
			set => _value = value;
		}

		public bool overrideState { get; set; }

		public VolumeParameter()
		{
			_value = default!;
		}

		public VolumeParameter(T value, bool overrideState = false)
		{
			_value = value;
			this.overrideState = overrideState;
		}

		public virtual void Override(T x)
		{
			value = x;
			overrideState = true;
		}

		public virtual void SetValue(T x)
		{
			value = x;
		}

		public static implicit operator T(VolumeParameter<T> parameter) => parameter == null ? default! : parameter.value;
		public static implicit operator VolumeParameter<T>(T value) => new VolumeParameter<T>(value);
	}

	public class VolumeParameter
	{
		public static VolumeParameter<T> Create<T>(T value, bool overrideState = false) => new VolumeParameter<T>(value, overrideState);
	}

	public partial class VolumeComponent : ScriptableObject
	{
		public bool active { get; set; } = true;
		public int parameters { get; set; }

		public virtual void SetAllOverridesTo(bool state) { }
		public virtual bool IsActive() => active;
	}

	public partial class VolumeProfile : ScriptableObject
	{
		private readonly Dictionary<Type, VolumeComponent> _components = new Dictionary<Type, VolumeComponent>();

		public List<VolumeComponent> components => new List<VolumeComponent>(_components.Values);
		public bool isDirty { get; set; }

		public T Add<T>(bool overrides = false) where T : VolumeComponent, new()
		{
			var component = new T();
			_components[typeof(T)] = component;
			return component;
		}

		public void Add(VolumeComponent component, bool overrides = false)
		{
			if (component != null)
			{
				_components[component.GetType()] = component;
			}
		}

		public bool TryGet<T>(out T component) where T : VolumeComponent
		{
			if (_components.TryGetValue(typeof(T), out VolumeComponent? found) && found is T typed)
			{
				component = typed;
				return true;
			}
			component = null!;
			return false;
		}

		public bool Has<T>() where T : VolumeComponent
		{
			return _components.ContainsKey(typeof(T));
		}

		public bool TryGetSubclassOf<T>(Type type, out T component) where T : VolumeComponent
		{
			foreach (VolumeComponent value in _components.Values)
			{
				if (type.IsInstanceOfType(value) && value is T typed)
				{
					component = typed;
					return true;
				}
			}
			component = null!;
			return false;
		}

		public bool Remove<T>() where T : VolumeComponent
		{
			return _components.Remove(typeof(T));
		}
	}

	public partial class Volume : MonoBehaviour
	{
		public bool isGlobal { get; set; } = true;
		public float priority { get; set; } = 0f;
		public float weight { get; set; } = 1f;
		public float blendDistance { get; set; } = 0f;
		public LayerMask layerMask { get; set; } = ~0;
		public VolumeProfile? profile { get; set; }
		public VolumeProfile? sharedProfile
		{
			get => profile;
			set => profile = value;
		}
	}
}

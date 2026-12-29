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

using Godot;

namespace UnityEngine
{
	public enum ShadowQuality
	{
		Disable = 0,
		HardOnly = 1,
		All = 2
	}

	public enum ShadowResolution
	{
		Low = 0,
		Medium = 1,
		High = 2,
		VeryHigh = 3
	}

	public enum ColorSpace
	{
		Uninitialized = -1,
		Gamma = 0,
		Linear = 1
	}

	public enum SkinWeights
	{
		None = 0,
		OneBone = 1,
		TwoBones = 2,
		FourBones = 4,
		Unlimited = 5
	}

	public static class QualitySettings
	{
		public static int vSyncCount { get; set; } = 1;
		public static int antiAliasing { get; set; } = 0;
		public static ColorSpace activeColorSpace { get; set; } = ColorSpace.Linear;
		public static SkinWeights skinWeights { get; set; } = SkinWeights.FourBones;
		public static float meshLodThreshold { get; set; } = 1f;
		public static int masterTextureLimit { get; set; } = 0;
		public static int globalTextureMipmapLimit { get; set; } = 0;
		public static int pixelLightCount { get; set; } = 4;
		public static float shadowDistance { get; set; } = 150f;
		public static float lodBias { get; set; } = 1f;
		public static int maximumLODLevel { get; set; } = 0;
		public static int shadowCascades { get; set; } = 4;
		public static ShadowQuality shadows { get; set; } = ShadowQuality.All;
		public static ShadowResolution shadowResolution { get; set; } = ShadowResolution.High;
		public static AnisotropicFiltering anisotropicFiltering { get; set; } = AnisotropicFiltering.Enable;
		public static bool softParticles { get; set; } = false;
		public static bool realtimeReflectionProbes { get; set; } = true;
		public static bool billboardsFaceCameraPosition { get; set; } = true;

		public static string[] names => new string[] { "Default" };

		public static void SetQualityLevel(int index) { }
		public static void SetQualityLevel(int index, bool applyExpensiveChanges) { }
		public static int GetQualityLevel() => 0;
		public static int AddQualityLevel() => 0;
	}
}

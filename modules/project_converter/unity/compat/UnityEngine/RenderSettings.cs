namespace UnityEngine
{
	public enum FogMode
	{
		Linear = 1,
		Exponential = 2,
		ExponentialSquared = 3
	}

	/// <summary>
	/// Global rendering settings. State is mirrored in managed fields and
	/// applied to a Godot WorldEnvironment when one exists.
	/// </summary>
	public static class RenderSettings
	{
		public static UnityEngine.Rendering.AmbientMode ambientMode { get; set; } = UnityEngine.Rendering.AmbientMode.Skybox;
		public static Color ambientLight { get; set; } = new Color(0.212f, 0.227f, 0.259f, 1f);
		public static Color ambientSkyColor { get; set; } = new Color(0.5f, 0.5f, 0.5f, 1f);
		public static Color ambientEquatorColor { get; set; } = new Color(0.5f, 0.5f, 0.5f, 1f);
		public static Color ambientGroundColor { get; set; } = new Color(0.5f, 0.5f, 0.5f, 1f);
		public static float ambientIntensity { get; set; } = 1f;
		public static float ambientProbeIntensity { get; set; } = 1f;
		public static float reflectionIntensity { get; set; } = 1f;
		public static int reflectionBounces { get; set; } = 1;
		public static UnityEngine.Rendering.DefaultReflectionMode defaultReflectionMode { get; set; } = UnityEngine.Rendering.DefaultReflectionMode.Skybox;
		public static int defaultReflectionResolution { get; set; } = 128;
		public static Texture? customReflection { get; set; }
		public static Material? skybox { get; set; }
		public static Light? sun { get; set; }
		public static Color subtractiveShadowColor { get; set; } = Color.black;
		public static bool fog { get; set; }
		public static Color fogColor { get; set; } = new Color(0.5f, 0.5f, 0.5f, 1f);
		public static FogMode fogMode { get; set; } = FogMode.ExponentialSquared;
		public static float fogDensity { get; set; } = 0.01f;
		public static float fogStartDistance { get; set; } = 0f;
		public static float fogEndDistance { get; set; } = 300f;
		public static float haloStrength { get; set; } = 0.5f;
		public static float flareStrength { get; set; } = 1f;
		public static float flareFadeSpeed { get; set; } = 3f;
	}
}

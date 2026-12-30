namespace UnityEngine
{
	public enum ReflectionProbeMode
	{
		Baked = 0,
		Realtime = 1,
		Custom = 2
	}

	public enum ReflectionProbeRefreshMode
	{
		OnAwake = 0,
		EveryFrame = 1,
		ViaScripting = 2
	}

	public enum ReflectionProbeTimeSlicingMode
	{
		AllFacesAtOnce = 0,
		IndividualFaces = 1,
		NoTimeSlicing = 2
	}

	public enum ReflectionProbeBlendInfo
	{
		None = 0
	}

	public class ReflectionProbe : ComponentBase
	{
		public Vector3 center { get; set; } = Vector3.zero;
		public Vector3 size { get; set; } = Vector3.one;
		public float intensity { get; set; } = 1f;
		public float importance { get; set; } = 1f;
		public float blendDistance { get; set; } = 1f;
		public float nearClipPlane { get; set; } = 0.3f;
		public float farClipPlane { get; set; } = 1000f;
		public int resolution { get; set; } = 128;
		public int cullingMask { get; set; } = -1;
		public int importanceInt { get; set; } = 1;
		public bool boxProjection { get; set; }
		public bool hdr { get; set; } = true;
		public Color backgroundColor { get; set; } = Color.black;
		public ReflectionProbeMode mode { get; set; } = ReflectionProbeMode.Baked;
		public ReflectionProbeRefreshMode refreshMode { get; set; } = ReflectionProbeRefreshMode.OnAwake;
		public ReflectionProbeTimeSlicingMode timeSlicingMode { get; set; } = ReflectionProbeTimeSlicingMode.AllFacesAtOnce;
		public int RenderProbe() => 0;
		public void SetTexture(Texture? texture) { }
	}
}

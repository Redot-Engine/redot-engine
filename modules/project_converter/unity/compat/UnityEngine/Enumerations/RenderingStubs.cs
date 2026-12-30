using System;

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

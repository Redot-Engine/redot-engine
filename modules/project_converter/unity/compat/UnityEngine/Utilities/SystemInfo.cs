using System;
using UnityEngine.Rendering;

namespace UnityEngine
{
	public static class SystemInfo
	{
		public static int processorCount => Environment.ProcessorCount;
		public static string processorType => Environment.GetEnvironmentVariable("PROCESSOR_IDENTIFIER") ?? "Unknown";
		public static string graphicsDeviceName => "Redot Renderer";
		public static int graphicsMemorySize => 0;
		public static GraphicsDeviceType graphicsDeviceType => GraphicsDeviceType.Vulkan;
		public static bool graphicsUVStartsAtTop => true;
		public static string operatingSystem => Environment.OSVersion.ToString();
		public static string deviceModel => "PC";
		public static string deviceName => Environment.MachineName;
		public static int systemMemorySize => 0;
		public static int graphicsShaderLevel => 50;
		public static bool supportsComputeShaders => true;
		public static bool supportsInstancing => true;
		public static int maxTextureSize => 4096;
	}
}

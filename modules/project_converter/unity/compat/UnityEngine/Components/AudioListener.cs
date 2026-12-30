using Godot;

namespace UnityEngine
{
	public class AudioListener : ComponentBase
	{
		public static bool pause { get; set; }
		public static float volume { get; set; } = 1f;
		public AudioVelocityUpdateMode velocityUpdateMode { get; set; } = AudioVelocityUpdateMode.Auto;

		public static void GetOutputData(float[] samples, int channel) { }
		public static void GetSpectrumData(float[] samples, int channel, FFTWindow window) { }

		public override void Init()
		{
			Godot.AudioListener3D listener = new Godot.AudioListener3D();
			if (gameObject != null)
			{
				gameObject.godot.AddChild(listener);
			}
		}
	}
}

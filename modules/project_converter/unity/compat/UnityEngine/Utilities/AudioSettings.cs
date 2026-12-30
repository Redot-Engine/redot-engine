using Godot;

namespace UnityEngine
{
	public enum AudioSpeakerMode
	{
		Raw = 0,
		Mono = 1,
		Stereo = 2,
		Quad = 3,
		Surround = 4,
		Mode5point1 = 5,
		Mode7point1 = 6,
		Prologic = 7
	}

	public struct AudioConfiguration
	{
		public AudioSpeakerMode speakerMode;
		public int dspBufferSize;
		public int sampleRate;
		public int numRealVoices;
		public int numVirtualVoices;
	}

	public static class AudioSettings
	{
		public static int outputSampleRate { get; set; } = 44100;
		public static AudioSpeakerMode speakerMode { get; set; } = AudioSpeakerMode.Stereo;
		public static double dspTime => Time.unscaledTimeAsDouble;

		public static AudioConfiguration GetConfiguration()
		{
			return new AudioConfiguration
			{
				speakerMode = speakerMode,
				dspBufferSize = 1024,
				sampleRate = outputSampleRate,
				numRealVoices = 32,
				numVirtualVoices = 512
			};
		}

		public static bool Reset(AudioConfiguration config)
		{
			if (config.sampleRate > 0)
			{
				outputSampleRate = config.sampleRate;
			}
			speakerMode = config.speakerMode;
			return true;
		}
	}
}

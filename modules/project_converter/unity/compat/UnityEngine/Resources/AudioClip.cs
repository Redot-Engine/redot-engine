using System;

namespace UnityEngine
{
	public sealed class AudioClip : Object
	{
		public delegate void PCMReaderCallback(float[] data);
		public delegate void PCMSetPositionCallback(int position);

		internal Godot.AudioStream? godotStream;

		public bool ambisonic { get; set; }
		public int channels { get; set; } = 2;
		public int frequency { get; set; } = 44100;
		public float length { get; set; }
		public bool loadInBackground { get; set; }
		public AudioDataLoadState loadState { get; set; } = AudioDataLoadState.Loaded;
		public AudioClipLoadType loadType { get; set; } = AudioClipLoadType.DecompressOnLoad;
		public bool preloadAudioData { get; set; } = true;
		public int samples { get; set; }

		private float[]? _data;

		public bool GetData(float[] data, int offsetSamples)
		{
			if (data == null || _data == null)
			{
				return false;
			}
			int count = Math.Min(data.Length, _data.Length - offsetSamples);
			if (count > 0)
			{
				Array.Copy(_data, offsetSamples, data, 0, count);
			}
			return true;
		}

		public bool SetData(float[] data, int offsetSamples)
		{
			if (data == null)
			{
				return false;
			}
			if (_data == null || _data.Length < offsetSamples + data.Length)
			{
				_data = new float[offsetSamples + data.Length];
			}
			Array.Copy(data, 0, _data, offsetSamples, data.Length);
			return true;
		}

		public bool LoadAudioData() => true;
		public bool UnloadAudioData() => true;

		public static AudioClip Create(string name, int lengthSamples, int channels, int frequency, bool stream)
		{
			return Create(name, lengthSamples, channels, frequency, stream, null, null);
		}

		public static AudioClip Create(string name, int lengthSamples, int channels, int frequency, bool stream, PCMReaderCallback? pcmReaderCallback)
		{
			return Create(name, lengthSamples, channels, frequency, stream, pcmReaderCallback, null);
		}

		public static AudioClip Create(string name, int lengthSamples, int channels, int frequency, bool stream, PCMReaderCallback? pcmReaderCallback, PCMSetPositionCallback? pcmSetPositionCallback)
		{
			AudioClip clip = new AudioClip
			{
				name = name ?? "",
				samples = lengthSamples,
				channels = channels,
				frequency = frequency,
				length = frequency > 0 ? (float)lengthSamples / frequency : 0f
			};
			clip._data = new float[lengthSamples * Math.Max(1, channels)];
			pcmReaderCallback?.Invoke(clip._data);
			return clip;
		}
	}
}

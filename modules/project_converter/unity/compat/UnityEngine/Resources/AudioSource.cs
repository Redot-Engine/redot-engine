using System;
using Godot;

namespace UnityEngine
{
	public enum AudioRolloffMode
	{
		Logarithmic = 0,
		Linear = 1,
		Custom = 2
	}

	public enum FFTWindow
	{
		Rectangular = 0,
		Triangle = 1,
		Hamming = 2,
		Hanning = 3,
		Blackman = 4,
		BlackmanHarris = 5
	}

	public enum AudioVelocityUpdateMode
	{
		Auto = 0,
		Fixed = 1,
		Dynamic = 2
	}

	/// <summary>
	/// Audio playback component. Wraps the AudioStreamPlayer node created by
	/// the Unity importer (or creates one on demand) and mirrors the common
	/// UnityEngine.AudioSource API.
	/// </summary>
	public partial class AudioSource : ComponentBase
	{
		private AudioClip? _clip;
		private bool _loop = false;
		private bool _playOnAwake = true;
		private float _volume = 1f;
		private float _pitch = 1f;
		private bool _mute = false;
		private float _delay = 0f;
		private float _panStereo = 0f;
		private float _spatialBlend = 0f;
		private float _reverbZoneMix = 1f;
		private float _dopplerLevel = 1f;
		private float _spread = 0f;
		private float _minDistance = 1f;
		private float _maxDistance = 500f;
		private AudioRolloffMode _rolloffMode = AudioRolloffMode.Logarithmic;
		private int _priority = 128;
		private bool _bypassEffects = false;
		private bool _bypassListenerEffects = false;
		private bool _bypassReverbZones = false;
		private bool _ignoreListenerPause = false;
		private bool _ignoreListenerVolume = false;
		private bool _playOnAwakeInitialized = false;

		private Godot.AudioStreamPlayer? GodotPlayer2D
		{
			get
			{
				Godot.Node? node = gameObject?.godot;
				if (node == null)
				{
					return null;
				}
				if (node is Godot.AudioStreamPlayer self)
				{
					return self;
				}
				foreach (Godot.Node child in node.GetChildren())
				{
					if (child is Godot.AudioStreamPlayer player)
					{
						return player;
					}
				}
				return null;
			}
		}

		private Godot.AudioStreamPlayer3D? GodotPlayer3D
		{
			get
			{
				Godot.Node? node = gameObject?.godot;
				if (node == null)
				{
					return null;
				}
				if (node is Godot.AudioStreamPlayer3D self)
				{
					return self;
				}
				foreach (Godot.Node child in node.GetChildren())
				{
					if (child is Godot.AudioStreamPlayer3D player)
					{
						return player;
					}
				}
				return null;
			}
		}

		private Godot.AudioStreamPlayer EnsurePlayer2D()
		{
			Godot.AudioStreamPlayer? player = GodotPlayer2D;
			if (player != null)
			{
				return player;
			}
			player = new Godot.AudioStreamPlayer();
			player.Name = "Audio";
			gameObject?.godot.AddChild(player);
			return player;
		}

		public AudioClip? clip
		{
			get => _clip;
			set
			{
				_clip = value;
				Godot.AudioStream? stream = value?.godotStream;
				if (GodotPlayer2D != null)
				{
					GodotPlayer2D.Stream = stream;
				}
				if (GodotPlayer3D != null)
				{
					GodotPlayer3D.Stream = stream;
				}
			}
		}

		public bool loop
		{
			get => _loop;
			set
			{
				_loop = value;
				if (GodotPlayer2D != null)
				{
					GodotPlayer2D.Stream = SetStreamLoop(GodotPlayer2D.Stream, value);
				}
				if (GodotPlayer3D != null)
				{
					GodotPlayer3D.Stream = SetStreamLoop(GodotPlayer3D.Stream, value);
				}
			}
		}

		private static Godot.AudioStream? SetStreamLoop(Godot.AudioStream? stream, bool loop)
		{
			if (stream is Godot.AudioStreamOggVorbis ogg)
			{
				ogg.Loop = loop;
			}
			else if (stream is Godot.AudioStreamMP3 mp3)
			{
				mp3.Loop = loop;
			}
			else if (stream is Godot.AudioStreamWav wav)
			{
				wav.LoopMode = loop ? Godot.AudioStreamWav.LoopModeEnum.Forward : Godot.AudioStreamWav.LoopModeEnum.Disabled;
			}
			return stream;
		}

		public bool playOnAwake
		{
			get => _playOnAwake;
			set
			{
				_playOnAwake = value;
				_playOnAwakeInitialized = true;
				if (GodotPlayer2D != null)
				{
					GodotPlayer2D.Autoplay = value;
				}
				if (GodotPlayer3D != null)
				{
					GodotPlayer3D.Autoplay = value;
				}
			}
		}

		public float volume
		{
			get => _volume;
			set
			{
				_volume = Mathf.Clamp01(value);
				double db = Mathf.LinearToDb(_volume);
				if (GodotPlayer2D != null)
				{
					GodotPlayer2D.VolumeDb = (float)db;
				}
				if (GodotPlayer3D != null)
				{
					GodotPlayer3D.VolumeDb = (float)db;
				}
			}
		}

		public float volumeDb
		{
			get => (float)Mathf.LinearToDb(_volume);
			set => volume = (float)Mathf.DbToLinear(value);
		}

		public float pitch
		{
			get => _pitch;
			set
			{
				_pitch = value;
				if (GodotPlayer2D != null)
				{
					GodotPlayer2D.PitchScale = value;
				}
				if (GodotPlayer3D != null)
				{
					GodotPlayer3D.PitchScale = value;
				}
			}
		}

		public bool mute
		{
			get => _mute;
			set
			{
				_mute = value;
				if (GodotPlayer2D != null)
				{
					GodotPlayer2D.StreamPaused = value;
				}
				if (GodotPlayer3D != null)
				{
					GodotPlayer3D.StreamPaused = value;
				}
			}
		}

		public float delay { get => _delay; set => _delay = Mathf.Max(0f, value); }
		public float panStereo { get => _panStereo; set => _panStereo = Mathf.Clamp(value, -1f, 1f); }
		public float panLevel { get => _spatialBlend; set => spatialBlend = value; }
		public float spatialBlend { get => _spatialBlend; set => _spatialBlend = Mathf.Clamp01(value); }
		public float reverbZoneMix { get => _reverbZoneMix; set => _reverbZoneMix = value; }
		public float dopplerLevel { get => _dopplerLevel; set => _dopplerLevel = value; }
		public float spread { get => _spread; set => _spread = value; }

		public float minDistance
		{
			get => _minDistance;
			set => _minDistance = value;
		}

		public float maxDistance
		{
			get => _maxDistance;
			set
			{
				_maxDistance = value;
				if (GodotPlayer3D != null)
				{
					GodotPlayer3D.MaxDistance = value;
				}
			}
		}

		public AudioRolloffMode rolloffMode { get => _rolloffMode; set => _rolloffMode = value; }
		public int priority { get => _priority; set => _priority = value; }
		public bool bypassEffects { get => _bypassEffects; set => _bypassEffects = value; }
		public bool bypassListenerEffects { get => _bypassListenerEffects; set => _bypassListenerEffects = value; }
		public bool bypassReverbZones { get => _bypassReverbZones; set => _bypassReverbZones = value; }
		public bool ignoreListenerPause { get => _ignoreListenerPause; set => _ignoreListenerPause = value; }
		public bool ignoreListenerVolume { get => _ignoreListenerVolume; set => _ignoreListenerVolume = value; }
		public AudioVelocityUpdateMode velocityUpdateMode { get; set; } = AudioVelocityUpdateMode.Auto;
		public bool isVirtual => false;
		public bool isPlaying => (GodotPlayer2D?.Playing ?? false) || (GodotPlayer3D?.Playing ?? false);
		public bool isPaused => (GodotPlayer2D?.StreamPaused ?? false) || (GodotPlayer3D?.StreamPaused ?? false);

		public float time
		{
			get
			{
				if (GodotPlayer2D != null) return GodotPlayer2D.GetPlaybackPosition();
				if (GodotPlayer3D != null) return GodotPlayer3D.GetPlaybackPosition();
				return 0f;
			}
			set
			{
				if (GodotPlayer2D != null && GodotPlayer2D.Playing) GodotPlayer2D.Seek(value);
				if (GodotPlayer3D != null && GodotPlayer3D.Playing) GodotPlayer3D.Seek(value);
			}
		}

		public int timeSamples
		{
			get => Mathf.RoundToInt(time * 44100f);
			set => time = value / 44100f;
		}

		public void Play()
		{
			Godot.AudioStreamPlayer player = EnsurePlayer2D();
			player.Play();
		}

		public void Play(ulong delay)
		{
			_delay = delay / 1000000f;
			Play();
		}

		public void PlayDelayed(float delay)
		{
			_delay = delay;
			if (delay <= 0f)
			{
				Play();
				return;
			}
			Godot.Node? host = gameObject?.godot;
			Godot.SceneTree? tree = host?.GetTree();
			if (tree == null)
			{
				Play();
				return;
			}
			tree.CreateTimer(delay).Timeout += () =>
			{
				if (GodotObject.IsInstanceValid(host)) Play();
			};
		}

		public void PlayScheduled(double time) => Play();
		public void SetScheduledEndTime(double time) { }
		public void SetScheduledStartTime(double time) { }

		public void Stop()
		{
			GodotPlayer2D?.Stop();
			GodotPlayer3D?.Stop();
		}

		public void Pause()
		{
			if (GodotPlayer2D != null) GodotPlayer2D.StreamPaused = true;
			if (GodotPlayer3D != null) GodotPlayer3D.StreamPaused = true;
		}

		public void UnPause()
		{
			if (GodotPlayer2D != null) GodotPlayer2D.StreamPaused = false;
			if (GodotPlayer3D != null) GodotPlayer3D.StreamPaused = false;
		}

		public void PlayOneShot(AudioClip? audioClip)
		{
			PlayOneShot(audioClip, 1f);
		}

		public void PlayOneShot(AudioClip? audioClip, float volumeScale)
		{
			Godot.AudioStream? stream = audioClip?.godotStream;
			if (stream == null)
			{
				return;
			}
			Godot.AudioStreamPlayer player = new Godot.AudioStreamPlayer();
			player.Stream = stream;
			player.VolumeDb = (float)Mathf.LinearToDb(Mathf.Clamp01(_volume * volumeScale));
			player.PitchScale = _pitch;
			player.Autoplay = true;
			Godot.Node? host = gameObject?.godot;
			if (host == null)
			{
				return;
			}
			host.AddChild(player);
			player.Finished += () => { if (GodotObject.IsInstanceValid(player)) player.QueueFree(); };
		}

		public void GetOutputData(float[] samples, int channel)
		{
			if (samples != null)
			{
				Array.Clear(samples, 0, samples.Length);
			}
		}

		public void GetSpectrumData(float[] samples, int channel, FFTWindow window)
		{
			if (samples != null)
			{
				Array.Clear(samples, 0, samples.Length);
			}
		}

		public static void PlayClipAtPoint(AudioClip clip, Vector3 position)
		{
			PlayClipAtPoint(clip, position, 1f);
		}

		public static void PlayClipAtPoint(AudioClip clip, Vector3 position, float volume)
		{
			Godot.SceneTree? tree = Godot.Engine.GetMainLoop() as Godot.SceneTree;
			Godot.Node? root = tree?.CurrentScene ?? tree?.Root;
			if (root == null || clip?.godotStream == null)
			{
				return;
			}
			Godot.AudioStreamPlayer3D player = new Godot.AudioStreamPlayer3D();
			player.Stream = clip.godotStream;
			player.VolumeDb = (float)Mathf.LinearToDb(volume);
			player.Position = Transform.ToGodotPosition(position);
			player.Autoplay = true;
			root.AddChild(player);
			player.Finished += () => { if (GodotObject.IsInstanceValid(player)) player.QueueFree(); };
		}
	}
}

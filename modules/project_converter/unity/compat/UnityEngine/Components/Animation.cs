using System.Collections.Generic;
using System.Linq;
using Godot;

namespace UnityEngine
{
	public enum PlayMode
	{
		StopSameLayer = 0,
		StopAll = 1,
		Queue = 2
	}

	public enum AnimationBlendMode
	{
		Blend = 0,
		Additive = 1
	}

	public enum AnimationPlayMode
	{
		StopSameLayer = 0,
		StopAll = 1,
		Queue = 2
	}

	public enum QueueMode
	{
		CompleteOthers = 0,
		PlayNow = 2
	}

	public enum AnimationCullingType
	{
		AlwaysAnimate = 0,
		BasedOnRenderers = 1,
		BasedOnClipBounds = 2,
		BasedOnUserBounds = 3
	}

	public class AnimationState
	{
		public string name { get; set; } = "";
		public AnimationClip? clip { get; set; }
		public float speed { get; set; } = 1f;
		public float weight { get; set; } = 1f;
		public float time { get; set; }
		public float normalizedTime { get; set; }
		public float length => clip?.length ?? 0f;
		public bool enabled { get; set; } = true;
		public WrapMode wrapMode { get; set; } = WrapMode.Loop;
		public int layer { get; set; }
		public AnimationBlendMode blendMode { get; set; } = AnimationBlendMode.Blend;

		public void AddMixingTransform(Transform mix, bool recursive = true) { }
		public void RemoveMixingTransform(Transform mix) { }
	}

	/// <summary>
	/// Legacy animation component. Clips registered with AddClip are tracked by
	/// name and, when a Godot AnimationPlayer exists on the node, playback is
	/// forwarded to it as well.
	/// </summary>
	public class Animation : ComponentBase
	{
		private readonly Dictionary<string, AnimationClip> _clips = new Dictionary<string, AnimationClip>();
		private readonly Dictionary<string, AnimationState> _states = new Dictionary<string, AnimationState>();
		private string? _currentClip;
		private bool _playing;
		private float _speed = 1f;

		public AnimationClip? clip
		{
			get => _currentClip != null && _clips.TryGetValue(_currentClip, out AnimationClip clip) ? clip : _clips.Values.FirstOrDefault();
			set
			{
				if (value != null)
				{
					string name = string.IsNullOrEmpty(value.name) ? "clip" : value.name;
					_clips[name] = value;
					_currentClip = name;
				}
			}
		}

		public WrapMode wrapMode { get; set; } = WrapMode.Loop;
		public bool playAutomatically { get; set; } = true;
		public bool animatePhysics { get; set; }
		public bool animateOnlyIfVisible { get; set; }
		public AnimationCullingType cullingType { get; set; } = AnimationCullingType.AlwaysAnimate;
		public Bounds localBounds { get; set; } = new Bounds(Vector3.zero, Vector3.one);
		public bool isPlaying => _playing;

		public AnimationState this[string name]
		{
			get
			{
				if (!_states.TryGetValue(name, out AnimationState state))
				{
					state = new AnimationState
					{
						name = name,
						clip = _clips.TryGetValue(name, out AnimationClip clip) ? clip : null,
						wrapMode = wrapMode
					};
					_states[name] = state;
				}
				return state;
			}
		}

		private Godot.AnimationPlayer? GodotPlayer => gameObject?.godot is Node node ? node.GetNodeOrNull<Godot.AnimationPlayer>("AnimationPlayer") ?? (node as Godot.AnimationPlayer) : null;

		public void AddClip(AnimationClip clip, string newName)
		{
			if (clip == null)
			{
				return;
			}
			_clips[newName] = clip;
			_states.Remove(newName);
		}

		public void AddClip(AnimationClip clip, string newName, int firstFrame, int lastFrame, bool addLoopFrame)
		{
			AddClip(clip, newName);
		}

		public void RemoveClip(AnimationClip clip)
		{
			if (clip == null)
			{
				return;
			}
			foreach (string key in _clips.Where(pair => pair.Value == clip).Select(pair => pair.Key).ToArray())
			{
				_clips.Remove(key);
				_states.Remove(key);
			}
		}

		public void RemoveClip(string clipName)
		{
			_clips.Remove(clipName);
			_states.Remove(clipName);
		}

		public AnimationClip? GetClip(string name)
		{
			return _clips.TryGetValue(name, out AnimationClip clip) ? clip : null;
		}

		public int GetClipCount() => _clips.Count;

		public bool Play()
		{
			if (string.IsNullOrEmpty(_currentClip))
			{
				return Play(_clips.Keys.FirstOrDefault() ?? "");
			}
			return Play(_currentClip);
		}

		public bool Play(PlayMode mode) => Play();

		public bool Play(string animation)
		{
			if (!_clips.ContainsKey(animation))
			{
				_states.TryGetValue(animation, out AnimationState? state);
				if (state?.clip != null)
				{
					_clips[animation] = state.clip;
				}
				else
				{
					_playing = false;
					return false;
				}
			}
			_currentClip = animation;
			_playing = true;
			GodotPlayer?.Play(animation);
			return true;
		}

		public bool Play(string animation, PlayMode mode) => Play(animation);

		public void CrossFade(string animation, float fadeLength = 0.3f, PlayMode mode = PlayMode.StopSameLayer)
		{
			Play(animation);
		}

		public void CrossFadeQueued(string animation, float fadeLength = 0.3f, QueueMode queue = QueueMode.CompleteOthers, PlayMode mode = PlayMode.StopSameLayer)
		{
			Play(animation);
		}

		public void PlayQueued(string animation, QueueMode queue = QueueMode.CompleteOthers, PlayMode mode = PlayMode.StopSameLayer)
		{
			Play(animation);
		}

		public void Stop()
		{
			_playing = false;
			GodotPlayer?.Stop();
		}

		public void Stop(string animation)
		{
			if (_currentClip == animation)
			{
				Stop();
			}
		}

		public void Rewind()
		{
			GodotPlayer?.Seek(0.0, true);
		}

		public void Rewind(string animation)
		{
			if (_currentClip == animation)
			{
				Rewind();
			}
		}

		public void Sample()
		{
		}

		public bool IsPlaying(string animation) => _playing && _currentClip == animation;

		public void Blend(string animation, float targetWeight, float fadeLength = 0.3f)
		{
			Play(animation);
			if (_states.TryGetValue(animation, out AnimationState state))
			{
				state.weight = targetWeight;
			}
		}

		public void SyncLayer(int layer) { }
	}
}

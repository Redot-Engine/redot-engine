using System;
using System.Collections.Generic;
using UnityEngine;

namespace UnityEngine
{
	/// <summary>
	/// Exposed reference used by Timeline/Playables assets to reference scene
	/// objects without a hard serialized dependency.
	/// </summary>
	public interface IExposedPropertyTable
	{
		void SetReferenceValue(PropertyName id, Object value);
		Object GetReferenceValue(PropertyName id, out bool idValid);
		void ClearReferenceValue(PropertyName id);
	}

	public struct ExposedReference<T> where T : class
	{
		public PropertyName exposedName;
		public Object? defaultValue;

		public T? Resolve(IExposedPropertyTable? resolver)
		{
			if (resolver != null)
			{
				Object? resolved = resolver.GetReferenceValue(exposedName, out bool valid);
				if (valid)
				{
					if (resolved is T typed)
					{
						return typed;
					}
				}
			}
			return defaultValue as T;
		}

		public T? Resolve(UnityEngine.Playables.PlayableGraph graph)
		{
			return Resolve(graph.GetResolver());
		}
	}

	public struct PropertyName : IEquatable<PropertyName>
	{
		private string? _name;

		public PropertyName(string name)
		{
			_name = name;
		}

		public PropertyName(int id)
		{
			_name = id.ToString();
		}

		public string? String => _name;

		public static implicit operator PropertyName(string name) => new PropertyName(name);
		public static implicit operator PropertyName(int id) => new PropertyName(id);
		public static bool operator ==(PropertyName a, PropertyName b) => string.Equals(a._name, b._name, StringComparison.Ordinal);
		public static bool operator !=(PropertyName a, PropertyName b) => !(a == b);
		public bool Equals(PropertyName other) => _name == other._name;
		public override bool Equals(object? obj) => obj is PropertyName other && Equals(other);
		public override int GetHashCode() => _name != null ? _name.GetHashCode() : 0;
		public override string ToString() => _name ?? "";
	}
}

namespace UnityEngine.Playables
{
	public enum PlayState
	{
		Paused = 0,
		Playing = 1
	}

	public enum DirectorUpdateMode
	{
		DSPClock = 0,
		GameTime = 1,
		UnscaledGameTime = 2,
		Manual = 3
	}

	[Flags]
	public enum DirectorWrapMode
	{
		Hold = 0,
		Loop = 1,
		None = 2
	}

	public struct FrameData
	{
		[Flags]
		public enum EvaluationType
		{
			Evaluate = 1,
			Playback = 2,
			Dirty = 4,
			Delayed = 8
		}

		internal ulong m_FrameID;
		internal double m_DeltaTime;
		internal float m_Weight;
		internal float m_EffectiveWeight;
		internal double m_EffectiveParentDelay;
		internal float m_EffectiveParentSpeed;
		internal float m_EffectiveSpeed;
		internal EvaluationType m_EvaluationType;
		internal PlayState m_PlayState;
		internal int m_Output;
		internal bool m_SeekOccurred;
		internal bool m_TimeLooped;
		internal bool m_TimeHeld;

		public ulong frameId => m_FrameID;
		public float deltaTime => (float)m_DeltaTime;
		public float weight => m_Weight;
		public float effectiveWeight => m_EffectiveWeight;
		public float effectiveSpeed => m_EffectiveSpeed;
		public EvaluationType evaluationType
		{
			get => m_EvaluationType;
			set => m_EvaluationType = value;
		}
		public int output => m_Output;
		public bool seekOccurred => m_SeekOccurred;
		public bool timeLooped => m_TimeLooped;
		public bool timeHeld => m_TimeHeld;
		public PlayState playState => m_PlayState;
		public double effectiveParentDelay => m_EffectiveParentDelay;
		public float effectiveParentSpeed => m_EffectiveParentSpeed;
	}

	public struct PlayableGraph
	{
		private object? _resolver;

		public static PlayableGraph Create()
		{
			return new PlayableGraph();
		}

		public bool IsValid() => true;
		public void Destroy() { }
		public void Play() { }
		public void Stop() { }
		public void Evaluate() { }
		public void Evaluate(double deltaTime) { }
		public IExposedPropertyTable? GetResolver() => _resolver as IExposedPropertyTable;
		public void SetResolver(IExposedPropertyTable? resolver) => _resolver = resolver;
		public Playable GetRootPlayable(int index) => default;
		public int GetRootPlayableCount() => 0;
		public Playable Output;
	}

	public struct Playable
	{
		private object? _handle;
		private object? _behaviour;

		internal Playable(object? handle, object? behaviour = null)
		{
			_handle = handle;
			_behaviour = behaviour;
		}

		internal object? Behaviour => _behaviour;

		public static Playable Null => default;

		public bool IsValid() => _handle != null || _behaviour != null;
		public void Destroy() { }
		public void Play() { }
		public void Pause() { }
		public void SetSpeed(double speed) { }
		public double GetSpeed() => 1.0;
		public void SetTime(double time) { }
		public double GetTime() => 0.0;
		public void SetDuration(double duration) { }
		public double GetDuration() => 0.0;
		public bool IsDone() => false;

		public int GetInputCount()
		{
			return _handle is PlayableInputList list ? list.Inputs.Count : 0;
		}

		public Playable GetInput(int inputPort)
		{
			if (_handle is PlayableInputList list && inputPort >= 0 && inputPort < list.Inputs.Count)
			{
				return list.Inputs[inputPort];
			}
			return default;
		}

		public void SetInputCount(int inputCount)
		{
			if (_handle is PlayableInputList list)
			{
				while (list.Inputs.Count < inputCount)
				{
					list.Inputs.Add(default);
					list.Weights.Add(0f);
				}
				while (list.Inputs.Count > inputCount)
				{
					list.Inputs.RemoveAt(list.Inputs.Count - 1);
					list.Weights.RemoveAt(list.Weights.Count - 1);
				}
			}
			else if (inputCount > 0)
			{
				var newList = new PlayableInputList();
				for (int i = 0; i < inputCount; i++)
				{
					newList.Inputs.Add(default);
					newList.Weights.Add(1f);
				}
				_handle = newList;
			}
		}

		public void SetInputWeight(int inputIndex, float weight)
		{
			if (_handle is PlayableInputList list && inputIndex >= 0 && inputIndex < list.Weights.Count)
			{
				list.Weights[inputIndex] = weight;
			}
		}

		public void SetInputWeight(Playable input, float weight)
		{
			if (_handle is PlayableInputList list)
			{
				for (int i = 0; i < list.Inputs.Count; i++)
				{
					if (list.Inputs[i].Equals(input))
					{
						list.Weights[i] = weight;
						return;
					}
				}
			}
		}

		public float GetInputWeight(int inputIndex)
		{
			if (_handle is PlayableInputList list && inputIndex >= 0 && inputIndex < list.Weights.Count)
			{
				return list.Weights[inputIndex];
			}
			return 0f;
		}

		public PlayState GetPlayState()
		{
			return _handle is PlayableInputList list ? list.PlayState : PlayState.Paused;
		}

		public void SetPlayState(PlayState state)
		{
			if (_handle is PlayableInputList list)
			{
				list.PlayState = state;
			}
		}

		public void SetPropagateSetTime(bool value) { }
		public void SetTraversalMode(object mode) { }

		public PlayableGraph GetGraph() => PlayableGraph.Create();
	}

	internal sealed class PlayableInputList
	{
		public readonly List<Playable> Inputs = new List<Playable>();
		public readonly List<float> Weights = new List<float>();
		public PlayState PlayState = PlayState.Paused;
	}

	public struct ScriptPlayable<T> where T : PlayableBehaviour, new()
	{
		private Playable _playable;

		public static ScriptPlayable<T> Create(PlayableGraph graph, int inputCount = 0)
		{
			var list = new PlayableInputList();
			for (int i = 0; i < inputCount; i++)
			{
				list.Inputs.Add(default);
				list.Weights.Add(0f);
			}
			var behaviour = new T();
			var scriptPlayable = new ScriptPlayable<T>
			{
				_playable = new Playable(list, behaviour)
			};
			return scriptPlayable;
		}

		public T GetBehaviour()
		{
			return _playable.Behaviour is T behaviour ? behaviour : new T();
		}

		public void SetInputCount(int inputCount) => _playable.SetInputCount(inputCount);
		public int GetInputCount() => _playable.GetInputCount();
		public Playable GetInput(int inputPort) => _playable.GetInput(inputPort);
		public void SetInputWeight(int inputIndex, float weight) => _playable.SetInputWeight(inputIndex, weight);
		public float GetInputWeight(int inputIndex) => _playable.GetInputWeight(inputIndex);
		public PlayState GetPlayState() => _playable.GetPlayState();
		public bool IsValid() => _playable.IsValid();

		public static implicit operator Playable(ScriptPlayable<T> scriptPlayable) => scriptPlayable._playable;
		public static explicit operator ScriptPlayable<T>(Playable playable) => new ScriptPlayable<T> { _playable = playable };
	}

	public abstract class PlayableBehaviour
	{
		public virtual void OnGraphStart(Playable playable) { }
		public virtual void OnGraphStop(Playable playable) { }
		public virtual void OnBehaviourPlay(Playable playable, FrameData info) { }
		public virtual void OnBehaviourPause(Playable playable, FrameData info) { }
		public virtual void PrepareFrame(Playable playable, FrameData info) { }
		public virtual void ProcessFrame(Playable playable, FrameData info, object? playerData) { }
		public virtual void OnPlayableCreate(Playable playable) { }
		public virtual void OnPlayableDestroy(Playable playable) { }
	}

	public abstract partial class PlayableAsset : ScriptableObject
	{
		public virtual double duration => 0.0;
		public virtual Playable CreatePlayable(PlayableGraph graph, GameObject? owner) => default;
	}

	public class PlayableDirector : ComponentBase
	{
		public PlayState state { get; set; } = PlayState.Paused;
		public DirectorUpdateMode timeUpdateMode { get; set; } = DirectorUpdateMode.GameTime;
		public double time { get; set; }
		public double initialTime { get; set; }
		public double duration => 0.0;
		public bool playOnAwake { get; set; } = true;
		public PlayableAsset? playableAsset { get; set; }
		public PlayableGraph playableGraph => PlayableGraph.Create();

		public void Play() { state = PlayState.Playing; }
		public void Stop() { state = PlayState.Paused; }
		public void Pause() { state = PlayState.Paused; }
		public void Resume() { state = PlayState.Playing; }
		public void Evaluate() { }
		public void RebuildGraph() { }
		public void DeferredEvaluate() { }
		public void ClearGenericBinding(Object key) { }
		public void SetGenericBinding(Object key, Object? value) { }
		public Object? GetGenericBinding(Object key) => null;
	}

	public interface IPropertyCollector
	{
		void AddFromName<T>(string name) where T : ComponentBase;
		void AddFromName(Object? obj, string name);
		void AddObjectProperties(Object? obj, AnimationClip? clip);
		void AddClip(AnimationClip? clip, string binding);
	}
}

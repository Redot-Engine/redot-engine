using System.Collections.Generic;
using Godot;
using System;
using UnityEngine;
using UnityEngine.Playables;

namespace UnityEngine
{
	public enum AnimatorUpdateMode
	{
		Normal = 0,
		AnimatePhysics = 1,
		UnscaledTime = 2
	}

	public enum AnimatorCullingMode
	{
		AlwaysAnimate = 0,
		CullUpdateTransforms = 1,
		CullCompletely = 2
	}

	public enum AnimatorRecorderMode
	{
		Offline = 0,
		Playback = 1,
		Record = 2
	}

	public struct AnimatorStateInfo
	{
		public int fullPathHash;
		public int nameHash;
		public int shortNameHash;
		public float normalizedTime;
		public float length;
		public float speed;
		public float speedMultiplier;
		public int tagHash;
		public bool loop;
		public bool isLooping => loop;
		public bool IsName(string name) => nameHash == Animator.StringToHash(name) || shortNameHash == Animator.StringToHash(name);
		public bool IsTag(string tag) => tagHash == Animator.StringToHash(tag);
	}

	public struct AnimatorTransitionInfo
	{
		public int fullPathHash;
		public int nameHash;
		public float normalizedTime;
		public bool anyState;
		public bool IsName(string name) => nameHash == Animator.StringToHash(name);
		public bool IsUserName(string name) => nameHash == Animator.StringToHash(name);
	}

	public struct AnimatorClipInfo
	{
		public AnimationClip? clip;
		public float weight;
	}

	public class RuntimeAnimatorController : Object
	{
		public AnimationClip[] animationClips { get; set; } = new AnimationClip[0];
	}

	public class AnimatorController : RuntimeAnimatorController
	{
		public AnimatorControllerLayer[] layers { get; set; } = new AnimatorControllerLayer[0];
		public AnimatorControllerParameter[] parameters { get; set; } = new AnimatorControllerParameter[0];
	}

	public class AnimatorControllerLayer
	{
		public string name = "";
		public float defaultWeight = 1f;
		public AnimatorStateMachine stateMachine = new AnimatorStateMachine();
	}

	public class AnimatorStateMachine
	{
		public string name = "";
		public AnimatorState[] states = new AnimatorState[0];
	}

	public class AnimatorState
	{
		public string name = "";
		public Motion? motion;
	}

	public class Motion : Object { }
	public class AnimationClip : Motion
	{
		public float length { get; set; }
		public float frameRate { get; set; } = 30f;
		public bool legacy { get; set; }
		public bool isLooping { get; set; }
		public Bounds localBounds { get; set; } = new Bounds(Vector3.zero, Vector3.one);
		public WrapMode wrapMode { get; set; } = WrapMode.Default;
	}

	public class Avatar : Object
	{
		public bool isValid { get; set; } = true;
		public bool isHuman { get; set; } = false;
		public float humanScale { get; set; } = 1f;
	}

	public class AvatarMask : Object
	{
		public int transformCount { get; set; }
	}

	public class AnimatorOverrideController : RuntimeAnimatorController
	{
		private readonly Dictionary<string, AnimationClip> _overrides = new Dictionary<string, AnimationClip>();
		public RuntimeAnimatorController? runtimeAnimatorController { get; set; }
		public AnimationClip this[string name]
		{
			get => _overrides.TryGetValue(name, out var clip) ? clip : new AnimationClip();
			set => _overrides[name] = value;
		}
		public void GetOverrides(List<KeyValuePair<AnimationClip, AnimationClip>> overrides)
		{
			overrides.Clear();
			foreach (var entry in _overrides)
			{
				overrides.Add(new KeyValuePair<AnimationClip, AnimationClip>(new AnimationClip { name = entry.Key }, entry.Value));
			}
		}
		public void ApplyOverrides(IList<KeyValuePair<AnimationClip, AnimationClip>> overrides) { }
	}

	public class AnimatorControllerParameter
	{
		public string name = "";
		public AnimatorControllerParameterType type = AnimatorControllerParameterType.Float;
		public float defaultFloat = 0f;
		public int defaultInt = 0;
		public bool defaultBool = false;
		public int nameHash => Animator.StringToHash(name);
		public int defaultHash => nameHash;
	}

	public enum AnimatorControllerParameterType
	{
		Float = 1,
		Int = 3,
		Bool = 4,
		Trigger = 9
	}

	public enum HumanBodyBones
	{
		Hips = 0,
		LeftUpperLeg = 1,
		RightUpperLeg = 2,
		LeftLowerLeg = 3,
		RightLowerLeg = 4,
		LeftFoot = 5,
		RightFoot = 6,
		Spine = 7,
		Chest = 8,
		Neck = 9,
		Head = 10,
		LeftShoulder = 11,
		RightShoulder = 12,
		LeftUpperArm = 13,
		RightUpperArm = 14,
		LeftLowerArm = 15,
		RightLowerArm = 16,
		LeftHand = 17,
		RightHand = 18,
		LeftToes = 19,
		RightToes = 20,
		LeftEye = 21,
		RightEye = 22,
		Jaw = 23,
		UpperChest = 54,
		LastBone = 55
	}

	public enum AvatarIKGoal
	{
		LeftFoot = 0,
		RightFoot = 1,
		LeftHand = 2,
		RightHand = 3
	}

	public enum AvatarIKHint
	{
		LeftKnee = 0,
		RightKnee = 1,
		LeftElbow = 2,
		RightElbow = 3
	}

	public class Animator : ComponentBase
	{
		private readonly Dictionary<int, float> _floats = new Dictionary<int, float>();
		private readonly Dictionary<int, int> _integers = new Dictionary<int, int>();
		private readonly Dictionary<int, bool> _bools = new Dictionary<int, bool>();
		private readonly Dictionary<int, bool> _triggers = new Dictionary<int, bool>();
		private Godot.AnimationPlayer? GodotPlayer => gameObject?.godot.GetNodeOrNull<Godot.AnimationPlayer>("AnimationPlayer");

		public float speed { get; set; } = 1f;
		public AnimatorUpdateMode updateMode { get; set; } = AnimatorUpdateMode.Normal;
		public AnimatorCullingMode cullingMode { get; set; } = AnimatorCullingMode.AlwaysAnimate;
		public bool applyRootMotion { get; set; } = true;
		public RuntimeAnimatorController? runtimeAnimatorController { get; set; }
		public Avatar? avatar { get; set; }
		public bool isInitialized => true;
		public bool isHuman => false;
		public bool hasRootMotion => false;
		public Vector3 deltaPosition => Vector3.zero;
		public Quaternion deltaRotation => Quaternion.identity;
		public Vector3 velocity => Vector3.zero;
		public Vector3 angularVelocity => Vector3.zero;
		public Vector3 rootPosition => transform.position;
		public Quaternion rootRotation => transform.rotation;
		public int layerCount => 1;
		public float speedMultiplier => 1f;
		public AnimatorRecorderMode recorderMode => AnimatorRecorderMode.Offline;

		public static int StringToHash(string name) => name != null ? name.GetHashCode() : 0;

		public void SetBool(string name, bool value) => _bools[StringToHash(name)] = value;
		public void SetBool(int id, bool value) => _bools[id] = value;
		public bool GetBool(string name) => _bools.TryGetValue(StringToHash(name), out var v) && v;
		public bool GetBool(int id) => _bools.TryGetValue(id, out var v) && v;

		public void SetFloat(string name, float value) => _floats[StringToHash(name)] = value;
		public void SetFloat(int id, float value) => _floats[id] = value;
		public void SetFloat(string name, float value, float dampTime, float deltaTime) => SetFloat(name, value);
		public void SetFloat(int id, float value, float dampTime, float deltaTime) => SetFloat(id, value);
		public float GetFloat(string name) => _floats.TryGetValue(StringToHash(name), out var v) ? v : 0f;
		public float GetFloat(int id) => _floats.TryGetValue(id, out var v) ? v : 0f;

		public void SetInteger(string name, int value) => _integers[StringToHash(name)] = value;
		public void SetInteger(int id, int value) => _integers[id] = value;
		public int GetInteger(string name) => _integers.TryGetValue(StringToHash(name), out var v) ? v : 0;
		public int GetInteger(int id) => _integers.TryGetValue(id, out var v) ? v : 0;

		public void SetTrigger(string name) => SetTrigger(StringToHash(name));
		public void SetTrigger(int id) => _triggers[id] = true;
		public void ResetTrigger(string name) => ResetTrigger(StringToHash(name));
		public void ResetTrigger(int id) => _triggers[id] = false;

		public void Play(string stateName, int layer = -1, float normalizedTime = float.NegativeInfinity)
		{
			GodotPlayer?.Play(stateName);
		}

		public void Play(int stateNameHash, int layer = -1, float normalizedTime = float.NegativeInfinity)
		{
			Play(stateNameHash.ToString(), layer, normalizedTime);
		}

		public void PlayInFixedTime(string stateName, int layer = -1, float fixedTime = float.NegativeInfinity)
		{
			GodotPlayer?.Play(stateName);
		}

		public void CrossFade(string stateName, float normalizedTransitionDuration, int layer = -1, float normalizedTimeOffset = float.NegativeInfinity, float normalizedTransitionTime = 0f)
		{
			GodotPlayer?.Play(stateName);
		}

		public void CrossFadeInFixedTime(string stateName, float fixedTransitionDuration, int layer = -1, float fixedTimeOffset = 0f, float normalizedTransitionTime = 0f)
		{
			GodotPlayer?.Play(stateName);
		}

		public void CrossFade(string stateName, float normalizedTransitionDuration) => CrossFade(stateName, normalizedTransitionDuration, -1);
		public void CrossFadeInFixedTime(string stateName, float fixedTransitionDuration) => CrossFadeInFixedTime(stateName, fixedTransitionDuration, -1);

		public void Rebind() { }
		public void Update(float deltaTime) { }
		public void Rebind(bool always) { }

		public bool HasState(int layerIndex, int stateID) => false;

		public AnimatorStateInfo GetCurrentAnimatorStateInfo(int layerIndex)
		{
			AnimatorStateInfo info = default;
			GodotPlayer?.GetCurrentAnimation();
			return info;
		}

		public AnimatorStateInfo GetNextAnimatorStateInfo(int layerIndex) => default;
		public bool IsInTransition(int layerIndex) => false;
		public AnimatorTransitionInfo GetAnimatorTransitionInfo(int layerIndex) => default;
		public AnimatorClipInfo[] GetCurrentAnimatorClipInfo(int layerIndex) => new AnimatorClipInfo[0];
		public AnimatorClipInfo[] GetNextAnimatorClipInfo(int layerIndex) => new AnimatorClipInfo[0];
		public void GetCurrentAnimatorClipInfo(int layerIndex, List<AnimatorClipInfo> clips) => clips.Clear();
		public void GetNextAnimatorClipInfo(int layerIndex, List<AnimatorClipInfo> clips) => clips.Clear();
		public int GetCurrentAnimatorClipInfoCount(int layerIndex) => 0;
		public int GetNextAnimatorClipInfoCount(int layerIndex) => 0;

		public AnimatorControllerParameter[] parameters
		{
			get => runtimeAnimatorController is AnimatorController controller && controller.parameters != null
				? controller.parameters
				: System.Array.Empty<AnimatorControllerParameter>();
		}

		public Transform? GetBoneTransform(HumanBodyBones humanBoneId)
		{
			if (humanBoneId == HumanBodyBones.LastBone)
			{
				return null;
			}
			string boneName = humanBoneId.ToString();
			Transform? root = transform;
			return FindBoneRecursive(root, boneName);
		}

		private static Transform? FindBoneRecursive(Transform? current, string boneName)
		{
			if (current == null)
			{
				return null;
			}
			if (string.Equals(current.name, boneName, System.StringComparison.OrdinalIgnoreCase))
			{
				return current;
			}
			int childCount = current.childCount;
			for (int i = 0; i < childCount; i++)
			{
				Transform? child = current.GetChild(i);
				Transform? found = FindBoneRecursive(child, boneName);
				if (found != null)
				{
					return found;
				}
			}
			return null;
		}

		public void SetIKHintPositionWeight(AvatarIKHint hint, float value) { }
		public void SetIKHintPosition(AvatarIKHint hint, Vector3 hintPosition) { }
		public void SetIKHintRotationWeight(AvatarIKHint hint, float value) { }
		public void SetIKHintRotation(AvatarIKHint hint, Quaternion hintRotation) { }

		public void SetLayerWeight(int layerIndex, float weight) { }
		public float GetLayerWeight(int layerIndex) => 1f;
		public void SetLayerName(int layerIndex, string name) { }
		public string GetLayerName(int layerIndex) => "";
		public void SetIKPosition(AvatarIKGoal goal, Vector3 goalPosition) { }
		public void SetIKRotation(AvatarIKGoal goal, Quaternion goalRotation) { }
		public void SetIKPositionWeight(AvatarIKGoal goal, float value) { }
		public void SetIKRotationWeight(AvatarIKGoal goal, float value) { }
		public void SetLookAtPosition(Vector3 lookAtPosition) { }
		public void SetLookAtWeight(float weight) { }
	}
}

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
		private object? _behavior;

		internal Playable(object? handle, object? behavior = null)
		{
			_handle = handle;
			_behavior = behavior;
		}

		internal object? Behavior => _behavior;

		public static Playable Null => default;

		public bool IsValid() => _handle != null || _behavior != null;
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
			var behavior = new T();
			var scriptPlayable = new ScriptPlayable<T>
			{
				_playable = new Playable(list, behavior)
			};
			return scriptPlayable;
		}

		public T GetBehaviour()
		{
			return _playable.Behavior is T behavior ? behavior : new T();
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

namespace UnityEngine.Timeline
{
	public class TimelineClip
	{
		public object? asset { get; set; }
		public string displayName { get; set; } = "";
		public double start { get; set; }
		public double duration { get; set; }
		public double end => start + duration;
		public double clipIn { get; set; }
		public double timeScale { get; set; } = 1.0;
		public AnimationCurve? curves { get; set; }
		public TimelineAsset? parentTrack { get; set; }
		public int displayIndex { get; set; }
	}

	public partial class TimelineAsset : ScriptableObject
	{
		public enum MediaType
		{
			Animation = 0,
			Audio = 1,
			Texture = 2,
			Script = 3,
			Hybrid = 4,
			Group = 5,
			Activation = 6,
			Control = 7
		}

		public double duration => 0.0;
		public double fixedDuration => 0.0;
		public double editorSettings => 0.0;

		public IEnumerable<TrackAsset> GetOutputTracks() => Array.Empty<TrackAsset>();
		public IEnumerable<TrackAsset> GetRootTracks() => Array.Empty<TrackAsset>();
		public void CreateTrack(Type type, TrackAsset? parent = null) { }
		public void DeleteClip(TimelineClip clip) { }
		public TrackAsset? CreateTrack<T>(TrackAsset? parent = null) where T : TrackAsset => null;
	}

	public abstract partial class TrackAsset : PlayableAsset
	{
		public string name { get; set; } = "";
		public bool locked { get; set; }
		public bool muted { get; set; }
		public TimelineAsset? parent { get; set; }

		public virtual Playable CreateTrackMixer(PlayableGraph graph, GameObject go, int inputCount) => default;
		public virtual Playable CreateMixer(PlayableGraph graph, GameObject go, int inputCount) => CreateTrackMixer(graph, go, inputCount);
		public IEnumerable<TimelineClip> GetClips() => Array.Empty<TimelineClip>();
		public TimelineClip CreateClip<T>() where T : PlayableAsset, new() => new TimelineClip { asset = new T() };
		public TimelineClip CreateDefaultClip() => new TimelineClip();
		public IEnumerable<TrackAsset> GetChildTracks() => Array.Empty<TrackAsset>();
		public void AddClip(TimelineClip clip, double start, double duration) { }
	}

	public interface IPropertyPreview
	{
		void GatherProperties(PlayableDirector director, IPropertyCollector driver);
	}

	public interface ITimeControl
	{
		void SetTime(double time);
		void OnControlTimeStart();
		void OnControlTimeStop();
	}

	[AttributeUsage(AttributeTargets.Class, AllowMultiple = true)]
	public sealed class TrackClipTypeAttribute : Attribute
	{
		public readonly Type inspectedType;
		public readonly bool allowAutoCreate;

		public TrackClipTypeAttribute(Type clipClass, bool allowAutoCreate = false)
		{
			inspectedType = clipClass;
			this.allowAutoCreate = allowAutoCreate;
		}
	}

	[AttributeUsage(AttributeTargets.Class, AllowMultiple = false)]
	public sealed class TrackMediaTypeAttribute : Attribute
	{
		public readonly TimelineAsset.MediaType mediaType;

		public TrackMediaTypeAttribute(TimelineAsset.MediaType mode)
		{
			mediaType = mode;
		}
	}

	[AttributeUsage(AttributeTargets.Class, AllowMultiple = true)]
	public sealed class TrackBindingTypeAttribute : Attribute
	{
		public readonly Type type;
		public readonly bool allowMultiple;

		public TrackBindingTypeAttribute(Type type, bool allowMultiple = false)
		{
			this.type = type;
			this.allowMultiple = allowMultiple;
		}
	}

	[AttributeUsage(AttributeTargets.Class, AllowMultiple = false)]
	public sealed class TrackColorAttribute : Attribute
	{
		public readonly Color color;

		public TrackColorAttribute(float r, float g, float b)
		{
			color = new Color(r, g, b, 1f);
		}
	}
}

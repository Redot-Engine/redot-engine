using System.Collections.Generic;
using Godot;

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

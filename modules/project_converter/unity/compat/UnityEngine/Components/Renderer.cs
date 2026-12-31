using System.Collections.Generic;
using System.Linq;
using Godot;
using System;
namespace UnityEngine
{
	public class Renderer : ComponentBase
	{
		private MaterialPropertyBlock? _propertyBlock;

		public void GetPropertyBlock(MaterialPropertyBlock properties)
		{
			if (properties == null)
			{
				return;
			}
			properties.CopyFrom(_propertyBlock);
		}

		public void SetPropertyBlock(MaterialPropertyBlock properties)
		{
			if (_propertyBlock == null)
			{
				_propertyBlock = new MaterialPropertyBlock();
			}
			_propertyBlock.CopyFrom(properties);
			Material? targetMaterial = material ?? sharedMaterial;
			if (targetMaterial == null || properties == null)
			{
				return;
			}
			foreach (System.Collections.Generic.KeyValuePair<string, object?> pair in properties.Values)
			{
				if (pair.Value is Texture texture)
				{
					targetMaterial.SetTexture(pair.Key, texture);
				}
				else if (pair.Value is Color color)
				{
					targetMaterial.SetColor(pair.Key, color);
				}
				else if (pair.Value is float floatValue)
				{
					targetMaterial.SetFloat(pair.Key, floatValue);
				}
				else if (pair.Value is Vector4 vector)
				{
					targetMaterial.SetVector(pair.Key, vector);
				}
			}
		}

		public Material? material { get; set; }
		public Material? sharedMaterial { get; set; }
		public Material[]? materials { get; set; }
		public Material[]? sharedMaterials { get; set; }
		public bool enabled { get; set; } = true;
		public bool receiveShadows { get; set; } = true;
		public UnityEngine.Rendering.ShadowCastingMode shadowCastingMode { get; set; } = UnityEngine.Rendering.ShadowCastingMode.On;
		public UnityEngine.Rendering.ReflectionProbeUsage reflectionProbeUsage { get; set; } = UnityEngine.Rendering.ReflectionProbeUsage.BlendProbes;
		public UnityEngine.Rendering.LightProbeUsage lightProbeUsage { get; set; } = UnityEngine.Rendering.LightProbeUsage.BlendProbes;
		public bool allowOcclusionWhenDynamic { get; set; } = true;
		public Bounds bounds => new Bounds(gameObject.transform.position, Vector3.one);
		public bool isVisible
		{
			get
			{
				Godot.Node? node = gameObject?.godot;
				if (node == null || !node.IsInsideTree())
				{
					return false;
				}
				if (node is Godot.CanvasItem canvasItem && !canvasItem.IsVisibleInTree())
				{
					return false;
				}
				if (node is Godot.Node3D node3D && !node3D.IsVisibleInTree())
				{
					return false;
				}
				return true;
			}
		}
		public bool isVisibleInHierarchy => isVisible;
	}
}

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

namespace UnityEngine
{
	/// <summary>
	/// A simple kinematic character controller. Movement is applied directly to
	/// the wrapped Godot node, with a downward raycast used to approximate the
	/// grounded state.
	/// </summary>
	public class CharacterController : Collider
	{
		public float height { get; set; } = 2f;
		public float radius { get; set; } = 0.5f;
		public Vector3 center { get; set; }
		public float slopeLimit { get; set; } = 45f;
		public float stepOffset { get; set; } = 0.3f;
		public float skinWidth { get; set; } = 0.08f;
		public float minMoveDistance { get; set; } = 0.001f;
		public bool detectCollisions { get; set; } = true;
		public bool enableOverlapRecovery { get; set; } = true;

		public Vector3 velocity { get; private set; }
		public bool isGrounded { get; private set; }
		public bool wasGrounded { get; private set; }
		public CollisionFlags collisionFlags { get; private set; } = CollisionFlags.None;

		public void Move(Vector3 motion)
		{
			float dt = Mathf.Max(Time.deltaTime, 0.00001f);
			velocity = motion / dt;
			wasGrounded = isGrounded;

			Vector3 before = transform.position;
			Vector3 target = before + motion;
			transform.position = target;
			UpdateGroundedState();
		}

		public bool SimpleMove(Vector3 speed)
		{
			float dt = Time.deltaTime;
			Vector3 motion = speed * dt;
			motion.y = -Time.deltaTime * 9.81f;
			if (isGrounded && motion.y < 0f)
			{
				motion.y = 0f;
			}
			Move(motion);
			return isGrounded;
		}

		private void UpdateGroundedState()
		{
			bool grounded = false;
			Node? node = gameObject?.godot;
			if (node is Godot.Node3D node3D && node.IsInsideTree())
			{
				Godot.World3D? world = node3D.GetWorld3D();
				if (world != null)
				{
					Godot.Vector3 origin = Transform.ToGodotPosition(transform.position + center + Vector3.up * (height * 0.5f));
					Godot.Vector3 destination = origin + new Godot.Vector3(0f, -(height * 0.5f + skinWidth + 0.1f), 0f);
					Godot.PhysicsRayQueryParameters3D query = Godot.PhysicsRayQueryParameters3D.Create(origin, destination);
					if (node is Godot.CollisionObject3D collisionObject)
					{
						query.Exclude = new Godot.Collections.Array<Godot.Rid> { collisionObject.GetRid() };
					}
					grounded = world.DirectSpaceState.IntersectRay(query).Count > 0;
				}
			}
			if (!grounded)
			{
				// Without physics geometry a controller is considered grounded while
				// standing still or moving along the ground plane.
				grounded = velocity.y <= 0.01f;
			}
			isGrounded = grounded;
		}
	}
}

namespace UnityEngine
{
	/// <summary>
	/// Renders a line strip. Redot has no direct LineRenderer equivalent, so
	/// this compatibility component keeps the authored points and exposes them
	/// to scripts through the standard Unity API.
	/// </summary>
	public class LineRenderer : Renderer
	{
		private readonly List<Vector3> _positions = new List<Vector3>();

		public bool useWorldSpace { get; set; } = true;
		public bool loop { get; set; }
		public int positionCount
		{
			get => _positions.Count;
			set
			{
				while (_positions.Count < value)
				{
					_positions.Add(Vector3.zero);
				}
				while (_positions.Count > value && _positions.Count > 0)
				{
					_positions.RemoveAt(_positions.Count - 1);
				}
			}
		}
		public float widthMultiplier { get; set; } = 1f;
		public float startWidth { get; set; } = 1f;
		public float endWidth { get; set; } = 1f;
		public float shadowBias { get; set; } = 0.5f;
		public Color startColor { get; set; } = Color.white;
		public Color endColor { get; set; } = Color.white;
		public int numCornerVertices { get; set; }
		public int numCapVertices { get; set; }
		public bool generateLightingData { get; set; }
		public int alignment { get; set; }
		public int textureMode { get; set; }
		public AnimationCurve? widthCurve { get; set; }
		public Gradient? colorGradient { get; set; }

		public void SetPosition(int index, Vector3 position)
		{
			while (_positions.Count <= index)
			{
				_positions.Add(Vector3.zero);
			}
			if (index >= 0)
			{
				_positions[index] = position;
			}
		}

		public Vector3 GetPosition(int index)
		{
			return index >= 0 && index < _positions.Count ? _positions[index] : Vector3.zero;
		}

		public void SetPositions(Vector3[] positions)
		{
			_positions.Clear();
			if (positions != null)
			{
				_positions.AddRange(positions);
			}
		}

		public int GetPositions(Vector3[] positions)
		{
			int count = Math.Min(positions.Length, _positions.Count);
			for (int i = 0; i < count; i++)
			{
				positions[i] = _positions[i];
			}
			return count;
		}

		public void Simplify(float tolerance) { }
		public void BakeMesh(Mesh mesh, bool useTransform = false) { }
	}

	public class TrailRenderer : LineRenderer
	{
		public float time { get; set; } = 5f;
		public float minVertexDistance { get; set; } = 0.1f;
		public bool autodestruct { get; set; }
		public bool emitting { get; set; } = true;
		public int numCornerVerticesTrail { get; set; }
		public void Clear() { positionCount = 0; }
	}

	public class LODGroup : ComponentBase
	{
		public struct LOD
		{
			public float screenRelativeTransitionHeight;
			public Renderer[] renderers;
			public bool fadeTransition;
			public float fadeTransitionWidth;

			public LOD(float screenRelativeTransitionHeight, Renderer[] renderers)
			{
				this.screenRelativeTransitionHeight = screenRelativeTransitionHeight;
				this.renderers = renderers;
				fadeTransition = false;
				fadeTransitionWidth = 0f;
			}
		}

		public enum FadeMode
		{
			Percentage = 0,
			Pixel = 1
		}

		private LOD[] _lods = Array.Empty<LOD>();

		public Vector3 localReferencePoint { get; set; }
		public float size { get; set; } = 1f;
		public FadeMode fadeMode { get; set; } = FadeMode.Percentage;
		public bool animateCrossFading { get; set; }
		public bool crossFadeAnimationAnimatePhysics { get; set; }
		public bool enabled
		{
			get => _enabled;
			set => _enabled = value;
		}
		private bool _enabled = true;

		public void SetLODs(LOD[] lods)
		{
			_lods = lods ?? Array.Empty<LOD>();
		}

		public LOD[] GetLODs()
		{
			return _lods;
		}

		public void RecalculateBounds() { }
		public bool ForceLOD(int index) => false;
		public int GetCurrentLOD() => _lods.Length > 0 ? 0 : -1;
	}

	public class Joint : ComponentBase
	{
		public Rigidbody? connectedBody { get; set; }
		public Vector3 anchor { get; set; }
		public Vector3 connectedAnchor { get; set; }
		public bool autoConfigureConnectedAnchor { get; set; } = true;
		public bool enableCollision { get; set; }
		public bool enablePreprocessing { get; set; } = true;
		public float breakForce { get; set; } = float.PositiveInfinity;
		public float breakTorque { get; set; } = float.PositiveInfinity;
		public float massScale { get; set; } = 1f;
		public float connectedMassScale { get; set; } = 1f;
		public Vector3 currentForce { get; set; }
		public Vector3 currentTorque { get; set; }
	}

	public class SpringJoint : Joint
	{
		public float spring { get; set; } = 10f;
		public float damper { get; set; } = 0.5f;
		public float minDistance { get; set; } = 0f;
		public float maxDistance { get; set; } = 1f;
		public float tolerance { get; set; } = 0.025f;
	}

	public class HingeJoint : Joint
	{
		public Vector3 axis { get; set; } = Vector3.right;
		public Vector3 secondaryAxis { get; set; } = Vector3.up;
		public bool useSpring { get; set; }
		public float spring { get; set; }
		public float damper { get; set; }
		public float targetPosition { get; set; }
		public bool useLimits { get; set; }
		public float minLimit { get; set; }
		public float maxLimit { get; set; }
		public float useMotor { get; set; }
	}

	public class FixedJoint : Joint
	{
	}

	public class CharacterJoint : Joint
	{
		public Vector3 axis { get; set; } = Vector3.right;
		public Vector3 swingAxis { get; set; } = Vector3.up;
		public float lowTwistLimit { get; set; }
		public float highTwistLimit { get; set; }
		public float swing1Limit { get; set; }
		public float swing2Limit { get; set; }
		public bool enableProjection { get; set; }
	}

	public class ConfigurableJoint : Joint
	{
		public Vector3 axis { get; set; } = Vector3.right;
		public Vector3 secondaryAxis { get; set; } = Vector3.up;
	}

	public class ControllerColliderHit
	{
		public CharacterController controller { get; set; } = null!;
		public Collider collider { get; set; } = null!;
		public Rigidbody? rigidbody => collider?.attachedRigidbody;
		public GameObject gameObject => collider?.gameObject!;
		public Transform transform => collider?.transform!;
		public Vector3 point { get; set; }
		public Vector3 normal { get; set; }
		public Vector3 moveDirection { get; set; }
		public float moveLength { get; set; }
	}
}

namespace UnityEngine
{
	public enum ParticleSystemSimulationSpace
	{
		Local = 0,
		World = 1,
		Custom = 2
	}

	public enum ParticleSystemScalingMode
	{
		Hierarchy = 0,
		Local = 1,
		Shape = 2
	}

	public enum ParticleSystemStopBehavior
	{
		StopEmittingAndClear = 0,
		StopEmitting = 1
	}

	public enum ParticleSystemStopAction
	{
		None = 0,
		Disable = 1,
		Destroy = 2,
		Callback = 3
	}

	public enum ParticleSystemCullingMode
	{
		Automatic = 0,
		PauseAndCatchup = 1,
		Pause = 2,
		AlwaysSimulate = 3
	}

	public enum ParticleSystemCurveMode
	{
		Constant = 0,
		Curve = 1,
		TwoCurves = 2,
		TwoConstants = 3
	}

	public enum ParticleSystemGradientMode
	{
		Color = 0,
		Gradient = 1,
		TwoColors = 2,
		TwoGradients = 3,
		RandomColor = 4
	}

	public enum ParticleSystemShapeType
	{
		Sphere = 0,
		SphereShell = 1,
		Hemisphere = 2,
		HemisphereShell = 3,
		Cone = 4,
		ConeShell = 5,
		ConeVolume = 6,
		ConeVolumeShell = 7,
		Circle = 8,
		CircleEdge = 9,
		SingleSidedEdge = 10,
		Mesh = 11,
		MeshRenderer = 12,
		SkinnedMeshRenderer = 13,
		Box = 14,
		MeshEdge = 15,
		BoxShell = 16,
		BoxEdge = 17,
		Donut = 18,
		Rectangle = 19,
		Sprite = 20,
		SpriteRenderer = 21
	}

	public enum ParticleSystemRenderMode
	{
		Billboard = 0,
		Stretch = 1,
		HorizontalBillboard = 2,
		VerticalBillboard = 3,
		Mesh = 4,
		None = 5
	}

	public enum ParticleSystemRenderSpace
	{
		View = 0,
		World = 1,
		Local = 2,
		Facing = 3,
		Velocity = 4
	}

	public enum ParticleSystemSortMode
	{
		None = 0,
		Distance = 1,
		OldestInFront = 2,
		YoungestInFront = 3
	}

	public enum ParticleSystemCustomData
	{
		Custom1 = 0,
		Custom2 = 1
	}

	public enum ParticleSystemEmitterVelocityMode
	{
		Transform = 0,
		Rigidbody = 1,
		Custom = 2
	}

	public enum ParticleSystemRingBufferMode
	{
		Disabled = 0,
		PauseUntilReplaced = 1,
		LoopUntilReplaced = 2
	}

	public class ParticleSystemRenderer : Renderer
	{
		public Vector3 pivot { get; set; }
		public ParticleSystemRenderMode renderMode { get; set; } = ParticleSystemRenderMode.Billboard;
		public ParticleSystemSortMode sortMode { get; set; } = ParticleSystemSortMode.None;
		public ParticleSystemRenderSpace alignment { get; set; } = ParticleSystemRenderSpace.View;
		public float sortingFudge { get; set; }
		public float minParticleSize { get; set; }
		public float maxParticleSize { get; set; }
		public float lengthScale { get; set; } = 2f;
		public float velocityScale { get; set; } = 0.1f;
		public float cameraVelocityScale { get; set; } = 0f;
		public float normalDirection { get; set; } = 1f;
		public bool enableGPUInstancing { get; set; }
		public Mesh? mesh { get; set; }
		public Material? trailMaterial { get; set; }
		public int sortingOrder { get; set; }
		public string sortingLayerName { get; set; } = "Default";
		public int maskInteraction { get; set; }
		public bool allowOcclusionWhenDynamic { get; set; } = true;
		public Vector3 localBoundsCenter { get; set; }
		public Vector3 localBoundsSize { get; set; } = Vector3.one;
	}

	public class ParticleSystem : ComponentBase
	{
		public struct MinMaxCurve
		{
			public float constant;
			public float constantMin;
			public float constantMax;
			public AnimationCurve? curve;
			public AnimationCurve? curveMin;
			public AnimationCurve? curveMax;
			public float curveMultiplier;
			public ParticleSystemCurveMode mode;

			public MinMaxCurve(float constant)
			{
				this.constant = constant;
				constantMin = constant;
				constantMax = constant;
				curve = null;
				curveMin = null;
				curveMax = null;
				curveMultiplier = 1f;
				mode = ParticleSystemCurveMode.Constant;
			}

			public MinMaxCurve(float min, float max)
			{
				constant = min;
				constantMin = min;
				constantMax = max;
				curve = null;
				curveMin = null;
				curveMax = null;
				curveMultiplier = 1f;
				mode = ParticleSystemCurveMode.TwoConstants;
			}

			public static implicit operator MinMaxCurve(float value) => new MinMaxCurve(value);
			public static implicit operator float(MinMaxCurve curve) => curve.mode == ParticleSystemCurveMode.TwoConstants ? curve.constantMax : curve.constant;

			public float Evaluate(float time, float lerpFactor = 0.5f)
			{
				if (mode == ParticleSystemCurveMode.TwoConstants)
				{
					return constantMin + (constantMax - constantMin) * lerpFactor;
				}
				if (mode == ParticleSystemCurveMode.Curve && curve != null)
				{
					return curve.Evaluate(time) * curveMultiplier;
				}
				return constant;
			}
		}

		public struct MinMaxGradient
		{
			public Color color;
			public Color colorMin;
			public Color colorMax;
			public Gradient? gradient;
			public ParticleSystemGradientMode mode;

			public MinMaxGradient(Color color)
			{
				this.color = color;
				colorMin = color;
				colorMax = color;
				gradient = null;
				mode = ParticleSystemGradientMode.Color;
			}

			public MinMaxGradient(Color min, Color max)
			{
				color = min;
				colorMin = min;
				colorMax = max;
				gradient = null;
				mode = ParticleSystemGradientMode.TwoColors;
			}

			public MinMaxGradient(Gradient gradient)
			{
				color = Color.white;
				colorMin = Color.white;
				colorMax = Color.white;
				this.gradient = gradient;
				mode = ParticleSystemGradientMode.Gradient;
			}

			public static implicit operator MinMaxGradient(Color value) => new MinMaxGradient(value);
			public static implicit operator MinMaxGradient(Gradient gradient) => new MinMaxGradient(gradient);
			public static implicit operator Color(MinMaxGradient gradient) => gradient.color;

			public Color Evaluate(float time, float lerpFactor = 0.5f)
			{
				if (mode == ParticleSystemGradientMode.TwoColors)
				{
					return new Color(
							colorMin.r + (colorMax.r - colorMin.r) * lerpFactor,
							colorMin.g + (colorMax.g - colorMin.g) * lerpFactor,
							colorMin.b + (colorMax.b - colorMin.b) * lerpFactor,
							colorMin.a + (colorMax.a - colorMin.a) * lerpFactor);
				}
				if (gradient != null)
				{
					return gradient.Evaluate(time);
				}
				return color;
			}
		}

		public struct EmitParams
		{
			public Vector3 position { get; set; }
			public Vector3 velocity { get; set; }
			public float startLifetime { get; set; }
			public float startSize { get; set; }
			public Color32 startColor { get; set; }
			public float rotation { get; set; }
			public float angularVelocity { get; set; }
			public Vector3 startSize3D { get; set; }
			public Vector3 rotation3D { get; set; }
			public Vector3 angularVelocity3D { get; set; }
			public bool applyShapeToPosition { get; set; }
			public Vector3 randomSeed { get; set; }
		}

		public struct Particle
		{
			public Vector3 position { get; set; }
			public Vector3 velocity { get; set; }
			public Vector3 animatedVelocity { get; set; }
			public Vector3 totalVelocity { get; set; }
			public float remainingLifetime { get; set; }
			public float startLifetime { get; set; }
			public Color32 startColor { get; set; }
			public float rotation { get; set; }
			public float angularVelocity { get; set; }
			public float startSize { get; set; }
			public Vector3 startSize3D { get; set; }
			public uint randomSeed { get; set; }
			public bool custom1 { get; set; }
			public bool custom2 { get; set; }
		}

		public class MainModule
		{
			public float duration { get; set; } = 5f;
			public bool loop { get; set; } = true;
			public bool prewarm { get; set; }
			public MinMaxCurve startDelay { get; set; } = new MinMaxCurve(0f);
			public MinMaxCurve startLifetime { get; set; } = new MinMaxCurve(5f);
			public MinMaxCurve startSpeed { get; set; } = new MinMaxCurve(5f);
			public MinMaxCurve startSize { get; set; } = new MinMaxCurve(1f);
			public bool startSize3D { get; set; }
			public MinMaxCurve startSizeX { get; set; } = new MinMaxCurve(1f);
			public MinMaxCurve startSizeY { get; set; } = new MinMaxCurve(1f);
			public MinMaxCurve startSizeZ { get; set; } = new MinMaxCurve(1f);
			public float startSizeXMultiplier { get; set; } = 1f;
			public float startSizeYMultiplier { get; set; } = 1f;
			public float startSizeZMultiplier { get; set; } = 1f;
			public MinMaxGradient startColor { get; set; } = new MinMaxGradient(Color.white);
			public MinMaxCurve gravityModifier { get; set; } = new MinMaxCurve(0f);
			public ParticleSystemSimulationSpace simulationSpace { get; set; } = ParticleSystemSimulationSpace.Local;
			public Transform? customSimulationSpace { get; set; }
			public float simulationSpeed { get; set; } = 1f;
			public bool useUnscaledTime { get; set; }
			public bool playOnAwake { get; set; } = true;
			public int maxParticles { get; set; } = 1000;
			public MinMaxCurve startRotation { get; set; } = new MinMaxCurve(0f);
			public bool startRotation3D { get; set; }
			public ParticleSystemScalingMode scalingMode { get; set; } = ParticleSystemScalingMode.Local;
			public bool flipRotation { get; set; }
			public ParticleSystemStopAction stopAction { get; set; } = ParticleSystemStopAction.None;
			public ParticleSystemCullingMode cullingMode { get; set; } = ParticleSystemCullingMode.Automatic;
			public ParticleSystemRingBufferMode ringBufferMode { get; set; } = ParticleSystemRingBufferMode.Disabled;
			public int ringBufferLoopRange { get; set; }
			public ParticleSystemEmitterVelocityMode emitterVelocityMode { get; set; } = ParticleSystemEmitterVelocityMode.Transform;
		}

		public class EmissionModule
		{
			public bool enabled { get; set; } = true;
			public MinMaxCurve rateOverTime { get; set; } = new MinMaxCurve(10f);
			public MinMaxCurve rateOverDistance { get; set; } = new MinMaxCurve(0f);
			public float rateOverTimeMultiplier
			{
				get => (float)rateOverTime;
				set => rateOverTime = new MinMaxCurve(value);
			}
			public float rateOverDistanceMultiplier
			{
				get => (float)rateOverDistance;
				set => rateOverDistance = new MinMaxCurve(value);
			}
			public int burstCount { get; set; }
			public void SetBurst(int index, Burst burst) { }
			public void SetBursts(Burst[] bursts) { burstCount = bursts?.Length ?? 0; }
			public int GetBursts(Burst[] bursts) => 0;
			public void SetBursts(Burst[] bursts, int size) { burstCount = size; }
			public void GetBursts(Burst[] bursts, int size) { }
			public void AddBursts(Burst[] bursts) { }
		}

		public struct Burst
		{
			public float time { get; set; }
			public MinMaxCurve count { get; set; }
			public int cycleCount { get; set; }
			public float repeatInterval { get; set; }
			public float probability { get; set; }
			public short minCount { get; set; }
			public short maxCount { get; set; }
		}

		public class ShapeModule
		{
			public bool enabled { get; set; } = true;
			public ParticleSystemShapeType shapeType { get; set; } = ParticleSystemShapeType.Sphere;
			public float angle { get; set; } = 25f;
			public float radius { get; set; } = 1f;
			public float radiusThickness { get; set; } = 1f;
			public Vector3 scale { get; set; } = Vector3.one;
			public Vector3 position { get; set; }
			public Vector3 rotation { get; set; }
			public Vector3 box { get; set; } = Vector3.one;
			public bool alignToDirection { get; set; }
			public bool randomDirectionAmount { get; set; }
			public float sphericalDirectionAmount { get; set; }
			public float arc { get; set; } = 360f;
			public float length { get; set; } = 5f;
			public float donutRadius { get; set; } = 0.2f;
			public Mesh? mesh { get; set; }
			public MeshRenderer? meshRenderer { get; set; }
			public SkinnedMeshRenderer? skinnedMeshRenderer { get; set; }
			public Sprite? sprite { get; set; }
			public SpriteRenderer? spriteRenderer { get; set; }
			public bool useMeshColors { get; set; } = true;
			public bool textureUVChannel { get; set; }
			public int meshShapeType { get; set; }
		}

		public class ColorOverLifetimeModule { public bool enabled { get; set; } public MinMaxGradient color { get; set; } = new MinMaxGradient(Color.white); }
		public class SizeOverLifetimeModule { public bool enabled { get; set; } public MinMaxCurve size { get; set; } = new MinMaxCurve(1f); public MinMaxCurve x { get; set; } = new MinMaxCurve(1f); public MinMaxCurve y { get; set; } = new MinMaxCurve(1f); public MinMaxCurve z { get; set; } = new MinMaxCurve(1f); public bool separateAxes { get; set; } }
		public class RotationOverLifetimeModule { public bool enabled { get; set; } public MinMaxCurve z { get; set; } = new MinMaxCurve(0f); }
		public class VelocityOverLifetimeModule { public bool enabled { get; set; } public MinMaxCurve x { get; set; } public MinMaxCurve y { get; set; } public MinMaxCurve z { get; set; } public MinMaxCurve speedModifier { get; set; } = new MinMaxCurve(1f); public ParticleSystemSimulationSpace space { get; set; } = ParticleSystemSimulationSpace.Local; public bool orbitalX { get; set; } public bool orbitalY { get; set; } public bool orbitalZ { get; set; } }
		public class LimitVelocityOverLifetimeModule { public bool enabled { get; set; } public MinMaxCurve limit { get; set; } = new MinMaxCurve(1f); }
		public class ForceOverLifetimeModule { public bool enabled { get; set; } public MinMaxCurve x { get; set; } public MinMaxCurve y { get; set; } public MinMaxCurve z { get; set; } public ParticleSystemSimulationSpace space { get; set; } }
		public class InheritVelocityModule { public bool enabled { get; set; } public MinMaxCurve curve { get; set; } }
		public class NoiseModule { public bool enabled { get; set; } public MinMaxCurve strength { get; set; } public float frequency { get; set; } = 0.5f; public float scrollSpeed { get; set; } public int octaveCount { get; set; } = 1; public int quality { get; set; } }
		public class CollisionModule { public bool enabled { get; set; } public int type { get; set; } public int mode { get; set; } public float bounce { get; set; } public float dampen { get; set; } }
		public class TriggerModule { public bool enabled { get; set; } }
		public class SubEmittersModule { public int enabled { get; set; } public int subEmittersCount => 0; public void AddSubEmitter(ParticleSystem subEmitter, int type, int properties, bool emitProbability) { } }
		public class TextureSheetAnimationModule { public bool enabled { get; set; } public int numTilesX { get; set; } = 1; public int numTilesY { get; set; } = 1; public int animation { get; set; } public int frameOverTimeMode { get; set; } public MinMaxCurve frameOverTime { get; set; } public MinMaxCurve startFrame { get; set; } public int cycleCount { get; set; } = 1; public int spriteCount { get; set; } public void SetSprite(int index, Sprite? sprite) { if (sprite != null && index >= spriteCount) { spriteCount = index + 1; } } }
		public class LightsModule { public bool enabled { get; set; } public float ratio { get; set; } }
		public class TrailModule { public bool enabled { get; set; } public float time { get; set; } = 0.5f; public float width { get; set; } = 1f; public MinMaxCurve widthCurve { get; set; } = new MinMaxCurve(1f); public float ratio { get; set; } = 1f; }
		public class CustomDataModule { public bool enabled { get; set; } public void SetColor(ParticleSystemCustomData stream, Color color) { } public void SetVector(ParticleSystemCustomData stream, Vector3 vector) { } }
		public class RotationBySpeedModule { public bool enabled { get; set; } }
		public class SizeBySpeedModule { public bool enabled { get; set; } }
		public class ColorBySpeedModule { public bool enabled { get; set; } }
		public class ExternalForcesModule { public bool enabled { get; set; } }
		public class LifetimeByEmitterSpeedModule { public bool enabled { get; set; } }

		private readonly MainModule _main = new MainModule();
		private readonly EmissionModule _emission = new EmissionModule();
		private readonly ShapeModule _shape = new ShapeModule();
		private readonly ColorOverLifetimeModule _colorOverLifetime = new ColorOverLifetimeModule();
		private readonly SizeOverLifetimeModule _sizeOverLifetime = new SizeOverLifetimeModule();
		private readonly RotationOverLifetimeModule _rotationOverLifetime = new RotationOverLifetimeModule();
		private readonly VelocityOverLifetimeModule _velocityOverLifetime = new VelocityOverLifetimeModule();
		private readonly LimitVelocityOverLifetimeModule _limitVelocityOverLifetime = new LimitVelocityOverLifetimeModule();
		private readonly ForceOverLifetimeModule _forceOverLifetime = new ForceOverLifetimeModule();
		private readonly InheritVelocityModule _inheritVelocity = new InheritVelocityModule();
		private readonly NoiseModule _noise = new NoiseModule();
		private readonly CollisionModule _collision = new CollisionModule();
		private readonly TriggerModule _trigger = new TriggerModule();
		private readonly SubEmittersModule _subEmitters = new SubEmittersModule();
		private readonly TextureSheetAnimationModule _textureSheetAnimation = new TextureSheetAnimationModule();
		private readonly LightsModule _lights = new LightsModule();
		private readonly TrailModule _trails = new TrailModule();
		private readonly CustomDataModule _customData = new CustomDataModule();
		private readonly RotationBySpeedModule _rotationBySpeed = new RotationBySpeedModule();
		private readonly SizeBySpeedModule _sizeBySpeed = new SizeBySpeedModule();
		private readonly ColorBySpeedModule _colorBySpeed = new ColorBySpeedModule();
		private readonly ExternalForcesModule _externalForces = new ExternalForcesModule();
		private readonly LifetimeByEmitterSpeedModule _lifetimeByEmitterSpeed = new LifetimeByEmitterSpeedModule();
		private readonly List<Particle> _particles = new List<Particle>();

		private bool _isPlaying = true;
		private bool _isEmitting = true;
		private bool _isPaused;
		private float _time;

		public bool loop { get => _main.loop; set => _main.loop = value; }
		public bool playOnAwake { get => _main.playOnAwake; set => _main.playOnAwake = value; }
		public float duration { get => _main.duration; set => _main.duration = value; }
		public MainModule main => _main;
		public EmissionModule emission => _emission;
		public ShapeModule shape => _shape;
		public ColorOverLifetimeModule colorOverLifetime => _colorOverLifetime;
		public SizeOverLifetimeModule sizeOverLifetime => _sizeOverLifetime;
		public RotationOverLifetimeModule rotationOverLifetime => _rotationOverLifetime;
		public VelocityOverLifetimeModule velocityOverLifetime => _velocityOverLifetime;
		public LimitVelocityOverLifetimeModule limitVelocityOverLifetime => _limitVelocityOverLifetime;
		public ForceOverLifetimeModule forceOverLifetime => _forceOverLifetime;
		public InheritVelocityModule inheritVelocity => _inheritVelocity;
		public NoiseModule noise => _noise;
		public CollisionModule collision => _collision;
		public TriggerModule trigger => _trigger;
		public SubEmittersModule subEmitters => _subEmitters;
		public TextureSheetAnimationModule textureSheetAnimation => _textureSheetAnimation;
		public LightsModule lights => _lights;
		public TrailModule trails => _trails;
		public CustomDataModule customData => _customData;
		public RotationBySpeedModule rotationBySpeed => _rotationBySpeed;
		public SizeBySpeedModule sizeBySpeed => _sizeBySpeed;
		public ColorBySpeedModule colorBySpeed => _colorBySpeed;
		public ExternalForcesModule externalForces => _externalForces;
		public LifetimeByEmitterSpeedModule lifetimeByEmitterSpeed => _lifetimeByEmitterSpeed;

		private Godot.CpuParticles3D? _godotParticles;

		public bool isPlaying => _isPlaying;
		public bool isEmitting => _isEmitting;
		public bool isStopped => !_isPlaying && !_isEmitting;
		public bool isPaused => _isPaused;
		public float time { get => _time; set => _time = value; }
		public int particleCount => _particles.Count;
		public uint randomSeed { get; set; }
		public bool useAutoRandomSeed { get; set; } = true;
		public bool isPlayingOrStopped => !_isPlaying;

		private Godot.CpuParticles3D? EnsureGodotParticles()
		{
			if (_godotParticles != null)
			{
				return _godotParticles;
			}
			Node? host = gameObject?.godot;
			if (host == null)
			{
				return null;
			}
			_godotParticles = new Godot.CpuParticles3D
			{
				Emitting = _isPlaying && _isEmitting,
				OneShot = !_main.loop,
				Lifetime = Math.Max(0.01, (float)_main.startLifetime),
				Amount = Math.Min(4096, Math.Max(1, _main.maxParticles)),
				LocalCoords = _main.simulationSpace == ParticleSystemSimulationSpace.Local
			};
			host.CallDeferred(Node.MethodName.AddChild, _godotParticles);
			return _godotParticles;
		}

		private void SyncGodotParticles()
		{
			if (_godotParticles == null)
			{
				return;
			}
			_godotParticles.Emitting = _isPlaying && _isEmitting && !_isPaused;
			_godotParticles.OneShot = !_main.loop;
			_godotParticles.Lifetime = Math.Max(0.01, (float)_main.startLifetime);
			_godotParticles.Amount = Math.Min(4096, Math.Max(1, _main.maxParticles));
			_godotParticles.LocalCoords = _main.simulationSpace == ParticleSystemSimulationSpace.Local;
		}

		public void Play(bool withChildren = true)
		{
			_isPlaying = true;
			_isEmitting = true;
			_isPaused = false;
			_time = 0f;
			EnsureGodotParticles();
			SyncGodotParticles();
		}

		public void Stop(bool withChildren = true, ParticleSystemStopBehavior stopBehavior = ParticleSystemStopBehavior.StopEmittingAndClear)
		{
			_isPlaying = false;
			_isEmitting = false;
			_isPaused = false;
			if (stopBehavior == ParticleSystemStopBehavior.StopEmittingAndClear)
			{
				_particles.Clear();
				_time = 0f;
			}
			SyncGodotParticles();
		}

		public void Pause(bool withChildren = true)
		{
			_isPaused = true;
			SyncGodotParticles();
		}

		public void Clear(bool withChildren = true)
		{
			_particles.Clear();
			_time = 0f;
		}

		public void Simulate(float t, bool withChildren = true, bool restart = true, bool fixedTimeStep = true)
		{
			if (restart)
			{
				_time = 0f;
			}
			_time += t;
		}

		public void Emit(int count)
		{
			for (int i = 0; i < count; i++)
			{
				_particles.Add(default);
			}
		}

		public void Emit(EmitParams emitParams, int count)
		{
			for (int i = 0; i < count; i++)
			{
				Particle particle = default;
				particle.position = emitParams.position;
				particle.velocity = emitParams.velocity;
				particle.startLifetime = emitParams.startLifetime;
				particle.startSize = emitParams.startSize;
				particle.startColor = emitParams.startColor;
				_particles.Add(particle);
			}
		}

		public int GetParticles(Particle[] particles) => GetParticles(particles, particles?.Length ?? 0);
		public int GetParticles(Particle[] particles, int size)
		{
			if (particles == null)
			{
				return 0;
			}
			int count = Math.Min(size, Math.Min(particles.Length, _particles.Count));
			for (int i = 0; i < count; i++)
			{
				particles[i] = _particles[i];
			}
			return count;
		}
		public int GetParticles(List<Particle> particles)
		{
			if (particles == null)
			{
				return 0;
			}
			particles.Clear();
			particles.AddRange(_particles);
			return _particles.Count;
		}
		public void SetParticles(Particle[] particles, int size)
		{
			_particles.Clear();
			if (particles != null)
			{
				for (int i = 0; i < size && i < particles.Length; i++)
				{
					_particles.Add(particles[i]);
				}
			}
		}
		public void SetParticles(Particle[] particles) => SetParticles(particles, particles?.Length ?? 0);
		public bool IsAlive(bool withChildren = true) => _isPlaying && (_particles.Count > 0 || _isEmitting);
		public int GetCustomParticleData(List<Vector4> customData, ParticleSystemCustomData streamIndex) => 0;
		public void SetCustomParticleData(List<Vector4> customData, ParticleSystemCustomData streamIndex) { }
	}
}

namespace UnityEngine
{
	public enum ReflectionProbeMode
	{
		Baked = 0,
		Realtime = 1,
		Custom = 2
	}

	public enum ReflectionProbeRefreshMode
	{
		OnAwake = 0,
		EveryFrame = 1,
		ViaScripting = 2
	}

	public enum ReflectionProbeTimeSlicingMode
	{
		AllFacesAtOnce = 0,
		IndividualFaces = 1,
		NoTimeSlicing = 2
	}

	public enum ReflectionProbeBlendInfo
	{
		None = 0
	}

	public class ReflectionProbe : ComponentBase
	{
		public Vector3 center { get; set; } = Vector3.zero;
		public Vector3 size { get; set; } = Vector3.one;
		public float intensity { get; set; } = 1f;
		public float importance { get; set; } = 1f;
		public float blendDistance { get; set; } = 1f;
		public float nearClipPlane { get; set; } = 0.3f;
		public float farClipPlane { get; set; } = 1000f;
		public int resolution { get; set; } = 128;
		public int cullingMask { get; set; } = -1;
		public int importanceInt { get; set; } = 1;
		public bool boxProjection { get; set; }
		public bool hdr { get; set; } = true;
		public Color backgroundColor { get; set; } = Color.black;
		public ReflectionProbeMode mode { get; set; } = ReflectionProbeMode.Baked;
		public ReflectionProbeRefreshMode refreshMode { get; set; } = ReflectionProbeRefreshMode.OnAwake;
		public ReflectionProbeTimeSlicingMode timeSlicingMode { get; set; } = ReflectionProbeTimeSlicingMode.AllFacesAtOnce;
		public int RenderProbe() => 0;
		public void SetTexture(Texture? texture) { }
	}
}

namespace UnityEngine
{
	/// <summary>
	/// Renders a skinned mesh. The compatibility layer stores the Unity skinning
	/// state and mirrors the shared mesh/material onto the wrapped node's
	/// MeshInstance3D when one exists.
	/// </summary>
	public class SkinnedMeshRenderer : Renderer
	{
		private Transform[] _bones = Array.Empty<Transform>();
		private Transform? _rootBone;
		private Mesh? _sharedMesh;
		private readonly Dictionary<int, float> _blendShapeWeights = new Dictionary<int, float>();

		public Transform[] bones
		{
			get => _bones;
			set => _bones = value ?? Array.Empty<Transform>();
		}

		public Transform? rootBone
		{
			get => _rootBone;
			set => _rootBone = value;
		}

		public Mesh? sharedMesh
		{
			get => _sharedMesh;
			set => _sharedMesh = value;
		}

		public Mesh? mesh
		{
			get => _sharedMesh;
			set => _sharedMesh = value;
		}

		public bool updateWhenOffscreen { get; set; }
		public bool forceMatrixRecalculationPerRender { get; set; }
		public bool skinnedMotionVectors { get; set; } = true;
		public float quality { get; set; } = 1f;
		public Bounds localBounds { get; set; } = new Bounds(Vector3.zero, Vector3.one);

		public float GetBlendShapeWeight(int index)
		{
			return _blendShapeWeights.TryGetValue(index, out float weight) ? weight : 0f;
		}

		public void SetBlendShapeWeight(int index, float value)
		{
			_blendShapeWeights[index] = value;
			if (gameObject?.godot is Godot.MeshInstance3D meshInstance && _sharedMesh != null)
			{
				Godot.Mesh godotMesh = _sharedMesh.GetGodotMesh();
				if (godotMesh is Godot.ArrayMesh arrayMesh)
				{
					int blendShapeCount = arrayMesh.GetBlendShapeCount();
					if (index >= 0 && index < blendShapeCount)
					{
						meshInstance.SetBlendShapeValue(index, value / 100f);
					}
				}
			}
		}

		public void BakeMesh(Mesh mesh, bool useScale = false)
		{
			if (mesh != null && _sharedMesh != null)
			{
				mesh.CopyFrom(_sharedMesh);
			}
		}

		public void BakeMesh(Mesh mesh, bool useScale, bool bakeAnimations)
		{
			BakeMesh(mesh, useScale);
		}
	}
}

namespace UnityEngine
{
	public class TerrainLayer : Object
	{
		public Texture2D? diffuseTexture { get; set; }
		public Texture2D? normalMapTexture { get; set; }
		public Texture2D? maskMap { get; set; }
		public Vector2 tileSize { get; set; } = new Vector2(10f, 10f);
		public Vector2 tileOffset { get; set; }
		public Color diffuseRemapMin { get; set; } = Color.white;
		public Color diffuseRemapMax { get; set; } = Color.white;
		public Color specularRemapMin { get; set; } = Color.white;
		public Color specularRemapMax { get; set; } = Color.white;
		public float smoothness { get; set; } = 0.5f;
		public float metallic { get; set; }
		public float normalScale { get; set; } = 1f;
	}

	public struct TreePrototype
	{
		public GameObject? prefab { get; set; }
		public float bendFactor { get; set; }
		public float navMeshLod { get; set; }
		public int prototypeIndex { get; set; }
	}

	public struct TreeInstance
	{
		public Vector3 position { get; set; }
		public float widthScale { get; set; }
		public float heightScale { get; set; }
		public Color color { get; set; }
		public Color lightmapColor { get; set; }
		public float rotation { get; set; }
		public int prototypeIndex { get; set; }
	}

	public class DetailPrototype
	{
		public GameObject? prototype { get; set; }
		public Texture2D? prototypeTexture { get; set; }
		public float minWidth { get; set; } = 1f;
		public float maxWidth { get; set; } = 2f;
		public float minHeight { get; set; } = 1f;
		public float maxHeight { get; set; } = 2f;
		public float noiseSpread { get; set; } = 0.1f;
		public Color healthyColor { get; set; } = Color.white;
		public Color dryColor { get; set; } = Color.white;
		public int renderMode { get; set; }
		public bool usePrototypeMesh { get; set; }
	}

	public class TerrainData : Object
	{
		private Vector3 _size = new Vector3(1000f, 600f, 1000f);
		private int _heightmapResolution = 513;
		private int _alphamapResolution = 512;
		private float[,]? _heights;
		private float[,,]? _alphamaps;
		private TerrainLayer[] _terrainLayers = Array.Empty<TerrainLayer>();
		private TreePrototype[] _treePrototypes = Array.Empty<TreePrototype>();
		private TreeInstance[] _treeInstances = Array.Empty<TreeInstance>();
		private DetailPrototype[] _detailPrototypes = Array.Empty<DetailPrototype>();

		public Vector3 size
		{
			get => _size;
			set => _size = value;
		}

		public int heightmapResolution
		{
			get => _heightmapResolution;
			set
			{
				_heightmapResolution = Mathf.Max(2, value);
				_heights = null;
			}
		}

		public int heightmapWidth => _heightmapResolution;
		public int heightmapHeight => _heightmapResolution;

		public int alphamapWidth => _alphamapResolution;
		public int alphamapHeight => _alphamapResolution;
		public int alphamapLayers => Mathf.Max(1, _terrainLayers.Length);

		public TerrainLayer[] terrainLayers
		{
			get => _terrainLayers;
			set => _terrainLayers = value ?? Array.Empty<TerrainLayer>();
		}

		public TreePrototype[] treePrototypes
		{
			get => _treePrototypes;
			set => _treePrototypes = value ?? Array.Empty<TreePrototype>();
		}

		public TreeInstance[] treeInstances
		{
			get => _treeInstances;
			set => _treeInstances = value ?? Array.Empty<TreeInstance>();
		}

		public DetailPrototype[] detailPrototypes
		{
			get => _detailPrototypes;
			set => _detailPrototypes = value ?? Array.Empty<DetailPrototype>();
		}

		public int treeInstanceCount => _treeInstances.Length;
		public int detailWidth => _alphamapResolution;
		public int detailHeight => _alphamapResolution;

		private float[,] EnsureHeights()
		{
			if (_heights == null || _heights.GetLength(0) != _heightmapResolution || _heights.GetLength(1) != _heightmapResolution)
			{
				_heights = new float[_heightmapResolution, _heightmapResolution];
			}
			return _heights;
		}

		private float[,,] EnsureAlphamaps()
		{
			int layers = Mathf.Max(1, _terrainLayers.Length);
			if (_alphamaps == null || _alphamaps.GetLength(0) != _alphamapResolution || _alphamaps.GetLength(1) != _alphamapResolution || _alphamaps.GetLength(2) != layers)
			{
				_alphamaps = new float[_alphamapResolution, _alphamapResolution, layers];
				for (int y = 0; y < _alphamapResolution; y++)
				{
					for (int x = 0; x < _alphamapResolution; x++)
					{
						_alphamaps[y, x, 0] = 1f;
					}
				}
			}
			return _alphamaps;
		}

		public float GetHeight(int x, int y)
		{
			float[,] heights = EnsureHeights();
			x = Mathf.Clamp(x, 0, _heightmapResolution - 1);
			y = Mathf.Clamp(y, 0, _heightmapResolution - 1);
			return heights[y, x] * _size.y;
		}

		public float GetInterpolatedHeight(float x, float y)
		{
			float[,] heights = EnsureHeights();
			x = Mathf.Clamp01(x) * (_heightmapResolution - 1);
			y = Mathf.Clamp01(y) * (_heightmapResolution - 1);
			int x0 = Mathf.FloorToInt(x);
			int y0 = Mathf.FloorToInt(y);
			int x1 = Mathf.Min(x0 + 1, _heightmapResolution - 1);
			int y1 = Mathf.Min(y0 + 1, _heightmapResolution - 1);
			float tx = x - x0;
			float ty = y - y0;
			float h00 = heights[y0, x0];
			float h10 = heights[y0, x1];
			float h01 = heights[y1, x0];
			float h11 = heights[y1, x1];
			float h0 = h00 + (h10 - h00) * tx;
			float h1 = h01 + (h11 - h01) * tx;
			return (h0 + (h1 - h0) * ty) * _size.y;
		}

		public Vector3 GetInterpolatedNormal(float x, float y)
		{
			float[,] heights = EnsureHeights();
			x = Mathf.Clamp01(x);
			y = Mathf.Clamp01(y);
			int ix = Mathf.Clamp(Mathf.RoundToInt(x * (_heightmapResolution - 1)), 1, _heightmapResolution - 2);
			int iy = Mathf.Clamp(Mathf.RoundToInt(y * (_heightmapResolution - 1)), 1, _heightmapResolution - 2);
			float stepX = _size.x / Mathf.Max(1, _heightmapResolution - 1);
			float stepZ = _size.z / Mathf.Max(1, _heightmapResolution - 1);
			float dx = (heights[iy, ix + 1] - heights[iy, ix - 1]) * _size.y / (2f * stepX);
			float dz = (heights[iy + 1, ix] - heights[iy - 1, ix]) * _size.y / (2f * stepZ);
			return new Vector3(-dx, 1f, -dz).normalized;
		}

		public float[,] GetHeights(int xBase, int yBase, int width, int height)
		{
			float[,] source = EnsureHeights();
			float[,] result = new float[height, width];
			for (int y = 0; y < height; y++)
			{
				for (int x = 0; x < width; x++)
				{
					int sx = Mathf.Clamp(xBase + x, 0, _heightmapResolution - 1);
					int sy = Mathf.Clamp(yBase + y, 0, _heightmapResolution - 1);
					result[y, x] = source[sy, sx];
				}
			}
			return result;
		}

		public void SetHeights(int xBase, int yBase, float[,] heights)
		{
			if (heights == null)
			{
				return;
			}
			float[,] destination = EnsureHeights();
			int height = heights.GetLength(0);
			int width = heights.GetLength(1);
			for (int y = 0; y < height; y++)
			{
				for (int x = 0; x < width; x++)
				{
					int dx = xBase + x;
					int dy = yBase + y;
					if (dx >= 0 && dx < _heightmapResolution && dy >= 0 && dy < _heightmapResolution)
					{
						destination[dy, dx] = Mathf.Clamp01(heights[y, x]);
					}
				}
			}
		}

		public float[,,] GetAlphamaps(int x, int y, int width, int height)
		{
			float[,,] source = EnsureAlphamaps();
			int layers = source.GetLength(2);
			float[,,] result = new float[height, width, layers];
			for (int ly = 0; ly < height; ly++)
			{
				for (int lx = 0; lx < width; lx++)
				{
					for (int l = 0; l < layers; l++)
					{
						int sx = Mathf.Clamp(x + lx, 0, _alphamapResolution - 1);
						int sy = Mathf.Clamp(y + ly, 0, _alphamapResolution - 1);
						result[ly, lx, l] = source[sy, sx, l];
					}
				}
			}
			return result;
		}

		public void SetAlphamaps(int x, int y, float[,,] maps)
		{
			if (maps == null)
			{
				return;
			}
			float[,,] destination = EnsureAlphamaps();
			int height = maps.GetLength(0);
			int width = maps.GetLength(1);
			int layers = Mathf.Min(maps.GetLength(2), destination.GetLength(2));
			for (int ly = 0; ly < height; ly++)
			{
				for (int lx = 0; lx < width; lx++)
				{
					for (int l = 0; l < layers; l++)
					{
						int dx = x + lx;
						int dy = y + ly;
						if (dx >= 0 && dx < _alphamapResolution && dy >= 0 && dy < _alphamapResolution)
						{
							destination[dy, dx, l] = maps[ly, lx, l];
						}
					}
				}
			}
		}

		public int[,] GetDetailLayer(int xBase, int yBase, int width, int height, int layer)
		{
			return new int[height, width];
		}

		public void SetDetailLayer(int xBase, int yBase, int layer, int[,] details) { }
		public float GetSteepness(float x, float y) => 0f;
		public Vector3 GetInterpolatedNormal(float x, float y, bool unused) => GetInterpolatedNormal(x, y);
	}

	public class TerrainCollider : Collider
	{
		public TerrainData? terrainData { get; set; }
	}

	public class Terrain : ComponentBase
	{
		private static readonly List<Terrain> _allTerrains = new List<Terrain>();

		private TerrainData _terrainData = new TerrainData();

		public TerrainData terrainData
		{
			get => _terrainData;
			set => _terrainData = value ?? new TerrainData();
		}

		public static Terrain? activeTerrain => _allTerrains.Count > 0 ? _allTerrains[0] : null;
		public static Terrain[] activeTerrains => _allTerrains.ToArray();

		public float basemapDistance { get; set; } = 1000f;
		public float heightmapPixelError { get; set; } = 5f;
		public int heightmapMaximumLOD { get; set; }
		public bool drawInstanced { get; set; }
		public bool drawHeightmap { get; set; } = true;
		public bool allowAutoConnect { get; set; } = true;
		public float treeDistance { get; set; } = 5000f;
		public float treeBillboardDistance { get; set; } = 250f;
		public float treeCrossFadeLength { get; set; } = 50f;
		public int treeMaximumFullLODCount { get; set; } = 50;
		public float detailObjectDistance { get; set; } = 80f;
		public float detailObjectDensity { get; set; } = 1f;
		public float collectDetailPatches { get; set; }
		public int preserveTreePrototypeLayers { get; set; }
		public Terrain? leftNeighbor { get; set; }
		public Terrain? rightNeighbor { get; set; }
		public Terrain? topNeighbor { get; set; }
		public Terrain? bottomNeighbor { get; set; }

		public override void Init()
		{
			if (!_allTerrains.Contains(this))
			{
				_allTerrains.Add(this);
			}
		}

		public void OnDestroy()
		{
			_allTerrains.Remove(this);
		}

		public float SampleHeight(Vector3 worldPosition)
		{
			Vector3 position = transform.position;
			Vector3 size = terrainData.size;
			float u = size.x > 0f ? (worldPosition.x - position.x) / size.x : 0f;
			float v = size.z > 0f ? (worldPosition.z - position.z) / size.z : 0f;
			return terrainData.GetInterpolatedHeight(u, v) + position.y;
		}

		public void SampleHeight(Vector3 worldPosition, out float height, out Vector3 normal)
		{
			height = SampleHeight(worldPosition);
			Vector3 position = transform.position;
			Vector3 size = terrainData.size;
			float u = size.x > 0f ? (worldPosition.x - position.x) / size.x : 0f;
			float v = size.z > 0f ? (worldPosition.z - position.z) / size.z : 0f;
			normal = terrainData.GetInterpolatedNormal(u, v);
		}

		public Vector3 GetPosition()
		{
			return transform.position;
		}

		public static GameObject CreateTerrainGameObject(TerrainData assignTerrain)
		{
			GameObject gameObject = new GameObject("Terrain");
			Terrain terrain = gameObject.AddComponent<Terrain>();
			terrain.terrainData = assignTerrain ?? new TerrainData();
			TerrainCollider collider = gameObject.AddComponent<TerrainCollider>();
			collider.terrainData = terrain.terrainData;
			return gameObject;
		}

		public void Flush() { }
	}
}

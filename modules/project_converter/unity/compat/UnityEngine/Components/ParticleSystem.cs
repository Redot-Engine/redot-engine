using System;
using System.Collections.Generic;
using Godot;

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

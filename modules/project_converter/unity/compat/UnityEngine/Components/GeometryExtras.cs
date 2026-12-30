using System;
using System.Collections.Generic;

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

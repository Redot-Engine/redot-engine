using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Physics body wrapper around the Godot <see cref="RigidBody3D"/> created
	/// by the Unity importer for GameObjects with a Rigidbody component.
	/// </summary>
	public class Rigidbody : ComponentBase
	{
		private Vector3 _velocity = Vector3.zero;
		private Vector3 _angularVelocity = Vector3.zero;
		private float _mass = 1f;
		private float _drag = 0f;
		private float _angularDrag = 0.05f;
		private bool _useGravity = true;
		private bool _isKinematic = false;

		private RigidBody3D? GodotBody => gameObject?.godot as RigidBody3D;

		public Vector3 velocity
		{
			get => GodotBody != null ? Transform.FromGodotDirection(GodotBody.LinearVelocity) : _velocity;
			set
			{
				_velocity = value;
				if (GodotBody != null)
				{
					GodotBody.LinearVelocity = Transform.ToGodotDirection(value);
				}
			}
		}

		public Vector3 linearVelocity
		{
			get => velocity;
			set => velocity = value;
		}

		public float linearDamping
		{
			get => drag;
			set => drag = value;
		}

		public float angularDamping
		{
			get => angularDrag;
			set => angularDrag = value;
		}

		public Vector3 angularVelocity
		{
			get => GodotBody != null ? new Vector3(GodotBody.AngularVelocity.X, GodotBody.AngularVelocity.Y, GodotBody.AngularVelocity.Z) : _angularVelocity;
			set
			{
				_angularVelocity = value;
				if (GodotBody != null)
				{
					GodotBody.AngularVelocity = value;
				}
			}
		}

		public float mass
		{
			get => GodotBody != null ? GodotBody.Mass : _mass;
			set
			{
				_mass = value;
				if (GodotBody != null)
				{
					GodotBody.Mass = value;
				}
			}
		}

		public float drag
		{
			get => GodotBody != null ? GodotBody.LinearDamp : _drag;
			set
			{
				_drag = value;
				if (GodotBody != null)
				{
					GodotBody.LinearDamp = value;
				}
			}
		}

		public float angularDrag
		{
			get => GodotBody != null ? GodotBody.AngularDamp : _angularDrag;
			set
			{
				_angularDrag = value;
				if (GodotBody != null)
				{
					GodotBody.AngularDamp = value;
				}
			}
		}

		public bool useGravity
		{
			get => _useGravity;
			set
			{
				_useGravity = value;
				if (GodotBody != null)
				{
					GodotBody.GravityScale = value ? 1f : 0f;
				}
			}
		}

		public bool isKinematic
		{
			get => _isKinematic;
			set
			{
				_isKinematic = value;
				if (GodotBody != null)
				{
					GodotBody.Freeze = value;
				}
			}
		}

		public RigidbodyConstraints constraints { get; set; } = RigidbodyConstraints.None;
		public CollisionDetectionMode collisionDetectionMode { get; set; } = CollisionDetectionMode.Discrete;
		public RigidbodyInterpolation interpolation { get; set; } = RigidbodyInterpolation.None;
		public bool freezeRotation { get; set; }
		public bool freezePosition { get; set; }
		public Vector3 centerOfMass { get; set; } = Vector3.zero;
		public Vector3 worldCenterOfMass => transform.position;
		public bool detectCollisions { get; set; } = true;
		public float maxDepenetrationVelocity { get; set; } = 10f;
		public float sleepThreshold { get; set; } = 0.005f;

		public Vector3 position
		{
			get => transform.position;
			set => transform.position = value;
		}

		public Quaternion rotation
		{
			get => transform.rotation;
			set => transform.rotation = value;
		}

		public override void Init()
		{
			if (GodotBody != null)
			{
				GodotBody.Mass = _mass;
				GodotBody.LinearDamp = _drag;
				GodotBody.AngularDamp = _angularDrag;
				GodotBody.GravityScale = _useGravity ? 1f : 0f;
				GodotBody.Freeze = _isKinematic;
			}
		}

		private Vector3 ForceScale(ForceMode mode)
		{
			switch (mode)
			{
				case ForceMode.Acceleration:
				case ForceMode.VelocityChange:
					return Vector3.one;
				case ForceMode.Impulse:
					return Vector3.one * (1f / Mathf.Max(mass, 0.0001f));
				default:
					return Vector3.one * Time.deltaTime;
			}
		}

		public void AddForce(Vector3 force, ForceMode mode = ForceMode.Force)
		{
			velocity = velocity + force * ForceScale(mode) * (1f / Mathf.Max(mass, 0.0001f));
		}

		public void AddRelativeForce(Vector3 force, ForceMode mode = ForceMode.Force)
		{
			AddForce(rotation * force, mode);
		}

		public void AddRelativeForce(float x, float y, float z, ForceMode mode = ForceMode.Force)
		{
			AddRelativeForce(new Vector3(x, y, z), mode);
		}

		public void AddForce(float x, float y, float z, ForceMode mode = ForceMode.Force)
		{
			AddForce(new Vector3(x, y, z), mode);
		}

		public void AddForceAtPosition(Vector3 force, Vector3 position, ForceMode mode = ForceMode.Force)
		{
			AddForce(force, mode);
			AddTorque(Vector3.Cross(position - worldCenterOfMass, force), mode);
		}

		public void AddTorque(float x, float y, float z, ForceMode mode = ForceMode.Force)
		{
			AddTorque(new Vector3(x, y, z), mode);
		}

		public void AddTorque(Vector3 torque, ForceMode mode = ForceMode.Force)
		{
			angularVelocity = angularVelocity + torque * ForceScale(mode);
		}

		public void AddRelativeTorque(Vector3 torque, ForceMode mode = ForceMode.Force)
		{
			AddTorque(rotation * torque, mode);
		}

		public void AddExplosionForce(float explosionForce, Vector3 explosionPosition, float explosionRadius)
		{
			Vector3 delta = position - explosionPosition;
			float distance = delta.magnitude;
			if (distance >= explosionRadius || distance < 0.0001f)
			{
				return;
			}
			float falloff = 1f - distance / explosionRadius;
			AddForce(delta.normalized * explosionForce * falloff, ForceMode.Impulse);
		}

		public void AddExplosionForce(float explosionForce, Vector3 explosionPosition, float explosionRadius, float upwardsModifier, ForceMode mode = ForceMode.Force)
		{
			Vector3 delta = position - explosionPosition;
			delta.y += upwardsModifier;
			float distance = delta.magnitude;
			if (distance < 0.0001f)
			{
				return;
			}
			AddForce(delta.normalized * explosionForce * (1f - Mathf.Clamp01(distance / explosionRadius)), mode);
		}

		public void MovePosition(Vector3 position)
		{
			this.position = position;
			if (GodotBody != null)
			{
				GodotBody.LinearVelocity = Transform.ToGodotDirection((position - transform.position) / Mathf.Max(Time.fixedDeltaTime, 0.0001f));
			}
		}

		public void MoveRotation(Quaternion rotation)
		{
			this.rotation = rotation;
		}

		public void Sleep() { }
		public void WakeUp() { }
		public bool IsSleeping() => GodotBody != null && GodotBody.Sleeping;
	}
}

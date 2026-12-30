using Godot;

namespace UnityEngine
{
	/// <summary>
	/// 2D physics body. Wraps a Godot RigidBody2D when the importer created one
	/// and otherwise keeps a lightweight velocity-based simulation state so
	/// scripts that use Rigidbody2D compile and run without throwing.
	/// </summary>
	public class Rigidbody2D : ComponentBase
	{
		private Vector2 _velocity = Vector2.zero;
		private float _angularVelocity = 0f;
		private float _mass = 1f;
		private float _gravityScale = 1f;
		private bool _isKinematic = false;
		private bool _simulated = true;

		private Godot.RigidBody2D? GodotBody => gameObject?.godot.GetNodeOrNull<Godot.RigidBody2D>("Rigidbody2D");

		public Vector2 velocity
		{
			get => GodotBody != null ? new Vector2(GodotBody.LinearVelocity.X, GodotBody.LinearVelocity.Y) : _velocity;
			set
			{
				_velocity = value;
				if (GodotBody != null)
				{
					GodotBody.LinearVelocity = new Godot.Vector2(value.x, value.y);
				}
			}
		}

		// Unity 6 renamed velocity to linearVelocity.
		public Vector2 linearVelocity
		{
			get => velocity;
			set => velocity = value;
		}

		public float angularVelocity
		{
			get => GodotBody != null ? GodotBody.AngularVelocity : _angularVelocity;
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

		public float gravityScale
		{
			get => GodotBody != null ? GodotBody.GravityScale : _gravityScale;
			set
			{
				_gravityScale = value;
				if (GodotBody != null)
				{
					GodotBody.GravityScale = value;
				}
			}
		}

		public float drag { get; set; } = 0f;
		public float linearDamping
		{
			get => drag;
			set => drag = value;
		}
		public float angularDrag { get; set; } = 0.05f;
		public float angularDamping
		{
			get => angularDrag;
			set => angularDrag = value;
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

		public bool simulated
		{
			get => _simulated;
			set
			{
				_simulated = value;
				if (GodotBody != null)
				{
					GodotBody.Freeze = !value;
				}
			}
		}

		public RigidbodyType2D bodyType { get; set; } = RigidbodyType2D.Dynamic;
		public RigidbodyConstraints2D constraints { get; set; } = RigidbodyConstraints2D.None;
		public RigidbodyInterpolation2D interpolation { get; set; } = RigidbodyInterpolation2D.None;
		public RigidbodySleepMode2D sleepMode { get; set; } = RigidbodySleepMode2D.StartAwake;
		public CollisionDetectionMode2D collisionDetectionMode { get; set; } = CollisionDetectionMode2D.Discrete;
		public bool freezeRotation { get; set; } = false;
		public bool freezePositionX { get; set; } = false;
		public bool freezePositionY { get; set; } = false;
		public bool useAutoMass { get; set; } = false;
		public float linearDamping2D { get => drag; set => drag = value; }
		public PhysicsMaterial2D? sharedMaterial { get; set; }

		public Vector2 position
		{
			get => new Vector2(transform.position.x, transform.position.y);
			set => transform.position = new Vector3(value.x, value.y, transform.position.z);
		}

		public float rotation
		{
			get => transform.eulerAngles.z;
			set => transform.rotation = Quaternion.Euler(0f, 0f, value);
		}

		public Vector2 worldCenterOfMass => position;
		public Vector2 centerOfMass { get; set; } = Vector2.zero;

		private Vector2 ForceScale(ForceMode2D mode)
		{
			return mode == ForceMode2D.Impulse
				? Vector2.one * (1f / Mathf.Max(mass, 0.0001f))
				: Vector2.one * (Time.fixedDeltaTime / Mathf.Max(mass, 0.0001f));
		}

		public void AddForce(Vector2 force, ForceMode2D mode = ForceMode2D.Force)
		{
			velocity = velocity + force * ForceScale(mode);
		}

		public void AddForce(float x, float y, ForceMode2D mode = ForceMode2D.Force)
		{
			AddForce(new Vector2(x, y), mode);
		}

		public void AddRelativeForce(Vector2 force, ForceMode2D mode = ForceMode2D.Force)
		{
			AddForce(rotation * force, mode);
		}

		public void AddForceAtPosition(Vector2 force, Vector2 position, ForceMode2D mode = ForceMode2D.Force)
		{
			Vector2 offset = position - this.position;
			angularVelocity += (offset.x * force.y - offset.y * force.x) * ForceScale(mode).x;
			AddForce(force, mode);
		}

		public void AddTorque(float torque, ForceMode2D mode = ForceMode2D.Force)
		{
			angularVelocity += torque * (mode == ForceMode2D.Impulse ? 1f : Time.fixedDeltaTime);
		}

		public void MovePosition(Vector2 position)
		{
			this.position = position;
		}

		public void MoveRotation(float angle)
		{
			rotation = angle;
		}

		public void Sleep() { }
		public void WakeUp() { }
		public bool IsSleeping() => false;
		public bool IsAwake() => true;

		public override void Init()
		{
			if (GodotBody != null)
			{
				GodotBody.Mass = _mass;
				GodotBody.GravityScale = _gravityScale;
				GodotBody.Freeze = _isKinematic || !_simulated;
				GodotBody.LinearVelocity = new Godot.Vector2(_velocity.x, _velocity.y);
				GodotBody.AngularVelocity = _angularVelocity;
			}
		}
	}
}

using Godot;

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

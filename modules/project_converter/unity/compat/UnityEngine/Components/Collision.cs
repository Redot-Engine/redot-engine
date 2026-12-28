using System;

namespace UnityEngine
{
	public struct ContactPoint
	{
		public Vector3 point;
		public Vector3 normal;
		public float impulse;
		public float separation;
		public Collider? thisCollider;
		public Collider? otherCollider;
	}

	public struct ContactPoint2D
	{
		public Vector2 point;
		public Vector2 normal;
		public float impulse;
		public float separation;
		public float normalImpulse;
		public float tangentImpulse;
		public Collider2D? collider;
		public Collider2D? otherCollider;
		public Rigidbody2D? rigidbody;
		public Rigidbody2D? otherRigidbody;
	}

	public class Collision
	{
		public GameObject? gameObject { get; set; }
		public Transform? transform => gameObject?.transform;
		public Collider? collider { get; set; }
		public int contactCount => 0;
		public ContactPoint[] contacts => Array.Empty<ContactPoint>();
		public Vector3 relativeVelocity { get; set; } = Vector3.zero;
		public ContactPoint GetContact(int index) => default;
		public int GetContacts(ContactPoint[] contacts) => 0;
	}

	public class Collision2D
	{
		public GameObject? gameObject { get; set; }
		public Transform? transform => gameObject?.transform;
		public Collider2D? collider { get; set; }
		public Collider2D? otherCollider { get; set; }
		public Rigidbody2D? rigidbody { get; set; }
		public Rigidbody2D? otherRigidbody { get; set; }
		public int contactCount => 0;
		public ContactPoint2D[] contacts => Array.Empty<ContactPoint2D>();
		public Vector2 relativeVelocity { get; set; } = Vector2.zero;
		public float relativeSpeed => relativeVelocity.magnitude;
		public bool enabled { get; set; } = true;
		public ContactPoint2D GetContact(int index) => default;
		public int GetContacts(ContactPoint2D[] contacts) => 0;
	}
}

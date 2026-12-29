using System;

namespace UnityEngine
{
	public struct RaycastHit
	{
		public Transform? transform { get; set; }
		public Vector3 point { get; set; }
		public Vector3 normal { get; set; }
		public Vector3 barycentricCoordinate { get; set; }
		public float distance { get; set; }
		public int triangleIndex { get; set; }
		public Vector2 textureCoord { get; set; }
		public Vector2 textureCoord2 { get; set; }
		public Vector2 lightmapCoord { get; set; }
		public Rigidbody? rigidbody { get; set; }
		public Collider? collider { get; set; }
		public int faceIndex { get; set; }
		public Vector2 uv { get; set; }
		public int colliderInstanceID { get; set; }
	}
}

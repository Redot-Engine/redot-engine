using System;
namespace UnityEngine
{
	public class MeshCollider : Collider
	{
		public bool convex { get; set; } = false;
		public Mesh? sharedMesh { get; set; }
		public PhysicMaterial? sharedMaterial { get; set; }
		public PhysicMaterial? material { get => sharedMaterial; set => sharedMaterial = value; }
	}
}
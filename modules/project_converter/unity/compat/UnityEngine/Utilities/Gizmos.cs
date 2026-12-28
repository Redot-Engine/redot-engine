using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Editor gizmo drawing calls. Redot has no direct equivalent during play,
	/// so these are no-ops that preserve the API for converted scripts.
	/// </summary>
	public static class Gizmos
	{
		public static Color color { get; set; } = Color.white;
		public static Matrix4x4 matrix { get; set; } = Matrix4x4.identity;

		public static void DrawLine(Vector3 from, Vector3 to) { }
		public static void DrawRay(Vector3 from, Vector3 direction) { }
		public static void DrawRay(Ray ray) { }
		public static void DrawRay(Ray ray, float distance) { }
		public static void DrawSphere(Vector3 center, float radius) { }
		public static void DrawWireSphere(Vector3 center, float radius) { }
		public static void DrawCube(Vector3 center, Vector3 size) { }
		public static void DrawWireCube(Vector3 center, Vector3 size) { }
		public static void DrawMesh(Mesh mesh, Vector3 position) { }
		public static void DrawMesh(Mesh mesh, Vector3 position, Quaternion rotation) { }
		public static void DrawMesh(Mesh mesh, Vector3 position, Quaternion rotation, Vector3 scale) { }
		public static void DrawWireMesh(Mesh mesh, Vector3 position) { }
		public static void DrawWireMesh(Mesh mesh, Vector3 position, Quaternion rotation) { }
		public static void DrawWireMesh(Mesh mesh, Vector3 position, Quaternion rotation, Vector3 scale) { }
		public static void DrawIcon(Vector3 center, string name, bool allowScaling = true) { }
		public static void DrawFrustum(Vector3 center, float fov, float maxRange, float minRange, float aspect) { }
		public static void DrawGUITexture(Rect screenRect, Texture texture) { }
	}
}

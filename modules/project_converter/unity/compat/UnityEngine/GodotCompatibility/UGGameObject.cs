#if !UNITY_2017_1_OR_NEWER

using Godot;

namespace UnitedGodot
{
	/// <summary>
	/// Compatibility helper kept for projects originally ported with
	/// united-godot. Converted Redot scenes attach MonoBehaviours directly to
	/// their GameObject node, so this wrapper simply forwards to that node.
	/// </summary>
	public partial class UGGameObject : Node3D
	{
		private UnityEngine.GameObject? _innerGameObject;

		public static UnityEngine.GameObject FromNode3D(Node3D node3D)
		{
			return UnityEngine.GameObject.ForNode(node3D)!;
		}

		public UnityEngine.GameObject InnerGameObject
		{
			get => _innerGameObject ??= UnityEngine.GameObject.ForNode(this)!;
		}
	}
}

#endif

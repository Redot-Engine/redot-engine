namespace UnityEngine
{
	/// <summary>
	/// Behaviours are Components that can be enabled or disabled.
	/// This is an interface so converted MonoBehaviours can derive from
	/// Godot.Node while still being usable as Unity Behaviours.
	/// </summary>
	public interface Behaviour : Component
	{
	}
}

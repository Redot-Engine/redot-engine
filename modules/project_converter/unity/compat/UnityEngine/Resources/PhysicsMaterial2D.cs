namespace UnityEngine
{
	public class PhysicsMaterial2D : Object
	{
		public float friction { get; set; } = 0.4f;
		public float bounciness { get; set; } = 0f;

		public PhysicsMaterial2D() { }

		public PhysicsMaterial2D(string name)
		{
			this.name = name;
		}
	}
}

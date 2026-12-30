namespace UnityEngine
{
	public class PhysicMaterial : Object
	{
		public float dynamicFriction { get; set; } = 0.6f;
		public float staticFriction { get; set; } = 0.6f;
		public float bounciness { get; set; } = 0f;
		public PhysicMaterialCombine frictionCombine { get; set; } = PhysicMaterialCombine.Average;
		public PhysicMaterialCombine bounceCombine { get; set; } = PhysicMaterialCombine.Average;

		public PhysicMaterial() { }

		public PhysicMaterial(string name)
		{
			this.name = name;
		}
	}

	public enum PhysicMaterialCombine
	{
		Average = 0,
		Multiply = 1,
		Minimum = 2,
		Maximum = 3
	}
}

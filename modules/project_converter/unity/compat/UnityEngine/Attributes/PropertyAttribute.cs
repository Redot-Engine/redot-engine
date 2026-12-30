using System;

namespace UnityEngine
{
	/// <summary>
	/// Base class for attributes that customize how a serialized field is
	/// displayed in the Unity inspector. Converted scripts keep these
	/// attributes for reference even when Redot renders fields itself.
	/// </summary>
	[AttributeUsage(AttributeTargets.Field | AttributeTargets.Property, Inherited = true, AllowMultiple = true)]
	public abstract class PropertyAttribute : Attribute
	{
		public int order { get; set; }
	}
}

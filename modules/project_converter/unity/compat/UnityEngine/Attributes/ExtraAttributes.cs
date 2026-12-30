using System;

namespace UnityEngine
{
	/// <summary>Prevents the inspector from reordering elements in a list or array.</summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class NonReorderableAttribute : Attribute
	{
	}

	/// <summary>Overrides the display name of an enum value in the inspector.</summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class InspectorNameAttribute : Attribute
	{
		public string displayName { get; }

		public InspectorNameAttribute(string displayName)
		{
			this.displayName = displayName;
		}
	}

	/// <summary>Draws a field as a fixed-size array in the inspector.</summary>
	[AttributeUsage(AttributeTargets.Field)]
	public sealed class FixedBufferAttribute : Attribute
	{
		public Type elementType { get; }
		public int length { get; }

		public FixedBufferAttribute(Type elementType, int length)
		{
			this.elementType = elementType;
			this.length = length;
		}
	}
}

namespace UnityEngine.Scripting
{
	/// <summary>Preserves a type or member from managed code stripping.</summary>
	[AttributeUsage(AttributeTargets.All, Inherited = false)]
	public sealed class PreserveAttribute : Attribute
	{
		public bool AllMembers { get; set; }
		public bool Conditional { get; set; }
	}

	/// <summary>Marks code that is required by native code.</summary>
	[AttributeUsage(AttributeTargets.All, Inherited = false)]
	public sealed class AlwaysLinkAssemblyAttribute : Attribute
	{
	}
}

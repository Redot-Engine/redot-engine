using System;

namespace UnityEngine
{
	public enum RigidbodyType2D
	{
		Dynamic = 0,
		Kinematic = 1,
		Static = 2
	}

	public enum RigidbodyInterpolation2D
	{
		None = 0,
		Interpolate = 1,
		Extrapolate = 2
	}

	public enum RigidbodySleepMode2D
	{
		NeverSleep = 0,
		StartAwake = 1,
		StartAsleep = 2
	}

	public enum CapsuleDirection2D
	{
		Vertical = 0,
		Horizontal = 1
	}

	public enum CollisionDetectionMode2D
	{
		Discrete = 0,
		Continuous = 1
	}

	[Flags]
	public enum RigidbodyConstraints2D
	{
		None = 0,
		FreezePositionX = 1,
		FreezePositionY = 2,
		FreezeRotation = 4,
		FreezePosition = FreezePositionX | FreezePositionY,
		FreezeAll = FreezePosition | FreezeRotation
	}
}

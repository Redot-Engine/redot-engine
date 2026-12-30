using System;

namespace UnityEngine
{
	public enum CollisionFlags
	{
		None = 0,
		Sides = 1,
		Above = 2,
		Below = 4
	}

	[Flags]
	public enum RigidbodyConstraints
	{
		None = 0,
		FreezePositionX = 2,
		FreezePositionY = 4,
		FreezePositionZ = 8,
		FreezeRotationX = 16,
		FreezeRotationY = 32,
		FreezeRotationZ = 64,
		FreezePosition = FreezePositionX | FreezePositionY | FreezePositionZ,
		FreezeRotation = FreezeRotationX | FreezeRotationY | FreezeRotationZ,
		FreezeAll = FreezePosition | FreezeRotation
	}

	public enum RigidbodyInterpolation
	{
		None = 0,
		Interpolate = 1,
		Extrapolate = 2
	}

	public enum CameraClearFlags
	{
		Skybox = 1,
		Color = 2,
		SolidColor = 2,
		Depth = 3,
		Nothing = 4
	}
}

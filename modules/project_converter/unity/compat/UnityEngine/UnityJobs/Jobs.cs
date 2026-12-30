using System;
using Unity.Collections;

namespace Unity.Jobs
{
	public interface IJob
	{
		void Execute();
	}

	public interface IJobParallelFor
	{
		void Execute(int index);
	}

	public interface IJobParallelForTransform
	{
		void Execute(int index, TransformAccess transform);
	}

	public struct TransformAccess
	{
		public UnityEngine.Vector3 position { get; set; }
		public UnityEngine.Quaternion rotation { get; set; }
		public UnityEngine.Vector3 localPosition { get; set; }
		public UnityEngine.Quaternion localRotation { get; set; }
	}

	public struct JobHandle : IEquatable<JobHandle>
	{
		public bool IsCompleted => true;

		public void Complete() { }

		public static void ScheduleBatchedJobs() { }

		public bool Equals(JobHandle other) => true;
		public override bool Equals(object? obj) => obj is JobHandle;
		public override int GetHashCode() => 0;
	}

	public static class IJobExtensions
	{
		public static JobHandle Schedule<T>(this T jobData, JobHandle dependsOn = default) where T : struct, IJob
		{
			jobData.Execute();
			return default;
		}

		public static void Run<T>(this T jobData) where T : struct, IJob
		{
			jobData.Execute();
		}
	}

	public static class IJobParallelForExtensions
	{
		public static JobHandle Schedule<T>(this T jobData, int arrayLength, int innerloopBatchCount, JobHandle dependsOn = default) where T : struct, IJobParallelFor
		{
			for (int i = 0; i < arrayLength; i++)
			{
				jobData.Execute(i);
			}
			return default;
		}

		public static void Run<T>(this T jobData, int arrayLength) where T : struct, IJobParallelFor
		{
			for (int i = 0; i < arrayLength; i++)
			{
				jobData.Execute(i);
			}
		}
	}
}

namespace Unity.Burst
{
	public enum FloatPrecision
	{
		Standard = 0,
		High = 1,
		Medium = 2,
		Low = 3
	}

	public enum FloatMode
	{
		Default = 0,
		Strict = 1,
		Deterministic = 2,
		Fast = 3
	}

	[AttributeUsage(AttributeTargets.Class | AttributeTargets.Struct | AttributeTargets.Method | AttributeTargets.Assembly, AllowMultiple = false)]
	public sealed class BurstCompileAttribute : Attribute
	{
		public FloatPrecision FloatPrecision { get; set; } = FloatPrecision.Standard;
		public FloatMode FloatMode { get; set; } = FloatMode.Default;
		public bool CompileSynchronously { get; set; }

		public BurstCompileAttribute() { }
		public BurstCompileAttribute(FloatPrecision floatPrecision, FloatMode floatMode)
		{
			FloatPrecision = floatPrecision;
			FloatMode = floatMode;
		}
	}

	[AttributeUsage(AttributeTargets.Method)]
	public sealed class BurstDiscardAttribute : Attribute
	{
	}

	public static class BurstCompiler
	{
		public static bool IsEnabled => false;
		public static bool CompileSynchronously { get; set; }
		public static void Compile<T>(T jobData) where T : struct { }
		public static void CompileFunctionPointer<T>(T fnPtr) where T : Delegate { }
	}
}

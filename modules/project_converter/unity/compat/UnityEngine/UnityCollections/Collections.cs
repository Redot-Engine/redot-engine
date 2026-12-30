using System;
using System.Collections;
using System.Collections.Generic;

namespace Unity.Collections
{
	public enum Allocator
	{
		Invalid = 0,
		None = 1,
		Temp = 2,
		TempJob = 3,
		Persistent = 4
	}

	public enum NativeArrayOptions
	{
		UninitializedMemory = 0,
		ClearMemory = 1
	}

	[AttributeUsage(AttributeTargets.Field | AttributeTargets.Parameter)]
	public sealed class ReadOnlyAttribute : Attribute
	{
	}

	[AttributeUsage(AttributeTargets.Field | AttributeTargets.Parameter)]
	public sealed class WriteOnlyAttribute : Attribute
	{
	}

	[AttributeUsage(AttributeTargets.Field)]
	public sealed class DeallocateOnJobCompletionAttribute : Attribute
	{
	}

	[AttributeUsage(AttributeTargets.Field)]
	public sealed class NativeDisableParallelForRestrictionAttribute : Attribute
	{
	}

	[AttributeUsage(AttributeTargets.Field)]
	public sealed class NativeDisableContainerSafetyRestrictionAttribute : Attribute
	{
	}

	/// <summary>
	/// Managed stand-in for Unity's unmanaged NativeArray. It keeps the same
	/// value-type semantics and indexing surface while backing storage with a
	/// regular array so converted scripts can run without native interop.
	/// </summary>
	public struct NativeArray<T> : IDisposable, IEnumerable<T>, IEquatable<NativeArray<T>> where T : struct
	{
		private T[]? _data;

		public NativeArray(int length, Allocator allocator, NativeArrayOptions options = NativeArrayOptions.ClearMemory)
		{
			_data = new T[Math.Max(0, length)];
		}

		public NativeArray(T[] array, Allocator allocator)
		{
			_data = array ?? Array.Empty<T>();
		}

		public NativeArray(NativeArray<T> array, Allocator allocator)
		{
			_data = array._data == null ? Array.Empty<T>() : (T[])array._data.Clone();
		}

		public int Length => _data?.Length ?? 0;

		public bool IsCreated => _data != null;

		public ref T this[int index]
		{
			get
			{
				if (_data == null)
				{
					throw new ObjectDisposedException(nameof(NativeArray<T>));
				}
				return ref _data[index];
			}
		}

		public void Dispose()
		{
			_data = null;
		}

		public T[] ToArray()
		{
			if (_data == null)
			{
				return Array.Empty<T>();
			}
			T[] copy = new T[_data.Length];
			Array.Copy(_data, copy, _data.Length);
			return copy;
		}

		public void CopyFrom(T[] array)
		{
			if (_data == null || array == null)
			{
				return;
			}
			Array.Copy(array, _data, Math.Min(array.Length, _data.Length));
		}

		public void CopyFrom(NativeArray<T> array)
		{
			if (_data == null || array._data == null)
			{
				return;
			}
			Array.Copy(array._data, _data, Math.Min(array._data.Length, _data.Length));
		}

		public void CopyTo(T[] array)
		{
			if (_data == null || array == null)
			{
				return;
			}
			Array.Copy(_data, array, Math.Min(array.Length, _data.Length));
		}

		public void CopyTo(NativeArray<T> array)
		{
			array.CopyFrom(this);
		}

		public NativeArray<T> GetSubArray(int start, int length)
		{
			if (_data == null)
			{
				return default;
			}
			T[] sub = new T[Math.Max(0, length)];
			Array.Copy(_data, start, sub, 0, Math.Min(sub.Length, Math.Max(0, _data.Length - start)));
			return new NativeArray<T>(sub, Allocator.None);
		}

		public NativeArray<U> Reinterpret<U>() where U : struct
		{
			int count = Length * System.Runtime.InteropServices.Marshal.SizeOf<T>() / Math.Max(1, System.Runtime.InteropServices.Marshal.SizeOf<U>());
			return new NativeArray<U>(new U[count], Allocator.None);
		}

		public NativeArray<T> AsReadOnly() => this;

		public IEnumerator<T> GetEnumerator()
		{
			if (_data == null)
			{
				yield break;
			}
			for (int i = 0; i < _data.Length; i++)
			{
				yield return _data[i];
			}
		}

		IEnumerator IEnumerable.GetEnumerator() => GetEnumerator();

		public bool Equals(NativeArray<T> other) => ReferenceEquals(_data, other._data);

		public override bool Equals(object? obj) => obj is NativeArray<T> other && Equals(other);

		public override int GetHashCode() => _data?.GetHashCode() ?? 0;

		public static bool operator ==(NativeArray<T> left, NativeArray<T> right) => left.Equals(right);

		public static bool operator !=(NativeArray<T> left, NativeArray<T> right) => !left.Equals(right);

		public static implicit operator NativeArray<T>(T[] array) => new NativeArray<T>(array, Allocator.None);
	}

	public struct NativeSlice<T> where T : struct
	{
		private T[]? _data;
		private int _start;
		private int _length;

		public NativeSlice(NativeArray<T> array, int start, int length)
		{
			_data = array.ToArray();
			_start = start;
			_length = length;
		}

		public int Length => _length;
		public T this[int index] => _data![_start + index];
	}

	public static class NativeArrayExtensions
	{
		public static bool IsCreated<T>(this NativeArray<T> array) where T : struct => array.IsCreated;
	}

	public static class NativeSortExtension
	{
		public static void Sort<T>(this NativeArray<T> array) where T : struct, IComparable<T>
		{
			T[] values = array.ToArray();
			Array.Sort(values);
			array.CopyFrom(values);
		}
	}
}

namespace Unity.Collections.LowLevel.Unsafe
{
	[AttributeUsage(AttributeTargets.Field | AttributeTargets.Parameter)]
	public sealed class NativeDisableUnsafePtrRestrictionAttribute : Attribute
	{
	}

	[AttributeUsage(AttributeTargets.Struct)]
	public sealed class NativeContainerAttribute : Attribute
	{
	}

	[AttributeUsage(AttributeTargets.Struct)]
	public sealed class NativeContainerIsReadOnlyAttribute : Attribute
	{
	}

	public static class NativeArrayUnsafeUtility
	{
		public static unsafe NativeArray<T> ConvertExistingDataToNativeArray<T>(void* dataPointer, int length, Unity.Collections.Allocator allocator) where T : struct
		{
			return new NativeArray<T>(length, allocator);
		}

		public static unsafe void* GetUnsafePtr<T>(this Unity.Collections.NativeArray<T> array) where T : struct
		{
			return null;
		}

		public static unsafe void* GetUnsafeReadOnlyPtr<T>(this Unity.Collections.NativeArray<T> array) where T : struct
		{
			return null;
		}
	}
}

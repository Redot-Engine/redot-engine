using System;

namespace UnityEngine
{
	[Serializable]
	public class RectOffset
	{
		public int left;
		public int right;
		public int top;
		public int bottom;

		public RectOffset() { }

		public RectOffset(int left, int right, int top, int bottom)
		{
			this.left = left;
			this.right = right;
			this.top = top;
			this.bottom = bottom;
		}

		public int horizontal => left + right;
		public int vertical => top + bottom;
		public RectOffset Add(RectOffset rhs) => new RectOffset(left + rhs.left, right + rhs.right, top + rhs.top, bottom + rhs.bottom);
		public RectOffset Remove(RectOffset rhs) => new RectOffset(left - rhs.left, right - rhs.right, top - rhs.top, bottom - rhs.bottom);
		public override string ToString() => $"RectOffset(left={left}, right={right}, top={top}, bottom={bottom})";
	}
}

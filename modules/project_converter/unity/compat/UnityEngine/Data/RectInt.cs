using System;

namespace UnityEngine
{
	public struct RectInt : IEquatable<RectInt>
	{
		private int m_XMin;
		private int m_YMin;
		private int m_Width;
		private int m_Height;

		public int x
		{
			get => m_XMin;
			set => m_XMin = value;
		}

		public int y
		{
			get => m_YMin;
			set => m_YMin = value;
		}

		public int width
		{
			get => m_Width;
			set => m_Width = value;
		}

		public int height
		{
			get => m_Height;
			set => m_Height = value;
		}

		public int xMin
		{
			get => Math.Min(m_XMin, m_XMin + m_Width);
			set
			{
				int xMax = this.xMax;
				m_XMin = value;
				m_Width = xMax - m_XMin;
			}
		}

		public int yMin
		{
			get => Math.Min(m_YMin, m_YMin + m_Height);
			set
			{
				int yMax = this.yMax;
				m_YMin = value;
				m_Height = yMax - m_YMin;
			}
		}

		public int xMax
		{
			get => m_XMin + m_Width;
			set => m_Width = value - m_XMin;
		}

		public int yMax
		{
			get => m_YMin + m_Height;
			set => m_Height = value - m_YMin;
		}

		public Vector2Int position
		{
			get => new Vector2Int(m_XMin, m_YMin);
			set
			{
				m_XMin = value.x;
				m_YMin = value.y;
			}
		}

		public Vector2Int size
		{
			get => new Vector2Int(m_Width, m_Height);
			set
			{
				m_Width = value.x;
				m_Height = value.y;
			}
		}

		public Vector2Int min
		{
			get => new Vector2Int(xMin, yMin);
			set
			{
				xMin = value.x;
				yMin = value.y;
			}
		}

		public Vector2Int max
		{
			get => new Vector2Int(xMax, yMax);
			set
			{
				xMax = value.x;
				yMax = value.y;
			}
		}

		public Vector2 center => new Vector2(m_XMin + m_Width / 2f, m_YMin + m_Height / 2f);

		public RectInt(int xMin, int yMin, int width, int height)
		{
			m_XMin = xMin;
			m_YMin = yMin;
			m_Width = width;
			m_Height = height;
		}

		public RectInt(Vector2Int position, Vector2Int size)
		{
			m_XMin = position.x;
			m_YMin = position.y;
			m_Width = size.x;
			m_Height = size.y;
		}

		public void SetMinMax(Vector2Int minPosition, Vector2Int maxPosition)
		{
			min = minPosition;
			max = maxPosition;
		}

		public bool Contains(Vector2Int position) => position.x >= xMin && position.x < xMax && position.y >= yMin && position.y < yMax;

		public bool Overlaps(RectInt other) => other.xMin < xMax && other.xMax > xMin && other.yMin < yMax && other.yMax > yMin;

		public bool Equals(RectInt other) => m_XMin == other.m_XMin && m_YMin == other.m_YMin && m_Width == other.m_Width && m_Height == other.m_Height;

		public override bool Equals(object obj) => obj is RectInt other && Equals(other);

		public override int GetHashCode() => HashCode.Combine(m_XMin, m_YMin, m_Width, m_Height);

		public static bool operator ==(RectInt left, RectInt right) => left.Equals(right);

		public static bool operator !=(RectInt left, RectInt right) => !left.Equals(right);

		public override string ToString() => $"(x:{x}, y:{y}, width:{width}, height:{height})";

		public static RectInt zero => new RectInt(0, 0, 0, 0);
	}
}

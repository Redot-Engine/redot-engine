using Godot;

namespace UnityEngine
{
	public class RectTransform : Transform
	{
		public enum Axis
		{
			Horizontal = 0,
			Vertical = 1
		}

		public enum Edge
		{
			Left = 0,
			Right = 1,
			Top = 2,
			Bottom = 3
		}

		public Vector2 anchorMin { get; set; } = new Vector2(0.5f, 0.5f);
		public Vector2 anchorMax { get; set; } = new Vector2(0.5f, 0.5f);
		public Vector2 anchoredPosition { get; set; } = Vector2.zero;
		public Vector3 anchoredPosition3D
		{
			get => new Vector3(anchoredPosition.x, anchoredPosition.y, 0f);
			set => anchoredPosition = new Vector2(value.x, value.y);
		}
		public Vector2 sizeDelta { get; set; } = new Vector2(100f, 100f);
		public Vector2 pivot { get; set; } = new Vector2(0.5f, 0.5f);

		public Vector2 offsetMin
		{
			get => anchoredPosition - Vector2.Scale(sizeDelta, pivot);
			set
			{
				Vector2 delta = value - offsetMin;
				sizeDelta -= delta;
				anchoredPosition += Vector2.Scale(delta, Vector2.one - pivot);
			}
		}

		public Vector2 offsetMax
		{
			get => offsetMin + sizeDelta;
			set
			{
				Vector2 delta = value - offsetMax;
				sizeDelta += delta;
				anchoredPosition += Vector2.Scale(delta, pivot);
			}
		}

		public Rect rect => new Rect(0f, 0f, sizeDelta.x, sizeDelta.y);

		public void SetSizeWithCurrentAnchors(Axis axis, float size)
		{
			if (axis == Axis.Horizontal)
			{
				sizeDelta = new Vector2(size, sizeDelta.y);
			}
			else
			{
				sizeDelta = new Vector2(sizeDelta.x, size);
			}
		}

		public void SetInsetAndSizeFromParentEdge(Edge edge, float inset, float size)
		{
			switch (edge)
			{
				case Edge.Left:
					anchorMin = new Vector2(0f, anchorMin.y);
					anchorMax = new Vector2(0f, anchorMax.y);
					pivot = new Vector2(0f, pivot.y);
					anchoredPosition = new Vector2(inset + size * pivot.x, anchoredPosition.y);
					sizeDelta = new Vector2(size, sizeDelta.y);
					break;
				case Edge.Right:
					anchorMin = new Vector2(1f, anchorMin.y);
					anchorMax = new Vector2(1f, anchorMax.y);
					pivot = new Vector2(1f, pivot.y);
					anchoredPosition = new Vector2(-inset - size * (1f - pivot.x), anchoredPosition.y);
					sizeDelta = new Vector2(size, sizeDelta.y);
					break;
				case Edge.Top:
					anchorMin = new Vector2(anchorMin.x, 1f);
					anchorMax = new Vector2(anchorMax.x, 1f);
					pivot = new Vector2(pivot.x, 1f);
					anchoredPosition = new Vector2(anchoredPosition.x, -inset - size * (1f - pivot.y));
					sizeDelta = new Vector2(sizeDelta.x, size);
					break;
				case Edge.Bottom:
					anchorMin = new Vector2(anchorMin.x, 0f);
					anchorMax = new Vector2(anchorMax.x, 0f);
					pivot = new Vector2(pivot.x, 0f);
					anchoredPosition = new Vector2(anchoredPosition.x, inset + size * pivot.y);
					sizeDelta = new Vector2(sizeDelta.x, size);
					break;
			}
		}

		public void GetWorldCorners(Vector3[] fourCornersArray)
		{
			if (fourCornersArray == null || fourCornersArray.Length < 4)
			{
				return;
			}
			Vector3 center = position;
			fourCornersArray[0] = center;
			fourCornersArray[1] = center;
			fourCornersArray[2] = center;
			fourCornersArray[3] = center;
		}

		public void GetLocalCorners(Vector3[] fourCornersArray)
		{
			if (fourCornersArray == null || fourCornersArray.Length < 4)
			{
				return;
			}
			Vector3 center = localPosition;
			fourCornersArray[0] = center;
			fourCornersArray[1] = center;
			fourCornersArray[2] = center;
			fourCornersArray[3] = center;
		}

		public void ForceUpdateRectTransforms() { }
	}
}

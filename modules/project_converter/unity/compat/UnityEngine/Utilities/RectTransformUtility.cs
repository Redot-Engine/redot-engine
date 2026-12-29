namespace UnityEngine
{
	public static class RectTransformUtility
	{
		public static bool ScreenPointToWorldPointInRectangle(RectTransform rect, Vector2 screenPoint, Camera? cam, out Vector3 worldPoint)
		{
			if (rect == null)
			{
				worldPoint = Vector3.zero;
				return false;
			}
			Vector3 world = cam != null ? cam.ScreenToWorldPoint(new Vector3(screenPoint.x, screenPoint.y, 0f)) : new Vector3(screenPoint.x, screenPoint.y, 0f);
			worldPoint = world;
			return true;
		}

		public static bool ScreenPointToLocalPointInRectangle(RectTransform rect, Vector2 screenPoint, Camera? cam, out Vector2 localPoint)
		{
			if (!ScreenPointToWorldPointInRectangle(rect, screenPoint, cam, out Vector3 world))
			{
				localPoint = Vector2.zero;
				return false;
			}
			Vector3 local = rect.InverseTransformPoint(world);
			localPoint = new Vector2(local.x, local.y);
			return true;
		}

		public static bool RectangleContainsScreenPoint(RectTransform rect, Vector2 screenPoint, Camera? cam)
		{
			if (rect == null)
			{
				return false;
			}
			if (!ScreenPointToLocalPointInRectangle(rect, screenPoint, cam, out Vector2 local))
			{
				return false;
			}
			Rect r = rect.rect;
			return r.Contains(local);
		}

		public static Ray ScreenPointToRay(RectTransform rect, Vector2 screenPoint, Camera? cam)
		{
			if (cam != null)
			{
				return cam.ScreenPointToRay(new Vector3(screenPoint.x, screenPoint.y, 0f));
			}
			return new Ray(new Vector3(screenPoint.x, screenPoint.y, 0f), new Vector3(0f, 0f, 1f));
		}

		public static Vector2 WorldToScreenPoint(Camera cam, Vector3 worldPoint)
		{
			if (cam == null)
			{
				return new Vector2(worldPoint.x, worldPoint.y);
			}
			Vector3 screen = cam.WorldToScreenPoint(worldPoint);
			return new Vector2(screen.x, screen.y);
		}

		public static Bounds CalculateRelativeRectTransformBounds(Transform root)
		{
			return new Bounds(root != null ? root.position : Vector3.zero, Vector3.zero);
		}

		public static Bounds CalculateRelativeRectTransformBounds(Transform trans, Transform child) => CalculateRelativeRectTransformBounds(child);
	}
}

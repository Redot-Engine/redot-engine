namespace UnityEngine
{
	public struct Ray
	{
		private Vector3 _origin;
		private Vector3 _direction;

		public Ray(Vector3 origin, Vector3 direction)
		{
			_origin = origin;
			_direction = direction.normalized;
		}

		public Vector3 origin
		{
			get => _origin;
			set => _origin = value;
		}

		public Vector3 direction
		{
			get => _direction;
			set => _direction = value.normalized;
		}

		public Vector3 GetPoint(float distance) => _origin + _direction * distance;

		public override string ToString() => $"Origin: {_origin}, Dir: {_direction}";
	}
}

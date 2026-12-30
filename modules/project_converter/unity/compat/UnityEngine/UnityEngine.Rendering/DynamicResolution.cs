using System;

namespace UnityEngine.Rendering
{
	public enum DynamicResScalePolicyType
	{
		ReturnsPercentage = 0,
		ReturnsMinMaxScalar = 1
	}

	public enum LightUnit
	{
		Lumen = 0,
		Lux = 1,
		Candela = 2,
		Nits = 3,
		Ev100 = 4
	}

	public static class DynamicResolutionHandler
	{
		private static Func<float>? _scaler;
		private static DynamicResScalePolicyType _policy = DynamicResScalePolicyType.ReturnsPercentage;
		public static float currentScale { get; set; } = 1f;

		public static void SetDynamicResScaler(Func<float>? scaler, DynamicResScalePolicyType policy = DynamicResScalePolicyType.ReturnsPercentage)
		{
			_scaler = scaler;
			_policy = policy;
		}

		public static void SetDynamicResScaler(Func<float>? scaler)
		{
			SetDynamicResScaler(scaler, DynamicResScalePolicyType.ReturnsPercentage);
		}

		public static float GetDynamicResScaler()
		{
			if (_scaler == null)
			{
				return 1f;
			}
			float value = _scaler();
			return _policy == DynamicResScalePolicyType.ReturnsPercentage ? value / 100f : value;
		}

		public static void ResetDynamicResScaler()
		{
			_scaler = null;
			currentScale = 1f;
		}
	}
}

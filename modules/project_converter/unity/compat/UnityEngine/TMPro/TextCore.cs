namespace UnityEngine.TextCore
{
	public struct FaceInfo
	{
		public string familyName;
		public string styleName;
		public int pointSize;
		public float scale;
		public int unitsPerEM;
		public float lineHeight;
		public float ascentLine;
		public float capLine;
		public float meanLine;
		public float baseline;
		public float descentLine;
		public float superscriptOffset;
		public float superscriptSize;
		public float subscriptOffset;
		public float subscriptSize;
		public float underlineOffset;
		public float underlineThickness;
		public float strikethroughOffset;
		public float strikethroughThickness;
		public float tabWidth;
	}
}

namespace UnityEngine.TextCore.LowLevel
{
	public enum GlyphRenderMode
	{
		SMOOTH_HINTED = 0x1001,
		SMOOTH = 0x1002,
		RASTER_HINTED = 0x1003,
		RASTER = 0x1004,
		SDF = 0x1005,
		SDF8 = 0x1006,
		SDF16 = 0x1007,
		SDF32 = 0x1008,
		SDFAA_HINTED = 0x1009,
		SDFAA = 0x100A
	}

	public enum GlyphLoadFlags
	{
		LOAD_DEFAULT = 0,
		LOAD_NO_SCALE = 1
	}

	public enum FontEngineError
	{
		Success = 0,
		Invalid_File_Path = 1,
		Invalid_File_Format = 2,
		Invalid_File_Data = 3
	}
}

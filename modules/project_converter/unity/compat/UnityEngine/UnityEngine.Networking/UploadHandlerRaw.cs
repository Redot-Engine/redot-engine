using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using UnityEngine.Scripting;

namespace UnityEngine.Networking
{
	[StructLayout (LayoutKind.Sequential)]
	public sealed class UploadHandlerRaw : UploadHandler
	{
		//
		// Constructors
		//
		public UploadHandlerRaw (byte[] data)
		{
			base.InternalCreateRaw (data);
		}

		//
		// Methods
		//
		private string _contentType = "application/octet-stream";

		internal override string GetContentType ()
		{
			return _contentType;
		}

		internal override byte[] GetData ()
		{
			return _rawData ?? System.Array.Empty<byte> ();
		}

		internal override float GetProgress ()
		{
			return 1f;
		}

		internal override void SetContentType (string newContentType)
		{
			_contentType = newContentType;
		}
	}
}

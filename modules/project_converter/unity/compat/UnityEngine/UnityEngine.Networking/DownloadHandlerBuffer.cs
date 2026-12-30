using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using UnityEngine.Scripting;

namespace UnityEngine.Networking
{
	[StructLayout (LayoutKind.Sequential)]
	public sealed class DownloadHandlerBuffer : DownloadHandler
	{
		//
		// Constructors
		//
		public DownloadHandlerBuffer ()
		{
			base.InternalCreateBuffer ();
		}

		//
		// Static Methods
		//
		public static string GetContent (UnityWebRequest www)
		{
			return DownloadHandler.GetCheckedDownloader<DownloadHandlerBuffer> (www).text;
		}

		//
		// Methods
		//
		internal void SetBufferData(byte[]? data)
		{
			this.SetData(data);
		}

		protected override byte[] GetData ()
		{
			return base.GetData ();
		}
	}
}

using System;
using System.IO;
using UnityEngine;

namespace UnityEngine.Networking
{
	public sealed class DownloadHandlerAudioClip : DownloadHandler
	{
		private AudioClip? _audioClip;
		private readonly string _url;
		private readonly AudioType _audioType;

		public DownloadHandlerAudioClip(string url, AudioType audioType)
		{
			_url = url ?? "";
			_audioType = audioType;
		}

		public AudioClip? audioClip => _audioClip;

		public static AudioClip GetContent(UnityWebRequest www)
		{
			return GetCheckedDownloader<DownloadHandlerAudioClip>(www).audioClip!;
		}

		internal void LoadAudio(string localPath)
		{
			Godot.AudioStream? stream = null;
			try
			{
				if (localPath.StartsWith("res://", StringComparison.OrdinalIgnoreCase))
				{
					stream = Godot.GD.Load<Godot.AudioStream>(localPath);
				}
				else
				{
					string extension = Path.GetExtension(localPath).ToLowerInvariant();
					if (_audioType == AudioType.OGGVORBIS || extension == ".ogg")
					{
						stream = Godot.AudioStreamOggVorbis.LoadFromFile(localPath);
					}
					else if (_audioType == AudioType.MPEG || extension == ".mp3")
					{
						stream = Godot.AudioStreamMP3.LoadFromFile(localPath);
					}
					else
					{
						try
						{
							stream = Godot.GD.Load<Godot.AudioStream>(localPath);
						}
						catch
						{
							stream = null;
						}
					}
				}
			}
			catch
			{
				stream = null;
			}
			_audioClip = new AudioClip
			{
				name = Path.GetFileNameWithoutExtension(localPath),
				godotStream = stream,
				length = stream != null ? (float)stream.GetLength() : 0f
			};
		}

		protected override byte[] GetData()
		{
			return _data ?? Array.Empty<byte>();
		}
	}
}

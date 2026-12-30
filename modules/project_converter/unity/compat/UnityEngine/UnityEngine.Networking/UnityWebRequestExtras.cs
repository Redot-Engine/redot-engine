using System;
using System.IO;
using System.Net.Http;
using System.Text;

namespace UnityEngine.Networking
{
	public partial class UnityWebRequest
	{
		public enum Result
		{
			InProgress = 0,
			Success = 1,
			ConnectionError = 2,
			ProtocolError = 3,
			DataProcessingError = 4
		}

		public Result result { get; internal set; } = Result.InProgress;

		public bool isCompleted => isDone;

		public AsyncOperation SendWebRequest()
		{
			InternalSend();
			AsyncOperation asyncOp = new AsyncOperation
			{
				isDone = true
			};
			return asyncOp;
		}

		private static string? ResolveLocalPath(string url)
		{
			if (string.IsNullOrEmpty(url))
			{
				return null;
			}
			if (url.StartsWith("res://", StringComparison.OrdinalIgnoreCase) || url.StartsWith("user://", StringComparison.OrdinalIgnoreCase))
			{
				return url;
			}
			if (Uri.TryCreate(url, UriKind.Absolute, out Uri? uri))
			{
				if (uri.IsFile)
				{
					return uri.LocalPath;
				}
				return null;
			}
			if (File.Exists(url))
			{
				return url;
			}
			return null;
		}

		private void InternalSend()
		{
			result = Result.InProgress;
			isDone = false;
			isNetworkError = false;
			isHttpError = false;
			_error = "";
			responseCode = 0;
			try
			{
				string? localPath = ResolveLocalPath(url);
				if (localPath != null)
				{
					byte[] bytes;
					if (localPath.StartsWith("res://", StringComparison.OrdinalIgnoreCase) || localPath.StartsWith("user://", StringComparison.OrdinalIgnoreCase))
					{
						using Godot.FileAccess? file = Godot.FileAccess.Open(localPath, Godot.FileAccess.ModeFlags.Read);
						if (file == null)
						{
							throw new IOException("File not found: " + localPath);
						}
						bytes = file.GetBuffer((long)file.GetLength());
					}
					else
					{
						if (!File.Exists(localPath))
						{
							throw new FileNotFoundException("File not found: " + localPath, localPath);
						}
						bytes = File.ReadAllBytes(localPath);
					}
					if (downloadHandler is DownloadHandlerAudioClip audioHandler)
					{
						audioHandler.LoadAudio(localPath);
					}
					else if (downloadHandler is DownloadHandlerBuffer bufferHandler)
					{
						bufferHandler.SetBufferData(bytes);
					}
					else if (downloadHandler != null)
					{
						downloadHandler.SetData(bytes);
					}
					responseCode = 200;
					downloadedBytes = (ulong)bytes.Length;
					downloadProgress = 1f;
					result = Result.Success;
				}
				else
				{
					InternalSendHttp();
				}
			}
			catch (Exception e)
			{
				isNetworkError = true;
				_error = e.Message;
				result = Result.ConnectionError;
				downloadHandler?.MarkDone();
				isDone = true;
				return;
			}
			downloadHandler?.MarkDone();
			downloadProgress = 1f;
			isDone = true;
		}

		private void InternalSendHttp()
		{
			using HttpClient client = new HttpClient();
			if (timeout > 0)
			{
				client.Timeout = TimeSpan.FromMilliseconds(timeout);
			}
			HttpMethod httpMethod = HttpMethod.Get;
			if (_method == UnityWebRequestMethod.Post) httpMethod = HttpMethod.Post;
			else if (_method == UnityWebRequestMethod.Put) httpMethod = HttpMethod.Put;
			else if (_method == UnityWebRequestMethod.Head) httpMethod = HttpMethod.Head;
			else if (_method == UnityWebRequestMethod.Delete) httpMethod = HttpMethod.Delete;
			using HttpRequestMessage request = new HttpRequestMessage(httpMethod, url);
			foreach (var pair in headers)
			{
				if (string.Equals(pair.Key, "Content-Type", StringComparison.OrdinalIgnoreCase))
				{
					continue;
				}
				request.Headers.TryAddWithoutValidation(pair.Key, pair.Value);
			}
			if (uploadHandler != null)
			{
				byte[]? body = uploadHandler.GetData();
				if (body != null)
				{
					request.Content = new ByteArrayContent(body);
					if (!string.IsNullOrEmpty(uploadHandler.contentType))
					{
						request.Content.Headers.TryAddWithoutValidation("Content-Type", uploadHandler.contentType);
					}
				}
			}
			using HttpResponseMessage response = client.Send(request);
			byte[] content = response.Content.ReadAsByteArrayAsync().GetAwaiter().GetResult();
			responseCode = (long)response.StatusCode;
			downloadedBytes = (ulong)content.Length;
			foreach (var header in response.Headers)
			{
				headers[header.Key] = string.Join(",", header.Value);
			}
			foreach (var header in response.Content.Headers)
			{
				headers[header.Key] = string.Join(",", header.Value);
			}
			if (downloadHandler is DownloadHandlerAudioClip audioHandler)
			{
				string tempPath = Path.Combine(Path.GetTempPath(), "redot_unity_webrequest_" + Guid.NewGuid().ToString("N") + GetAudioExtension(audioHandler));
				File.WriteAllBytes(tempPath, content);
				audioHandler.LoadAudio(tempPath);
				try { File.Delete(tempPath); } catch { }
			}
			else if (downloadHandler is DownloadHandlerBuffer bufferHandler)
			{
				bufferHandler.SetBufferData(content);
			}
			else if (downloadHandler != null)
			{
				downloadHandler.SetData(content);
			}
			if ((int)response.StatusCode >= 400)
			{
				isHttpError = true;
				_error = "HTTP/1.1 " + (int)response.StatusCode + " " + response.ReasonPhrase;
				result = Result.ProtocolError;
			}
			else
			{
				result = Result.Success;
			}
		}

		private static string GetAudioExtension(DownloadHandler handler)
		{
			return ".ogg";
		}
	}
}

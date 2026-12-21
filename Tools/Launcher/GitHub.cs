using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Threading;

namespace Bbaebius {
    internal sealed class RangeUnavailable : Exception {}
    internal interface ISource {
        void Transfer(long offset, long count, Stream output, Action<int> progress, CancellationToken stop);
    }
    internal sealed class PublicGitHub : ISource {
        internal const string Repo = "https://github.com/SKYRPG8957/BBAEBIUS";
        internal const string Api = "https://api.github.com/repos/SKYRPG8957/BBAEBIUS/releases/assets/";
        internal const string Channel = Repo + "/releases/latest/download/BBAEBIUS-Win64.feed";
        readonly string url;
        readonly long size;
        internal PublicGitHub(string uri, long length) { url = uri; size = length; }
        internal static bool Permitted(Uri uri) {
            if (uri == null || !uri.IsAbsoluteUri || uri.Scheme != "https" ||
                !uri.IsDefaultPort || uri.UserInfo != "" || uri.Fragment != "") return false;
            string h = uri.IdnHost;
            return h == "release-assets.githubusercontent.com" || h == "objects.githubusercontent.com"
                || h == "github-releases.githubusercontent.com" ||
                (h == "github.com" && uri.AbsolutePath.StartsWith("/SKYRPG8957/BBAEBIUS/releases/download/", StringComparison.Ordinal)
                    && uri.AbsolutePath.EndsWith("/BBAEBIUS-Win64.feed", StringComparison.Ordinal));
        }
        public void Transfer(long offset, long count, Stream output, Action<int> progress, CancellationToken stop) {
            bool feed = size == 0;
            bool range = !feed && (offset > 0 || count < size);
            var current = new Uri(url);
            for (int i = 0; i < 5; i++) {
                stop.ThrowIfCancellationRequested();
                var req = (HttpWebRequest)WebRequest.Create(current);
                req.Method = "GET";
                req.UserAgent = "BBAEBIUS-Win64-Launcher/1.2";
                req.AllowAutoRedirect = false;
                req.AutomaticDecompression = DecompressionMethods.None;
                req.Timeout = feed ? 12000 : 30000;
                req.ReadWriteTimeout = req.Timeout;
                req.UseDefaultCredentials = false;
                req.CachePolicy = new System.Net.Cache.RequestCachePolicy(
                    System.Net.Cache.RequestCacheLevel.BypassCache);
                if (current.IdnHost == "api.github.com") req.Accept = "application/octet-stream";
                if (range) req.AddRange(offset, offset+count-1);
                using (stop.Register(req.Abort))
                using (var rsp = (HttpWebResponse)req.GetResponse()) {
                    int status = (int)rsp.StatusCode;
                    if (status == 301 || status == 302 || status == 303 || status == 307 || status == 308) {
                        Uri next;
                        Check.Require(Uri.TryCreate(current, rsp.Headers["Location"], out next) && Permitted(next),
                            Words.Text("GitHub에서 다운로드 주소를 확인할 수 없습니다.","Could not find the download on GitHub."));
                        current = next;
                        continue;
                    }
                    if (range && status == 200) throw new RangeUnavailable();
                    if (range) {
                        string want = String.Format(CultureInfo.InvariantCulture, "bytes {0}-{1}/{2}",
                            offset, offset+count-1, size);
                        Check.Require(status == 206 && rsp.Headers["Content-Range"] == want,
                            Words.Text("받은 파일 구간이 일치하지 않습니다. 다시 시도하세요.","Download range mismatch. Try again."));
                    } else Check.Require(status == 200, Words.Text("GitHub에서 파일을 받지 못했습니다.","Could not download from GitHub."));
                    if (rsp.ContentLength >= 0)
                        Check.Require(feed ? rsp.ContentLength <= count : rsp.ContentLength == count,
                            Words.Text("파일 크기가 배포 정보와 다릅니다.","File size differs from the release."));
                    using (Stream input = rsp.GetResponseStream()) {
                        byte[] buffer = new byte[128*1024];
                        long received = 0;
                        while (received < count) {
                            stop.ThrowIfCancellationRequested();
                            int n = input.Read(buffer, 0, (int)Math.Min(count-received, buffer.Length));
                            if (n == 0) break;
                            output.Write(buffer, 0, n);
                            received += n;
                            if (progress != null) progress(n);
                        }
                        if (feed) Check.Index(received < count);
                        else if (received != count) throw new EndOfStreamException();
                    }
                    return;
                }
            }
            throw new UpdateError(Words.Text("다운로드 경로가 너무 많이 바뀌었습니다.","Too many redirects."));
        }
        internal static Feed Latest(CancellationToken stop) {
            using (var data = new MemoryStream()) {
                new PublicGitHub(Channel, 0).Transfer(0, Feed.Limit, data, null, stop);
                return Feed.Parse(data.ToArray());
            }
        }
    }
}

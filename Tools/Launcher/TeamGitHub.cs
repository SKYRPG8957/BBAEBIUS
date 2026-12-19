using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Threading;

namespace Bbaebius {
    // GitHub CLI owns all authentication and the browser sign-in. The
    // launcher consumes the response body of one repository asset only.
    internal sealed class TeamGitHub : ISource {
        const string Tool = "https://github.com/cli/cli/releases/download/v2.108.0/gh_2.108.0_windows_amd64.zip";
        const int ToolSize = 15420133;
        const string ToolDigest = "fbf16c540c4c167fd0b55da15e52cd62ee47a36bdb54e3092583699eff301ef7";
        const int ExeSize = 42445624;
        const string ExeDigest = "0f91a3524706cd8dd4842ba269d972952683e5380dbf73c86330195e7a6e8cab";
        static readonly string Builtin = Path.Combine(Environment.GetFolderPath(
            Environment.SpecialFolder.ProgramFiles), "GitHub CLI", "gh.exe");
        static readonly string Private = Path.Combine(Files.Home, "GitHub", "2.108.0", "gh.exe");
        readonly long id, size;
        string tool;
        internal TeamGitHub(Feed index) { id=index.GameAsset; size=index.ZipSize; }

        static string Available(CancellationToken stop) {
            if (File.Exists(Builtin)) return Builtin;
            return Check.FileMatches(Private, ExeSize, ExeDigest, stop) ? Private : null;
        }
        static string InstallTool(CancellationToken stop) {
            string dir = Files.Folder(Path.GetDirectoryName(Private));
            using (var buffer = new MemoryStream(ToolSize)) {
                new PublicGitHub(Tool, ToolSize).Transfer(0, ToolSize, buffer, null, stop);
                buffer.Position = 0;
                Check.Require(Check.Digest(buffer, stop, null) == ToolDigest, "로그인 도구의 파일 검증에 실패했습니다.");
                buffer.Position = 0;
                using (var zip = new ZipArchive(buffer, ZipArchiveMode.Read)) {
                    foreach (var name in new [] {"LICENSE","bin/gh.exe"}) {
                        var entry = zip.GetEntry(name);
                        Check.Index(entry != null && entry.Length <= ExeSize);
                        using (var src = entry.Open())
                        using (var dest = new MemoryStream()) {
                            src.CopyTo(dest);
                            Files.Write(Path.Combine(dir, Path.GetFileName(name)), dest.ToArray(), null);
                        }
                    }
                }
            }
            var tool = Available(stop);
            Check.Require(tool != null, "GitHub CLI 설치를 확인하세요.");
            return tool;
        }
        internal static void SignIn(Action<string> status, CancellationToken stop) {
            string path = Available(stop);
            if (path == null) {
                status("GitHub CLI를 준비하고 있습니다.");
                path = InstallTool(stop);
            }
            status("GitHub 창에서 로그인을 마쳐 주세요.");
            var info = new ProcessStartInfo(path,
                "auth login --hostname github.com --git-protocol https --web --skip-ssh-key") {
                WorkingDirectory = Files.Home, UseShellExecute=true, WindowStyle=ProcessWindowStyle.Normal
            };
            using (var p = Process.Start(info)) {
                while (!p.WaitForExit(250)) stop.ThrowIfCancellationRequested();
                if (p.ExitCode != 0) throw new AccessNeeded();
            }
        }

        public void Transfer(long offset, long count, Stream output, Action<int> progress, CancellationToken stop) {
            if (tool == null) tool = Available(stop);
            if (tool == null) throw new AccessNeeded();
            Check.Index(offset >= 0 && count > 0 && offset <= size - count);
            bool range = offset != 0 || count != size;
            string args = "api --hostname github.com --method GET -H \"Accept: application/octet-stream\" ";
            if (range) args += String.Format(CultureInfo.InvariantCulture,
                "-H \"Range: bytes={0}-{1}\" ", offset, offset+count-1);
            args += "/repos/SKYRPG8957/BBAEBIUS/releases/assets/" + id.ToString(CultureInfo.InvariantCulture);
            var info = new ProcessStartInfo(tool,args) {
                WorkingDirectory = Files.Folder(Files.Home), UseShellExecute=false,
                CreateNoWindow=true, RedirectStandardOutput=true, RedirectStandardError=true,
                RedirectStandardInput=true
            };
            info.EnvironmentVariables["GH_NO_UPDATE_NOTIFIER"]="1";
            info.EnvironmentVariables["GH_PROMPT_DISABLED"]="1";
            using (var p = Process.Start(info)) {
                p.StandardInput.Close();
                bool denied = false;
                p.ErrorDataReceived += delegate(object sender, DataReceivedEventArgs e) {
                    string s = e.Data ?? "";
                    if (s.Contains("401") || s.Contains("403") || s.Contains("404") ||
                        s.Contains("auth login") || s.Contains("not logged")) denied = true;
                };
                p.BeginErrorReadLine();
                long start = output.Position, done = 0;
                using (Stream stream = p.StandardOutput.BaseStream) {
                    var buf = new byte[128 * 1024];
                    int n;
                    while ((n=stream.Read(buf,0,buf.Length)) != 0) {
                        stop.ThrowIfCancellationRequested();
                        if (done+n > count) throw new RangeUnavailable();
                        output.Write(buf,0,n);
                        done += n;
                        progress(n);
                    }
                }
                p.WaitForExit();
                stop.ThrowIfCancellationRequested();
                if (p.ExitCode != 0 || done != count) {
                    if (denied || done < 1024) {
                        output.SetLength(start);
                        if (denied) throw new AccessNeeded();
                    }
                    throw new EndOfStreamException();
                }
            }
        }
    }
}

using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;

namespace Bbaebius {
    internal sealed class UpdateError : Exception {
        internal UpdateError(string message) : base(message) {}
    }

    internal static class Check {
        internal static void Require(bool valid, string reason) {
            if (!valid) throw new UpdateError(reason);
        }
        internal static void Index(bool valid) {
            Require(valid, Words.Text("배포 정보가 올바르지 않습니다. 기존 설치를 유지합니다.","Invalid release. Keeping current install."));
        }
        internal static string Hex(byte[] data) {
            return BitConverter.ToString(data).Replace("-", "").ToLowerInvariant();
        }
        internal static string Digest(Stream stream, CancellationToken stop, Action<int> count) {
            var buf = new byte[256 * 1024];
            using (var hash = SHA256.Create()) {
                int n;
                while ((n = stream.Read(buf, 0, buf.Length)) != 0) {
                    stop.ThrowIfCancellationRequested();
                    hash.TransformBlock(buf, 0, n, null, 0);
                    if (count != null) count(n);
                }
                hash.TransformFinalBlock(buf, 0, 0);
                return Hex(hash.Hash);
            }
        }
        internal static bool FileMatches(string path, long bytes, string expected, CancellationToken stop) {
            if (!File.Exists(path)) return false;
            Files.Plain(path);
            using (var f = File.OpenRead(path))
                return f.Length == bytes && Digest(f, stop, null) == expected;
        }
        internal static string Relative(string name) {
            Index(name.Length > 0 && name.Length <= 180);
            foreach (string part in name.Split('/')) {
                Index(Regex.IsMatch(part, @"\A[a-zA-Z가-힣0-9._ +()\-]+\z")
                    && part.Trim() == part && !part.EndsWith(".", StringComparison.Ordinal)
                    && !Regex.IsMatch(part.Split('.')[0].TrimEnd().ToUpperInvariant(),
                        @"\A(CON|AUX|NUL|PRN|COM[0-9]|LPT[0-9]|SAVED)\z"));
            }
            return name.Replace('/', Path.DirectorySeparatorChar);
        }
    }

    internal sealed class GameFile {
        internal string Name, Hash;
        internal long Size, Offset, Packed;
        internal bool Deflated;
        internal bool Executable {
            get {
                string ext = Path.GetExtension(Name).ToLowerInvariant();
                return ext == ".exe" || ext == ".dll" || ext == ".msi";
            }
        }
    }

    // The release channel, byte ranges, file names and checksums are covered by a
    // single publisher signature. No commands, URLs or scripts come from the feed.
    internal sealed class Feed {
        internal const string Entry = "BBAEBIUS.exe";
        internal const string Engine = @"BBAEBIUS\Binaries\Win64\BBAEBIUS-Win64-Shipping.exe";
        internal const string GameData = @"BBAEBIUS\Content\Paks\BBAEBIUS-Windows.ucas";
        internal const int Limit = 132000;
        internal long Serial, GameAsset, ZipSize, InstalledSize;
        internal string Label, ZipHash, AppHash;
        internal long AppBuild, AppAsset, AppSize;
        internal bool Legacy;
        internal byte[] Signed;
        internal readonly List<GameFile> Files = new List<GameFile>();

        static long Number(string s, long max) {
            long n;
            Check.Index(long.TryParse(s, NumberStyles.None, CultureInfo.InvariantCulture, out n)
                && n > 0 && n <= max);
            return n;
        }
        static string Sha(string s) {
            Check.Index(Regex.IsMatch(s, @"\A[a-f0-9]{64}\z"));
            return s;
        }

        static bool Authenticated(byte[] data, int start, byte[] signature) {
            using (var reader = new StreamReader(Assembly.GetExecutingAssembly().GetManifestResourceStream("PublisherKey"))) {
                byte[] blob = Convert.FromBase64String(reader.ReadToEnd().Trim());
                using (var key = CngKey.Import(blob, CngKeyBlobFormat.GenericPublicBlob))
                using (var rsa = new RSACng(key))
                    return rsa.VerifyData(data, start, data.Length - start, signature,
                        HashAlgorithmName.SHA256, RSASignaturePadding.Pkcs1);
            }
        }

        internal static Feed Parse(byte[] bytes) {
            Check.Index(bytes.Length < Limit);
            int p = Array.IndexOf(bytes, (byte)10);
            Check.Index(p == 512);
            string header = Encoding.ASCII.GetString(bytes, 0, p);
            Check.Index(Regex.IsMatch(header, @"\A[A-Za-z0-9+/]{512}\z"));
            Check.Require(Authenticated(bytes, p+1, Convert.FromBase64String(header)),
                Words.Text("업데이트 서명을 확인할 수 없습니다. 내려받기를 중단했습니다.","Cannot verify update signature. Download stopped."));
            string payload = new UTF8Encoding(false, true).GetString(bytes, p+1, bytes.Length-p-1);
            var feed = ReadVerified(payload);
            feed.Signed = bytes;
            return feed;
        }

#if CHECKS
        internal static Feed Fixture(string payload) { return ReadVerified(payload); }
#endif
        static Feed ReadVerified(string payload) {
            string[] lines = payload.Split('\n');
            Check.Index(lines.Length >= 8 && lines.Length <= 1028 && lines[0] == "BBAEBIUS-WIN64/1"
                && lines[lines.Length-1] == "");
            string[] game = lines[1].Split('\t'), app = lines[2].Split('\t');
            Check.Index(game.Length == 6 && app.Length == 4 && Regex.IsMatch(game[1], @"\A[1-9][0-9]{0,2}\.[0-9]{1,3}\.[0-9]{1,3}\z")
                && (game[5] == "team" || game[5] == "public"));
            var f = new Feed {
                Serial = Number(game[0], long.MaxValue), Label = game[1], GameAsset = Number(game[2], long.MaxValue),
                ZipSize = Number(game[3], 2147483648L), ZipHash = Sha(game[4]), Legacy = game[5] == "team",
                AppBuild = Number(app[0], int.MaxValue), AppAsset = Number(app[1], long.MaxValue),
                AppSize = Number(app[2], 9999999), AppHash = Sha(app[3])
            };
            var names = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            long cursor = 0;
            for (int i=3; i<lines.Length-1; i++) {
                string[] parts = lines[i].Split('\t');
                Check.Index(parts.Length == 6 && (parts[4] == "8" || parts[4] == "0"));
                var file = new GameFile {
                    Hash = Sha(parts[0]), Size = Number(parts[1], 4L << 30),
                    Offset = Number(parts[2], f.ZipSize), Packed = Number(parts[3], f.ZipSize),
                    Deflated = parts[4] == "8", Name = Check.Relative(parts[5])
                };
                Check.Index(names.Add(file.Name) && file.Offset >= cursor &&
                    file.Offset + file.Packed <= f.ZipSize && (file.Deflated || file.Size == file.Packed));
                cursor = file.Offset + file.Packed;
                f.InstalledSize += file.Size;
                Check.Index(f.InstalledSize <= (8L << 30));
                f.Files.Add(file);
            }
            Check.Index(names.Contains(Entry) && names.Contains(Engine)
                && names.Contains(GameData) && names.Contains("Build.txt"));
            return f;
        }

        internal static Feed FromDisk(string path) {
            FilesGuard(path);
            return Parse(File.ReadAllBytes(path));
        }
        static void FilesGuard(string path) {
            Bbaebius.Files.Plain(path);
            Check.Index(new FileInfo(path).Length < Limit);
        }
    }
}

using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;

namespace Bbaebius {
    internal static class Files {
        internal static readonly string Home = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "BBAEBIUS", "Launcher");
        internal static readonly string Channel = Path.Combine(Home, "verified.feed");
        internal const string Executable = "BBAEBIUS-Launcher.exe";

        internal static void Plain(string path) {
            string p = Path.GetFullPath(path);
            while (!string.IsNullOrEmpty(p)) {
                try {
                    Check.Require((File.GetAttributes(p) & FileAttributes.ReparsePoint) == 0,
                        Words.Text("연결된 폴더 대신 일반 로컬 폴더를 선택하세요.","Choose a local folder without links."));
                }
                catch (FileNotFoundException) {}
                catch (DirectoryNotFoundException) {}
                p = Path.GetDirectoryName(p);
            }
        }

        internal static string Folder(string path) {
            Plain(path);
            Directory.CreateDirectory(path);
            return path;
        }
        internal static void Write(string file, byte[] data, string backup) {
            Folder(Path.GetDirectoryName(file));
            Plain(file);
            if (backup != null) Plain(backup);
            string next = file + "." + Guid.NewGuid().ToString("N") + ".new";
            using (var stream = new FileStream(next, FileMode.CreateNew, FileAccess.Write, FileShare.None)) {
                stream.Write(data, 0, data.Length);
                stream.Flush(true);
            }
            try {
                if (File.Exists(file)) File.Replace(next, file, backup);
                else File.Move(next, file);
            } finally { if (File.Exists(next)) File.Delete(next); }
        }
        internal static string ReadText(string path, string fallback) {
            Plain(path);
            if (!File.Exists(path)) return fallback;
            Check.Require(new FileInfo(path).Length <= 2048, Words.Text("설치 위치 정보를 읽을 수 없습니다.","Cannot read installation path."));
            return File.ReadAllText(path).Trim();
        }
        internal static string Setting(string name) { return Path.Combine(Home, name + ".txt"); }
        internal static void Save(string name, string value) {
            Write(Setting(name), Encoding.UTF8.GetBytes(value), null);
        }
        internal static string Setting(string name, string fallback) { return ReadText(Setting(name), fallback); }
        internal static string LocalFolder(string path) {
            Check.Require(Regex.IsMatch(path, @"\A[A-Za-z]:\\") && Path.GetFullPath(path) == path &&
                path.Length < 120 && Path.GetPathRoot(path) != path && path.IndexOf(':', 2) == -1,
                Words.Text("경로가 짧은 로컬 드라이브 폴더를 선택하세요.","Choose a shorter local path."));
            Plain(path);
            return path;
        }
        internal static Feed SavedFeed() {
            try { return File.Exists(Channel) ? Feed.FromDisk(Channel) : null; }
            catch (Exception) { return null; }
        }
        internal static Feed Accept(Feed incoming, Feed current) {
            if (current != null) {
                Check.Require(incoming.Serial >= current.Serial && incoming.AppBuild >= current.AppBuild &&
                    (incoming.AppBuild != current.AppBuild || incoming.AppHash == current.AppHash) &&
                    (incoming.Serial != current.Serial || incoming.ZipHash == current.ZipHash),
                    Words.Text("이전 배포 정보가 도착해 현재 설치를 유지합니다.","Outdated release data. Keeping current install."));
            }
            Write(Channel, incoming.Signed, null);
            return incoming;
        }
        internal static void Space(string directory, long need) {
            var disk = new DriveInfo(Path.GetPathRoot(directory));
            Check.Require(disk.AvailableFreeSpace > need + 128L*1024*1024,
                String.Format(CultureInfo.InvariantCulture, Words.Text("설치할 드라이브에 {0:F1} GB 이상을 확보하세요.","Free at least {0:F1} GB on the destination drive."),
                    (need+210000000)/1e9));
        }
    }

    internal sealed class Installation {
        internal string DirectoryName, Slot;
        internal Feed Index;
        internal string PathFor(GameFile file) { return Path.Combine(DirectoryName, file.Name); }
        internal string StartFile { get { return Path.Combine(DirectoryName, Feed.Entry); } }
        internal bool Matches(bool all, CancellationToken stop) {
            foreach (var file in Index.Files) {
                stop.ThrowIfCancellationRequested();
                string p = PathFor(file);
                if (!File.Exists(p) || new FileInfo(p).Length != file.Size) return false;
                Files.Plain(p);
                if ((all || file.Executable) && !Check.FileMatches(p, file.Size, file.Hash, stop)) return false;
            }
            return true;
        }
    }

    internal sealed class Library {
        internal readonly string Root;
        internal Library(string root) { Root = Files.LocalFolder(root); }
        internal static Library Default() {
            return new Library(Files.Setting("location", Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "BBAEBIUS", "Game")));
        }
        internal string Cache {
            get { return Files.Folder(Path.Combine(Root, "cache")); }
        }
        string SlotFile(bool previous) { return Path.Combine(Root, previous ? "previous.slot" : "active.slot"); }
        internal Installation Open(bool previous) {
            try {
                string slot = Files.ReadText(SlotFile(previous), "");
                if (!Regex.IsMatch(slot, @"\A[0-9a-f]{16}-[0-9a-f]{12}\z")) return null;
                string folder = Path.Combine(Root, "builds", slot);
                Feed feed = Feed.FromDisk(Path.Combine(folder, "install.feed"));
                if (!slot.StartsWith(feed.ZipHash.Substring(0,16), StringComparison.Ordinal)) return null;
                return new Installation { Slot = slot, DirectoryName = folder, Index = feed };
            } catch (Exception) { return null; }
        }

        internal string Prepare(Feed feed) {
            string stage = Files.Folder(Path.Combine(Root, "pending", feed.ZipHash.Substring(0,16)));
            foreach (var file in feed.Files) {
                string full = Path.Combine(stage, file.Name);
                Check.Require(full.Length < 244, Words.Text("설치 경로가 깁니다. 드라이브 바로 아래 폴더를 선택하세요.","Path too long. Choose a top-level folder."));
                Files.Plain(full);
            }
            return stage;
        }
        static readonly string[] Records = {
            "ArenaRecord.txt", "ArenaVeteran.txt", "StoryRecord.txt", "StoryVeteran.txt",
            "EndlessRecord.txt", "EndlessVeteran.txt", @"Config\Windows\GameUserSettings.ini"
        };
        static void CopyRecords(Installation old, string stage) {
            if (old == null) return;
            foreach (var name in Records) {
                string relative = Path.Combine("BBAEBIUS", "Saved", name);
                string from = Path.Combine(old.DirectoryName, relative);
                if (!File.Exists(from)) continue;
                Files.Plain(from);
                string to = Path.Combine(stage, relative);
                Files.Folder(Path.GetDirectoryName(to));
                Files.Plain(to);
                File.Copy(from, to, true);
            }
        }

        internal void ResetActivation(string stage,Feed incoming) {
            string receipt=Path.Combine(stage,"install.feed");
            if (!File.Exists(receipt)) return;
            Check.Index(Feed.FromDisk(receipt).ZipHash==incoming.ZipHash);
            foreach (var name in Records) {
                string p=Path.Combine(stage,"BBAEBIUS","Saved",name);
                Files.Plain(p);
                if(File.Exists(p)) File.Delete(p);
            }
            File.Delete(receipt);
        }
        // All writes before the pointer swap are to an inactive directory.
        internal Installation Activate(Feed feed, string stage, Installation active) {
            Files.Write(Path.Combine(stage, "install.feed"), feed.Signed, null);
            CopyRecords(active, stage);
            string slot = feed.ZipHash.Substring(0,16) + "-" + Guid.NewGuid().ToString("N").Substring(0,12);
            string folder = Path.Combine(Files.Folder(Path.Combine(Root, "builds")), slot);
            Installation expired = Open(true);
            Directory.Move(stage, folder);
            Files.Write(SlotFile(false), Encoding.ASCII.GetBytes(slot), SlotFile(true));
            // Clear only a superseded release's known payload. Never delete a
            // user directory, its save records, or unrelated content.
            if (expired != null && active != null && expired.Slot != active.Slot && expired.Slot != slot)
                Retire(expired);
            return new Installation { DirectoryName=folder, Slot=slot, Index=feed };
        }

        static void Retire(Installation expired) {
            try {
                foreach (var f in expired.Index.Files) {
                    string path = expired.PathFor(f);
                    if (Check.FileMatches(path, f.Size, f.Hash, CancellationToken.None)) File.Delete(path);
                }
                string record = Path.Combine(expired.DirectoryName, "install.feed");
                Files.Plain(record);
                File.Delete(record);
            } catch (Exception) { /* An older version may still be open. */ }
        }
    }
}

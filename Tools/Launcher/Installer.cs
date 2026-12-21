using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Threading;

namespace Bbaebius {
    internal sealed class Installer {
        internal delegate void Progress(string label, long done, long total, bool network);
        readonly Library library;
        readonly Feed target;
        readonly ISource source;
        readonly Progress report;
        readonly CancellationToken stop;
        readonly Stopwatch clock = new Stopwatch();
        internal Installer(Library install, Feed update, ISource download, Progress callback, CancellationToken cancel) {
            library=install; target=update; source=download; report=callback; stop=cancel;
        }
        void Show(string text, long value, long total, bool net, bool force=false) {
            if (force || value == total || !clock.IsRunning || clock.ElapsedMilliseconds >= 90) {
                clock.Restart();
                report(text,value,total,net);
            }
        }
        // Resume only a range of the exact same signed archive. A server that
        // ignores Range causes a clean full-file fallback, never an append.
        internal static void Receive(ISource src, string path, long offset, long length,
                                     Action<long> count, CancellationToken cancel) {
            Files.Plain(path);
            using (var f = new FileStream(path, FileMode.OpenOrCreate, FileAccess.Write, FileShare.None, 131072)) {
                if (f.Length > length) f.SetLength(0);
                for (int attempt=0; f.Length < length; attempt++) {
                    cancel.ThrowIfCancellationRequested();
                    f.Position=f.Length;
                    count(f.Length);
                    long before=f.Length;
                    try {
                        src.Transfer(offset+before, length-before, f, delegate(int n){ count(f.Position); }, cancel);
                        f.Flush(true);
                        if (f.Length != length) throw new EndOfStreamException();
                    } catch (Exception ex) {
                        cancel.ThrowIfCancellationRequested();
                        if (ex is RangeUnavailable && before != 0 && attempt < 2) {
                            f.SetLength(0); continue;
                        }
                        if (attempt>=2 || (!(ex is IOException) && !(ex is WebException))) throw;
                        cancel.WaitHandle.WaitOne(650*(attempt+1));
                    }
                }
            }
        }
        void VerifyZip(string zip) {
            Files.Plain(zip);
            long n=0;
            Show(Words.Text("압축 파일 확인 중","Checking archive"), 0,target.ZipSize,false,true);
            using(var f=File.OpenRead(zip)) {
                Check.Require(f.Length==target.ZipSize && Check.Digest(f,stop,delegate(int add) {
                    n+=add; Show(Words.Text("압축 파일 확인 중","Checking archive"),n,target.ZipSize,false);
                })==target.ZipHash, Words.Text("원본 ZIP과 다릅니다. 다시 내려받아 주세요.","ZIP mismatch. Please download again."));
            }
        }
        // Offsets, output lengths and hashes come exclusively from the
        // verified index. Never materialize directory entries from a ZIP.
        void Extract(Stream src, GameFile file, string dest, Action<int> count, bool compressed) {
            Files.Folder(Path.GetDirectoryName(dest));
            Files.Plain(dest);
            string work = dest+".new";
            Files.Plain(work);
            if (File.Exists(work)) File.Delete(work);
            try {
                using (var zip = compressed && file.Deflated ? new DeflateStream(src,CompressionMode.Decompress,true) : null)
                using (var output = new FileStream(work,FileMode.CreateNew,FileAccess.Write,FileShare.None,262144))
                using (var sha = System.Security.Cryptography.SHA256.Create()) {
                    Stream input = zip ?? src;
                    var buf = new byte[262144];
                    long left=file.Size;
                    while(left>0) {
                        stop.ThrowIfCancellationRequested();
                        int n=input.Read(buf,0,(int)Math.Min(buf.Length,left));
                        if(n==0) throw new InvalidDataException();
                        output.Write(buf,0,n);
                        sha.TransformBlock(buf,0,n,null,0);
                        left-=n;
                        count(n);
                    }
                    sha.TransformFinalBlock(buf,0,0);
                    Check.Require(Check.Hex(sha.Hash)==file.Hash,Words.Text("파일 검증에 실패했습니다. 기존 설치는 유지됩니다.","Verification failed. Current install kept."));
                    output.Flush(true);
                }
                if(File.Exists(dest)) File.Delete(dest);
                File.Move(work,dest);
            } finally { if(File.Exists(work)) File.Delete(work); }
        }
        string Chunk(GameFile f) {
            return Path.Combine(library.Cache,target.ZipHash.Substring(0,16)+"-"+f.Offset+".part");
        }
        void Delta(string stage, List<GameFile> missing, long total) {
            long done=0;
            foreach(var f in missing) {
                string part=Chunk(f);
                Receive(source,part,f.Offset,f.Packed,delegate(long pos) {
                    Show(Words.Text("변경 파일 받는 중","Downloading changes"),done+pos,total,true);
                },stop);
                stop.ThrowIfCancellationRequested();
                try {
                    using(var src=File.OpenRead(part))
                        Extract(src,f,Path.Combine(stage,f.Name),delegate(int n){},true);
                } finally {
                    if (!stop.IsCancellationRequested) File.Delete(part);
                }
                done+=f.Packed;
            }
        }
        void Full(string stage, List<GameFile> missing, string imported) {
            string zip=imported ?? Path.Combine(library.Cache,target.ZipHash.Substring(0,16)+".zip.part");
            if(imported==null) Receive(source,zip,0,target.ZipSize,delegate(long n) {
                Show(Words.Text("게임 다운로드 중","Downloading game"),n,target.ZipSize,true);
            },stop);
            try { VerifyZip(zip); }
            catch (UpdateError) { if (imported==null) File.Delete(zip); throw; }
            long done=0,total=0;
            foreach(var file in missing) total+=file.Size;
            using(var src=File.OpenRead(zip)) {
                foreach(var file in missing) {
                    src.Position=file.Offset;
                    Extract(src,file,Path.Combine(stage,file.Name),delegate(int n) {
                        done+=n; Show(Words.Text("게임 설치 중","Installing game"),done,total,false);
                    }, true);
                }
            }
            if (imported==null) File.Delete(zip);
        }
        internal Installation Run(Installation current, string imported, bool repair) {
            string stage=library.Prepare(target);
            long size=0, bytes=0, examined=0;
            var required=new List<GameFile>();
            var reuse=new List<GameFile>();
            Show(Words.Text("설치 파일 확인 중","Checking files"),0,target.InstalledSize,false,true);
            foreach(var f in target.Files) {
                stop.ThrowIfCancellationRequested();
                string path=Path.Combine(stage,f.Name);
                if(!Check.FileMatches(path,f.Size,f.Hash,stop)) {
                    size+=f.Size;
                    if(current!=null && Check.FileMatches(current.PathFor(f),f.Size,f.Hash,stop)) reuse.Add(f);
                    else { required.Add(f); bytes+=f.Packed; }
                }
                examined+=f.Size;
                Show(Words.Text("설치 파일 확인 중","Checking files"),examined,target.InstalledSize,false);
            }
            if(repair && current!=null && current.Index.ZipHash==target.ZipHash &&
                reuse.Count==target.Files.Count) return current;
            bool delta=imported==null && current!=null && bytes<target.ZipSize*3/4 && required.Count<=20;
            if(imported==null && required.Count>0 && !delta){
                var part=new FileInfo(Path.Combine(library.Cache,target.ZipHash.Substring(0,16)+".zip.part"));
                bytes=Math.Max(0,target.ZipSize-(part.Exists ? part.Length : 0));
            }
            Files.Space(stage,size+(imported==null?bytes:0));
            if(required.Count!=0) {
                if(delta) {
                    try { Delta(stage,required,bytes); }
                    catch(RangeUnavailable) {
                        Files.Space(stage,size+target.ZipSize);
                        Full(stage,required,null);
                    }
                } else Full(stage,required,imported);
            }
            long copied=0, total=0;
            foreach(var f in reuse) total+=f.Size;
            foreach(var f in reuse) {
                using(var input=File.OpenRead(current.PathFor(f)))
                    Extract(input,f,Path.Combine(stage,f.Name),delegate(int n) {
                        copied+=n; Show(Words.Text("기존 파일 옮기는 중","Moving existing files"),copied,total,false);
                    },false);
            }
            stop.ThrowIfCancellationRequested();
            var expected = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            foreach(var f in target.Files) expected.Add(Path.Combine(stage,f.Name));
            // A previous shutdown between verification and activation can
            // leave just the signed receipt and copied save records.
            library.ResetActivation(stage,target);
            VerifyTree(stage,expected);
            Check.Require(expected.Count==0,Words.Text("설치 파일이 누락되었습니다.","Missing installation files."));
            stop.ThrowIfCancellationRequested();
            return library.Activate(target,stage,current);
        }
        static void VerifyTree(string folder,HashSet<string> expected) {
            foreach(var p in Directory.EnumerateFileSystemEntries(folder)) {
                Files.Plain(p);
                if (Directory.Exists(p)) VerifyTree(p,expected);
                else Check.Require(expected.Remove(p), Words.Text("설치 대기 폴더에서 예상하지 못한 파일을 발견했습니다.","Unexpected file in staging folder."));
            }
        }
    }
}

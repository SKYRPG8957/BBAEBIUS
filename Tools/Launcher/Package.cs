using System;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

namespace Bbaebius {
    // The signed launcher includes the public data key. It grants no access
    // to archives from older, restricted releases.
    internal static class PublicPack {
        internal static readonly byte[] Key=Read();
        static byte[] Read() {
            using(var resource=Assembly.GetExecutingAssembly().GetManifestResourceStream("PublicPack")) {
                Check.Index(resource!=null && resource.Length==32);
                using (var r=new BinaryReader(resource)) return r.ReadBytes(32);
            }
        }
    }

    // Windows CNG owns the AES-GCM implementation. Each independent 1 MiB
    // record is authenticated against the signed ZIP identity, offset and size.
    internal sealed class Gcm : IDisposable {
        [StructLayout(LayoutKind.Sequential)]
        struct AuthData {
            internal int Size, Version;
            internal IntPtr Nonce;
            internal int NonceLength;
            internal IntPtr Aad;
            internal int AadLength;
            internal IntPtr Tag;
            internal int TagLength;
            internal IntPtr Mac;
            internal int MacLength, AadUsed;
            internal ulong DataUsed;
            internal int Flags;
        }
        [DllImport("bcrypt.dll",CharSet=CharSet.Unicode)]
        static extern int BCryptOpenAlgorithmProvider(out IntPtr handle,string alg,string provider,int flags);
        [DllImport("bcrypt.dll",CharSet=CharSet.Unicode)]
        static extern int BCryptSetProperty(IntPtr handle,string name,byte[] value,int length,int flags);
        [DllImport("bcrypt.dll")]
        static extern int BCryptGenerateSymmetricKey(IntPtr alg,out IntPtr key,IntPtr obj,int objSize,
            byte[] secret,int secretSize,int flags);
        [DllImport("bcrypt.dll")]
        static extern int BCryptDecrypt(IntPtr key,IntPtr src,int size,ref AuthData auth,
            IntPtr iv,int ivLength,[Out] byte[] dest,int capacity,out int count,int flags);
        [DllImport("bcrypt.dll")]
        static extern int BCryptDestroyKey(IntPtr key);
        [DllImport("bcrypt.dll")]
        static extern int BCryptCloseAlgorithmProvider(IntPtr alg,int flags);

        IntPtr alg, key;
        internal Gcm(byte[] secret) {
            Check.Index(secret!=null && secret.Length==32);
            try{
                Check.Index(BCryptOpenAlgorithmProvider(out alg,"AES",null,0)==0);
                var mode=Encoding.Unicode.GetBytes("ChainingModeGCM\0");
                Check.Index(BCryptSetProperty(alg,"ChainingMode",mode,mode.Length,0)==0);
                Check.Index(BCryptGenerateSymmetricKey(alg,out key,IntPtr.Zero,0,secret,secret.Length,0)==0);
            }catch{Dispose();throw;}
        }
        public void Dispose() {
            if(key!=IntPtr.Zero){BCryptDestroyKey(key);key=IntPtr.Zero;}
            if(alg!=IntPtr.Zero){BCryptCloseAlgorithmProvider(alg,0);alg=IntPtr.Zero;}
        }
        internal void Open(byte[] record,byte[] output,int size,string hash,long start) {
            var aad=Encoding.ASCII.GetBytes(String.Format(CultureInfo.InvariantCulture,
                "BBAEBIUS-AESGCM-1|{0}|{1}|{2}",hash,start,size));
            var bytes=GCHandle.Alloc(record,GCHandleType.Pinned);
            var context=GCHandle.Alloc(aad,GCHandleType.Pinned);
            try {
                IntPtr src=bytes.AddrOfPinnedObject();
                var info=new AuthData{
                    Size=Marshal.SizeOf(typeof(AuthData)), Version=1, Nonce=src, NonceLength=12,
                    Tag=IntPtr.Add(src,12), TagLength=16,
                    Aad=context.AddrOfPinnedObject(), AadLength=aad.Length
                };
                int n;
                int result=BCryptDecrypt(key,IntPtr.Add(src,28),size,ref info,IntPtr.Zero,0,
                    output,size,out n,0);
                Check.Require(result==0 && n==size,
                    Words.Text("설치 파일 검증에 실패했습니다. 업데이트를 다시 시도하세요.","Verification failed. Try updating again."));
            } finally {
                bytes.Free();context.Free();
            }
        }
    }

    internal sealed class PackSource : ISource {
        internal const int Chunk=1048576, Overhead=28;
        readonly Feed feed;
        readonly ISource remote;
        internal static long Stored(long bytes) {
            return bytes+((bytes+Chunk-1)/Chunk)*Overhead;
        }
        internal PackSource(Feed index) : this(index, new PublicGitHub(
            PublicGitHub.Repo+"/releases/download/game-v"+index.Label+"/BBAEBIUS-Win64.bbpack",Stored(index.ZipSize))) {}
        internal PackSource(Feed index, ISource source) { feed=index;remote=source; }
        public void Transfer(long offset,long count,Stream output,Action<int> progress,CancellationToken stop) {
            Check.Index(offset>=0 && count>0 && count<=feed.ZipSize-offset);
            long aligned=offset-offset%Chunk;
            long start=aligned+aligned/Chunk*Overhead;
            long end=Stored(Math.Min(feed.ZipSize, ((offset+count+Chunk-1)/Chunk)*Chunk));
            Check.Require(!feed.Legacy && feed.AppBuild>=3, Words.Text("새 배포 정보가 도착하지 않았습니다. 잠시 후 다시 확인하세요.","No new release data yet. Try again shortly."));
            using(var stream=new Blocks(feed,aligned,offset,count,output,progress,stop)) {
                remote.Transfer(start,end-start,stream,null,stop);
                Check.Require(stream.Complete,Words.Text("본편의 마지막 파일 구간을 확인할 수 없습니다.","Cannot verify the last game chunk."));
            }
        }
        sealed class Blocks : Stream {
            readonly Feed feed;
            readonly long first, end;
            readonly Stream dst;
            readonly Action<int> progress;
            readonly CancellationToken stop;
            readonly Gcm cipher;
            long offset;
            int used;
            readonly byte[] packet=new byte[Chunk+Overhead], plain=new byte[Chunk];
            internal Blocks(Feed index,long start,long from,long count,Stream dest,Action<int> report,CancellationToken token){
                feed=index;offset=start;first=from;end=from+count;dst=dest;progress=report;stop=token;
                cipher=new Gcm(PublicPack.Key);
            }
            internal bool Complete { get{return used==0 && offset>=end;} }
            public override void Write(byte[] buffer,int index,int count) {
                while(count>0) {
                    stop.ThrowIfCancellationRequested();
                    Check.Index(offset<end);
                    int size=(int)Math.Min(Chunk,feed.ZipSize-offset);
                    int n=Math.Min(count,size+Overhead-used);
                    Buffer.BlockCopy(buffer,index,packet,used,n);
                    count-=n;index+=n;used+=n;
                    if(used!=size+Overhead)continue;
                    cipher.Open(packet,plain,size,feed.ZipHash,offset);
                    int skip=(int)Math.Max(0,first-offset);
                    int take=(int)Math.Min(size,end-offset)-skip;
                    dst.Write(plain,skip,take);
                    if(progress!=null)progress(take);
                    offset+=size;used=0;
                }
            }
            protected override void Dispose(bool disposing){
                if(disposing){cipher.Dispose();Array.Clear(plain,0,plain.Length);}
                base.Dispose(disposing);
            }
            public override bool CanRead{get{return false;}}
            public override bool CanWrite{get{return true;}}
            public override bool CanSeek{get{return false;}}
            public override long Length{get{throw new NotSupportedException();}}
            public override long Position{get{throw new NotSupportedException();}set{throw new NotSupportedException();}}
            public override void Flush(){dst.Flush();}
            public override int Read(byte[] b,int o,int n){throw new NotSupportedException();}
            public override long Seek(long n,SeekOrigin origin){throw new NotSupportedException();}
            public override void SetLength(long n){throw new NotSupportedException();}
        }
    }
}

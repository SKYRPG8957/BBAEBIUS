using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Net;
using System.Threading;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace Bbaebius {
    internal sealed class Checks {
        static void Ensure(bool ok) { if(!ok) throw new Exception("launcher check failed"); }
        static void Reject(Action action) {
            try { action(); } catch (UpdateError) {return;}
            throw new Exception("unexpected acceptance");
        }
        sealed class FromDisk : ISource {
            internal string Zip;
            internal long Moved;
            public void Transfer(long offset,long bytes,Stream output,Action<int> progress,CancellationToken stop) {
                using(var input=File.OpenRead(Zip)) {
                    input.Position=offset;
                    var b=new byte[262144];
                    while(bytes>0) {
                        stop.ThrowIfCancellationRequested();
                        int n=input.Read(b,0,(int)Math.Min(bytes,b.Length));
                        if(n==0)throw new EndOfStreamException();
                        output.Write(b,0,n);
                        if(progress!=null)progress(n);
                        Moved+=n;
                        bytes-=n;
                    }
                }
            }
        }
        static void Modes() {
            Ensure(Adapters.IntelOnly(new[]{"Intel(R) UHD Graphics 620"}));
            Ensure(Adapters.IntelOnly(new[]{"Intel(R) Iris(R) Xe Graphics","Virtual Display"}));
            Ensure(Adapters.IntelOnly(new[]{"Intel(R) Arc(TM) 140V GPU"}));
            Ensure(!Adapters.IntelOnly(new[]{"Intel(R) UHD Graphics","NVIDIA GeForce RTX 4050 Laptop GPU"}));
            Ensure(!Adapters.IntelOnly(new[]{"AMD Radeon RX 7600","Intel HD Graphics 520"}));
            Ensure(!Adapters.IntelOnly(new[]{"Intel(R) Arc(TM) A770 Graphics"}));
            Ensure(!Adapters.IntelOnly(new string[0]));
            Ensure(Launcher.SelectMode("",true)==4&&Launcher.SelectMode("",false)==0);
            Ensure(Launcher.SelectMode("Default",true)==0&&Launcher.SelectMode("Laptop",true)==3);
            Ensure(Launcher.SelectMode("Lite",false)==4&&Launcher.SelectMode("garbage",true)==0);
            string flags=Launcher.Arguments(4);
            foreach(string arg in new[]{"-d3d11","-ngxdisable","-ArenaNoDLSS","-ArenaLite","-windowed","-ResX=1280","-ResY=720"})
                Ensure(Array.IndexOf(flags.Split(' '),arg)>=0);
            for(int i=0;i<4;i++)Ensure(!Launcher.Arguments(i).Contains("-ArenaLite"));
            Ensure(Launcher.Arguments(-1)=="" && Launcher.Arguments(5)=="");
        }
        static void Screens(string root) {
            var app=new Application();
            var window=new Launcher();
            foreach(int i in new int[]{0,1,2,3}) {
                window.Sample(i);
                window.View.Measure(new Size(1024,576));
                window.View.Arrange(new Rect(0,0,1024,576));
                window.View.UpdateLayout();
                var target=new RenderTargetBitmap(1024,576,96,96,PixelFormats.Pbgra32);
                target.Render(window.View);
                var encoder=new PngBitmapEncoder();
                encoder.Frames.Add(BitmapFrame.Create(target));
                using(var stream=File.Create(Path.Combine(root,"View"+i+".png")))encoder.Save(stream);
            }
            window.Close();
            app.Shutdown();
        }
        [STAThread]
        public static int Main(string[] args) {
            ServicePointManager.SecurityProtocol=SecurityProtocolType.Tls12;
            try {
                Modes();
                if (args.Length==1 && args[0]=="public") {
                    Ensure(PublicPack.Key.Length==32 && typeof(Launcher).Assembly.GetManifestResourceInfo("TeamPass")==null);
                    Console.WriteLine("Standard launcher, no private resource");
                    return 0;
                }
                if(args.Length==1&&(args[0]=="en-US"||args[0]=="ko-KR"||args[0]=="fr-FR")){
                    System.Threading.Thread.CurrentThread.CurrentUICulture=System.Globalization.CultureInfo.GetCultureInfo(args[0]);
                    Ensure(Words.English==(args[0]!="ko-KR"));
                    var pathUI=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,args[0]);
                    Directory.CreateDirectory(pathUI);
                    Screens(pathUI);
                    return 0;
                }
                if(args.Length==0){Screens(AppDomain.CurrentDomain.BaseDirectory);return 0;}
                foreach(string path in new[]{"/bad","../bad","c:foo","a/./bad","a\\..\\b","a/.","a/COM2.dat","Saved/x","a/PRN","a/aux .exe","a/b."})
                    Reject(delegate{Check.Relative(path);});
                Ensure(!PublicGitHub.Permitted(new Uri("https://github.com.attacker.example/x")));
                Ensure(!PublicGitHub.Permitted(new Uri("https://user@release-assets.githubusercontent.com/")));
                Ensure(PublicGitHub.Permitted(new Uri("https://release-assets.githubusercontent.com/test")));
                bool unsigned=args[0].EndsWith(".index");
                Feed feed=unsigned ? Feed.Fixture(File.ReadAllText(args[0])) :
                    args[0]=="online"?PublicGitHub.Latest(CancellationToken.None):Feed.FromDisk(args[0]);
                if(!unsigned) {
                    byte[] tamper=(byte[])feed.Signed.Clone(); tamper[tamper.Length-10]^=1;
                    Reject(delegate {Feed.Parse(tamper);});
                    Console.WriteLine("Signature OK. Modified index rejected.");
                } else feed.Signed=File.ReadAllBytes(args[0]);
                Console.WriteLine("Version {0}, {1} files, {2} bytes",feed.Label,feed.Files.Count,feed.InstalledSize);
                bool expect=args.Length>1 && args[1]=="expect";
                if(expect) {
                    Check.Require(args[0]=="online" && args.Length==3,"Usage: online expect <signed release feed>");
                    var candidate=Feed.FromDisk(args[2]);
                    Check.Require(!candidate.Legacy && feed.Signed.SequenceEqual(candidate.Signed),
                        String.Format("Public latest is {0} (#{1}), expected signed release {2} (#{3}). Check draft and Latest status.",
                            feed.Label,feed.Serial,candidate.Label,candidate.Serial));
                }
                if(args[0]=="online") {
                    var from=new PublicGitHub(PublicGitHub.Api+feed.AppAsset,feed.AppSize);
                    using(var buffer=new MemoryStream()){
                        from.Transfer(0,feed.AppSize,buffer,null,CancellationToken.None);
                        buffer.Position=0;
                        Ensure(Check.Digest(buffer,CancellationToken.None,null)==feed.AppHash);
                        Console.WriteLine("Public launcher asset roundtrip OK");
                    }
                }
                if(expect) {
                    Console.WriteLine("Public latest matches the signed release exactly.");
                    return 0;
                }
                if(args.Length<3)return 0;
                string root=Path.GetFullPath(args[2]);
                Ensure(!Directory.Exists(root));
                var lib=new Library(root);
                if(args[1]=="pack" || args[1].EndsWith(".bbpack")) {
                    bool localPack=args[1]!="pack";
                    var pack=localPack ? new PackSource(feed,new FromDisk {Zip=args[1]}) : new PackSource(feed);
                    if(localPack) {
                        using(var src=File.OpenRead(args[1]))
                        using(var gcm=new Gcm(PublicPack.Key)) {
                            var packet=new byte[PackSource.Chunk+PackSource.Overhead];
                            var plain=new byte[PackSource.Chunk];
                            Ensure(src.Read(packet,0,packet.Length)==packet.Length);
                            gcm.Open(packet,plain,plain.Length,feed.ZipHash,0);
                            Ensure(plain[0]==80 && plain[1]==75);
                            Reject(delegate{gcm.Open(packet,plain,plain.Length,feed.ZipHash,PackSource.Chunk);});
                            packet[137]^=1;
                            Reject(delegate{gcm.Open(packet,plain,plain.Length,feed.ZipHash,0);});
                            Console.WriteLine("Altered ciphertext and reordered chunks rejected");
                        }
                    }
                    if(args.Length>3 && args[3]=="verify") {
                        using(var hash=System.Security.Cryptography.SHA256.Create())
                        using(var sink=new System.Security.Cryptography.CryptoStream(Stream.Null,hash,System.Security.Cryptography.CryptoStreamMode.Write)) {
                            pack.Transfer(0,feed.ZipSize,sink,null,CancellationToken.None);
                            sink.FlushFinalBlock();
                            Ensure(BitConverter.ToString(hash.Hash).Replace("-","").ToLowerInvariant()==feed.ZipHash);
                        }
                        Console.WriteLine("All public package blocks and complete ZIP verified");
                        return 0;
                    }
                    using (var first=new MemoryStream()) {
                        pack.Transfer(0,32768,first,delegate(int n){},CancellationToken.None);
                        Ensure(first.Length==32768&&first.GetBuffer()[0]==80&&first.GetBuffer()[1]==75);
                        Console.WriteLine(localPack?"Encrypted package range read OK":"Anonymous GitHub archive range read OK");
                        if(args.Length>3 && args[3]=="probe"){
                            using(var tail=new MemoryStream()){
                                pack.Transfer(feed.ZipSize-128,128,tail,null,CancellationToken.None);
                                Ensure(tail.Length==128);
                            }
                            Console.WriteLine("Last public archive range OK");
                            return 0;
                        }
                        var resumeFile=Path.Combine(lib.Cache,feed.ZipHash.Substring(0,16)+".zip.part");
                        File.WriteAllBytes(resumeFile,first.ToArray());
                    }
                    var install=new Installer(lib,feed,pack,delegate{},CancellationToken.None).Run(null,null,false);
                    Ensure(install.Matches(true,CancellationToken.None));
                    Console.WriteLine("Fresh no-login install, resume and every installed file verified");
                    if(args.Length>3 && (args[3]=="play" || args[3]=="play-lite")){
                        int preset=Launcher.SelectMode(args[3]=="play-lite"?"Lite":"Default",false);
                        using(var game=Launcher.OpenGame(install,preset)) {
                            Ensure(game.WaitForExit(180000) && game.ExitCode==0);
                            Console.WriteLine("Live game title rendered.");
                        }
                    }
                    return 0;
                }
                var source=new FromDisk { Zip=Path.GetFullPath(args[1]) };
                var runner=new Installer(lib,feed,source,delegate{},CancellationToken.None);
                var local=runner.Run(null,source.Zip,false);
                Ensure(local.Matches(true,CancellationToken.None));
                Console.WriteLine("Full ZIP independently extracted and verified.");
                if(unsigned)return 0;
                Ensure(lib.Open(false).Slot==local.Slot);
                string record=Path.Combine(local.DirectoryName,@"BBAEBIUS\Saved\StoryRecord.txt");
                Directory.CreateDirectory(Path.GetDirectoryName(record));
                File.WriteAllText(record,"5");
                File.WriteAllText(Path.Combine(local.DirectoryName,"Build.txt"),"broken");
                var damaged=feed.Files.Find(delegate(GameFile f){return f.Name=="Build.txt";});
                Ensure(damaged!=null && damaged.Packed>10);
                string part=Path.Combine(lib.Cache,feed.ZipHash.Substring(0,16)+"-"+damaged.Offset+".part");
                using(var tmp=File.Create(part))source.Transfer(damaged.Offset,10,tmp,delegate{},CancellationToken.None);
                source.Moved=0;
                var fixedGame=runner.Run(local,null,true);
                Ensure(source.Moved==damaged.Packed-10);
                Ensure(lib.Open(false).Slot==fixedGame.Slot && lib.Open(true).Slot==local.Slot);
                Ensure(File.ReadAllText(Path.Combine(fixedGame.DirectoryName,@"BBAEBIUS\Saved\StoryRecord.txt"))=="5");
                Ensure(fixedGame.Matches(true,CancellationToken.None));
                var cancelled=new CancellationToken(true);
                try {
                    new Installer(lib,feed,source,delegate{},cancelled).Run(fixedGame,null,false);
                    throw new Exception("Ignored cancellation");
                } catch(OperationCanceledException){}
                Ensure(lib.Open(false).Slot==fixedGame.Slot);
                Console.WriteLine("Delta, resume, repair, save migration, previous version and cancellation OK");
                if(args.Length>3 && args[3]=="play") {
                    using(var game=Launcher.OpenGame(fixedGame,0)) {
                        Ensure(game.WaitForExit(150000) && game.ExitCode==0);
                        Console.WriteLine("Launched installed game's title via Play.");
                    }
                }
                return 0;
            }catch(Exception ex){Console.WriteLine(ex);return 1;}
        }
    }
}

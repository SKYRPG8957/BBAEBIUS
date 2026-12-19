using System;
using System.IO;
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
                        progress(n);
                        Moved+=n;
                        bytes-=n;
                    }
                }
            }
        }
        static void Screens(string root) {
            var app=new Application();
            var window=new Launcher();
            foreach(int i in new int[]{0,1,2}) {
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
                if(args[0]=="online") {
                    var from=new PublicGitHub(PublicGitHub.Api+feed.AppAsset,feed.AppSize);
                    using(var buffer=new MemoryStream()){
                        from.Transfer(0,feed.AppSize,buffer,null,CancellationToken.None);
                        buffer.Position=0;
                        Ensure(Check.Digest(buffer,CancellationToken.None,null)==feed.AppHash);
                        Console.WriteLine("Public launcher asset roundtrip OK");
                    }
                }
                if(args.Length<3)return 0;
                string root=Path.GetFullPath(args[2]);
                Ensure(!Directory.Exists(root));
                var lib=new Library(root);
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

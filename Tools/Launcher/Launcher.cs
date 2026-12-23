using System;
using System.Diagnostics;
using System.IO;
using System.Net;
using System.Reflection;
using System.Threading;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;

[assembly: AssemblyTitle("BBAEBIUS")]
[assembly: AssemblyProduct("BBAEBIUS Launcher")]
[assembly: AssemblyVersion("1.4.0.0")]
[assembly: AssemblyFileVersion("1.4.0.0")]
namespace Bbaebius {
    internal sealed class Launcher : Window {
        internal const int Build = 5;
        static readonly string[] Modes = {"Default","Quality","Fast","Laptop","Lite"};
        static readonly string[] Flags = {"","-fullscreen -ArenaMax -NoSplash",
            "-ArenaFast -windowed -ForceRes -ResX=1920 -ResY=1080 -NoSplash",
            "-windowed -ResX=1280 -ResY=720 -ForceRes -ArenaLaptop -NoSplash",
            "-d3d11 -ngxdisable -ArenaNoDLSS -ArenaLite -windowed -ResX=1280 -ResY=720 -NoSplash"};

        internal static int SelectMode(string saved,bool integrated) {
            if(String.IsNullOrEmpty(saved)&&integrated)return Array.IndexOf(Modes,"Lite");
            return Math.Max(0,Array.IndexOf(Modes,saved));
        }
        internal static string Arguments(int preset) {
            return preset>=0 && preset<Flags.Length ? Flags[preset] : Flags[0];
        }
        internal readonly Grid View;
        Library library;
        Installation active;
        Feed latest;
        Action primary, secondary;
        int mode;
        CancellationTokenSource job;
        bool closing, resume, launchAfterUpdate, current;
        long doneBefore;
        readonly Stopwatch speed=new Stopwatch();
        readonly Button main,other;
        readonly TextBlock label,status,rate,version;
        readonly Border line,drawer;
        static int NextBuild;

        [STAThread]
        public static int Main() {
            ServicePointManager.SecurityProtocol=SecurityProtocolType.Tls12;
            try {
                using (var instance=new Mutex(false,@"Local\BBAEBIUS-Launcher-v1")) {
                    bool locked;
                    try { locked=instance.WaitOne(7000); }
                    catch(AbandonedMutexException) { locked=true; }
                    if (!locked) { MessageBox.Show(Words.Text("이미 런처가 열려 있습니다.","Launcher is already open."),"BBAEBIUS"); return 0; }
                    try {
                        var app=new Application();
                        var window=new Launcher();
                        window.ContentRendered+=delegate { window.StartOnce(); };
                        app.Run(window);
                    } finally { instance.ReleaseMutex(); }
                }
                return NextBuild;
            } catch(Exception e) {
                MessageBox.Show(e is UpdateError ? e.Message : Words.Text("런처를 시작할 수 없습니다. Windows의 설치 폴더와 .NET Framework 4.8을 확인하세요.","Can't open launcher. Check the install folder and .NET Framework 4.8."),"BBAEBIUS");
                return 1;
            }
        }

        T Item<T>(string name) where T:FrameworkElement { return (T)View.FindName(name); }
        Button Btn(string name) { return Item<Button>(name); }
        void Bind(string name, Action fn) {
            Btn(name).Click+=delegate {
                try { fn(); } catch(Exception ex){ Fail(ex); }
            };
        }
        bool started;
        void StartOnce() {
            if(started)return;
            started=true;
            launchAfterUpdate=Array.IndexOf(Environment.GetCommandLineArgs(),"--play")>=0;
            Run(Refresh);
        }
        internal Launcher() {
            Title=Words.Text("BBAEBIUS  ·  배비우스의 콜로세움","BBAEBIUS  ·  The Colosseum");
            WindowStyle=WindowStyle.None;
            ResizeMode=ResizeMode.NoResize;
            WindowStartupLocation=WindowStartupLocation.CenterScreen;
            Background=Brushes.Black;
            Width=Math.Min(1024, Math.Min(SystemParameters.WorkArea.Width*.95,
                SystemParameters.WorkArea.Height*.95*16/9));
            Height=Width*9/16;
            var asm=Assembly.GetExecutingAssembly();
            using(var x=asm.GetManifestResourceStream("Window")) View=(Grid)Words.Layout(x);
            var image=new BitmapImage();
            using(var data=asm.GetManifestResourceStream("Gate")){
                image.BeginInit(); image.CacheOption=BitmapCacheOption.OnLoad;
                image.StreamSource=data; image.EndInit(); image.Freeze();
            }
            Item<Image>("Gate").Source=image;
            Content=new Viewbox{Child=View,Stretch=Stretch.Uniform};
            main=Btn("Primary"); other=Btn("Secondary");
            label=Item<TextBlock>("Action"); status=Item<TextBlock>("Status");
            rate=Item<TextBlock>("Rate"); version=Item<TextBlock>("Version");
            line=Item<Border>("Line"); drawer=Item<Border>("Drawer");
            library=Library.Default();
            active=library.Open(false);
            latest=Files.SavedFeed();
            if(active!=null && (latest==null || latest.Serial<active.Index.Serial))latest=active.Index;
            string saved=Files.Setting("mode","");
            mode=SelectMode(saved,saved.Length==0 && Adapters.PreferLite());
            View.MouseLeftButtonDown+=delegate(object o,MouseButtonEventArgs e) {
                if(e.ButtonState==MouseButtonState.Pressed && drawer.Visibility!=Visibility.Visible)
                    DragMove();
            };
            KeyDown+=delegate(object o,KeyEventArgs e){
                if(e.Key==Key.Escape)Panel(false);
                if(e.Key==Key.F5 && job==null){launchAfterUpdate=false;Run(Refresh);}
            };
            Closing+=delegate(object o,System.ComponentModel.CancelEventArgs e){
                closing=true;
                if(job!=null) { e.Cancel=true; job.Cancel(); }
            };
            Bind("Min",delegate{WindowState=WindowState.Minimized;});
            Bind("Exit",Close);
            Bind("Settings",delegate{Panel(drawer.Visibility!=Visibility.Visible);});
            Bind("Back",delegate{Panel(false);});
            Bind("Primary",delegate{if(primary!=null)primary();});
            Bind("Secondary",delegate{if(secondary!=null)secondary();});
            Bind("Folder",delegate {
                string dir=active==null? Files.Folder(library.Root) : active.DirectoryName;
                Process.Start(new ProcessStartInfo(dir){UseShellExecute=true});
            });
            Bind("Browse",Browse);
            Bind("Recheck",delegate{launchAfterUpdate=false;Run(Refresh);});
            Bind("Repair",delegate{Run(delegate(CancellationToken t){ Install(t,null,true); });});
            Bind("Import",Import);
            Bind("Prior",delegate{Play(library.Open(true));});
            for(int k=0;k<Modes.Length;k++) {
                int i=k;
                Bind(Modes[i],delegate{mode=i; Files.Save("mode",Modes[i]); Panel(true);});
            }
            AllowDrop=true;
            Drop+=delegate(object o,DragEventArgs e){
                if(job!=null || latest==null || latest.Legacy || !e.Data.GetDataPresent(DataFormats.FileDrop))return;
                var names=(string[])e.Data.GetData(DataFormats.FileDrop);
                if(names.Length==1 && String.Equals(Path.GetExtension(names[0]),".zip",StringComparison.OrdinalIgnoreCase))
                    Run(delegate(CancellationToken t){Install(t,names[0],false);});
            };
            Display(Words.Text("업데이트 확인 중","Checking for updates"),Words.Text("확인 중","Checking"),null,null,null);
        }

        void Panel(bool open) {
            drawer.Visibility=open?Visibility.Visible:Visibility.Collapsed;
            Item<Canvas>("Main").Visibility=open?Visibility.Collapsed:Visibility.Visible;
            main.IsDefault=!open;
            if(!open)return;
            Item<TextBlock>("Location").Text=library.Root;
            Item<TextBlock>("Info").Text=Words.Text("런처 1.4    ·    ","Launcher 1.4    ·    ")+(active==null?Words.Text("설치 전","Not installed"):active.Index.Label)
                +Words.Text("\n게임 시작 전에 자동으로 업데이트합니다.","\nUpdates are installed before play.");
            for(int i=0;i<Modes.Length;i++)
                Btn(Modes[i]).Background=i==mode?new SolidColorBrush(Color.FromRgb(119,33,23)):Brushes.Transparent;
            Btn("Repair").IsEnabled=active!=null && latest!=null && !latest.Legacy;
            Btn("Prior").IsEnabled=library.Open(true)!=null;
            Btn("Import").IsEnabled=latest!=null && !latest.Legacy;
            Btn("Browse").IsEnabled=active==null;
        }
        void Browse() {
            using(var picker=new System.Windows.Forms.FolderBrowserDialog()) {
                picker.Description=Words.Text("선택한 위치에 BBAEBIUS 게임 폴더를 만듭니다.","A BBAEBIUS folder will be created here.");
                if(picker.ShowDialog()!=System.Windows.Forms.DialogResult.OK)return;
                var chosen=new Library(Path.Combine(picker.SelectedPath,"BBAEBIUS","Game"));
                Files.Folder(chosen.Root); Files.Save("location",chosen.Root);
                library=chosen; active=library.Open(false);
                Panel(false);Run(Refresh);
            }
        }
        void Import() {
            var select=new Microsoft.Win32.OpenFileDialog{ Filter="BBAEBIUS (*.zip)|*.zip",CheckFileExists=true};
            if(select.ShowDialog(this)==true) Run(delegate(CancellationToken t){Install(t,select.FileName,false);});
        }
        void Display(string text,string action,Action go,string alt,Action otherAction) {
            status.Text=text; rate.Text="";
            status.MaxWidth=350; status.HorizontalAlignment=HorizontalAlignment.Left;
            label.Text=action; main.IsEnabled=go!=null; primary=go; secondary=otherAction;
            other.Content=alt; other.Visibility=alt==null?Visibility.Collapsed:Visibility.Visible;
            version.Text=active!=null?"v"+active.Index.Label : latest!=null ? "v"+latest.Label : "";
            line.Width=active!=null && job==null?350:0;
        }
        void Progress(string text,long done,long total,bool network) {
            Dispatcher.BeginInvoke(new Action(delegate{
                if(job==null || closing)return;
                double frac=total==0?0:Math.Min(1,(double)done/total);
                line.Width=350*frac;
                status.Text=text;
                string extra="";
                if(network){
                    if(!speed.IsRunning || doneBefore>done) { doneBefore=done; speed.Restart(); }
                    if(speed.ElapsedMilliseconds>500)
                        extra=String.Format("{0:0.0} MB/s   ",(done-doneBefore)/1e6/speed.Elapsed.TotalSeconds);
                }
                rate.Text=total==0?"":String.Format("{0}{1:0}%",extra,frac*100);
            }));
        }
        void Busy(string title) {
            Panel(false); Btn("Settings").IsEnabled=false;
            speed.Reset();
            Display(title,Words.Text("일시 정지","Pause"),delegate{
                if(job!=null){job.Cancel();label.Text=Words.Text("중지 중","Pausing");main.IsEnabled=false;}
            },null,null);
        }
        async void Run(Action<CancellationToken> fn) {
            if(job!=null || closing)return;
            var task=new CancellationTokenSource();
            job=task;
            Busy(Words.Text("버전 확인 중","Checking version"));
            Exception error=null;
            try { await Task.Run(delegate{fn(task.Token);}); }
            catch(Exception ex){ error=ex; }
            job=null; Btn("Settings").IsEnabled=true;
            bool cancelled=task.IsCancellationRequested;
            task.Dispose();
            if(closing || NextBuild>0){Close();return;}
            if(cancelled || error!=null)current=false;
            if(cancelled){resume=true;Retry(Words.Text("다운로드를 일시 정지했습니다.","Download paused."));}
            else if(error!=null)Fail(error);
            else Ready();
        }
        void Idle() {
            foreach(var p in Process.GetProcessesByName("BBAEBIUS-Win64-Shipping"))using(p)
            {
                try {
                    if(p.HasExited)continue;
                    string root=library.Root.TrimEnd(Path.DirectorySeparatorChar)+Path.DirectorySeparatorChar;
                    if(!p.MainModule.FileName.StartsWith(root,StringComparison.OrdinalIgnoreCase))continue;
                } catch(InvalidOperationException) { continue; }
                  catch(System.ComponentModel.Win32Exception) { /* Conservatively assume the game is running. */ }
                throw new UpdateError(Words.Text("게임을 종료한 뒤 다시 시도하세요.","Close the game and try again."));
            }
        }
        void Refresh(CancellationToken stop) {
            current=false;
            var incoming=PublicGitHub.Latest(stop);
            latest=Files.Accept(incoming,latest);
            if(latest.AppBuild>Build){Upgrade(stop);return;}
            Check.Require(!latest.Legacy && latest.AppBuild>=3,Words.Text("새 버전 정보를 다시 확인하세요.","Check for updates again."));
            if(active==null || active.Index.ZipHash!=latest.ZipHash || !active.Matches(false,stop))
                UpdateGame(stop);
            Check.Require(active!=null && active.Index.ZipHash==latest.ZipHash,Words.Text("게임을 업데이트하지 못했습니다.","Could not update the game."));
            current=true;
            if(launchAfterUpdate){
                launchAfterUpdate=false;
                StartGame(active,stop);
            }
        }
        void UpdateGame(CancellationToken stop) {
            // The publisher can place a verified complete archive beside
            // the launcher for a first install on this computer.
            string bundled = null;
            if (active == null) {
                var home = AppDomain.CurrentDomain.BaseDirectory;
                foreach (string file in Directory.EnumerateFiles(home,"BBAEBIUS-*-Win64.zip")) {
                    if (new FileInfo(file).Length != latest.ZipSize) continue;
                    Progress(Words.Text("본편 설치 파일 확인 중","Checking game files"),0,0,false);
                    if (Check.FileMatches(file,latest.ZipSize,latest.ZipHash,stop)) { bundled=file; break; }
                }
            }
            Install(stop,bundled,false);
        }
        void Upgrade(CancellationToken stop) {
            var dir=Files.Folder(Path.Combine(Files.Home,"versions",latest.AppBuild.ToString()));
            var exe=Path.Combine(dir,Files.Executable);
            if(!Check.FileMatches(exe,latest.AppSize,latest.AppHash,stop)) {
                var src=new PublicGitHub(PublicGitHub.Api+latest.AppAsset,latest.AppSize);
                string part=exe+".part";
                Installer.Receive(src,part,0,latest.AppSize,delegate(long done){
                    Progress(Words.Text("런처 업데이트 중","Updating launcher"),done,latest.AppSize,true);
                },stop);
                if(!Check.FileMatches(part,latest.AppSize,latest.AppHash,stop)) {
                    File.Delete(part); throw new UpdateError(Words.Text("런처 파일이 손상되었습니다. 다시 시도하세요.","Damaged launcher file. Try again."));
                }
                if(File.Exists(exe))File.Replace(part,exe,null);else File.Move(part,exe);
            }
            Check.Require(!String.Equals(Assembly.GetExecutingAssembly().Location,exe,StringComparison.OrdinalIgnoreCase),
                Words.Text("런처 버전을 확인할 수 없습니다.","Unknown launcher version."));
            // Hold the verified file open against replacement until the OS
            // has created the child. No key material on the command line.
            using(var verified=File.OpenRead(exe)) {
                Check.Index(verified.Length==latest.AppSize &&
                    Check.Digest(verified,stop,null)==latest.AppHash);
                var start=new ProcessStartInfo(exe,launchAfterUpdate?"--play":"") {
                    WorkingDirectory=dir, UseShellExecute=false
                };
                using(var child=Process.Start(start))
                    Check.Require(child!=null,Words.Text("업데이트된 런처를 시작하지 못했습니다.","Could not start the updated launcher."));
            }
            NextBuild=1;
        }
        void Install(CancellationToken stop,string zip,bool repair) {
            Idle();
            var feed=latest ?? (active==null ? null : active.Index);
            Check.Require(feed!=null,Words.Text("온라인에서 배포 정보를 한 번 확인하세요.","Connect to check for updates once."));
            Check.Require(!feed.Legacy && feed.AppBuild==Build,Words.Text("업데이트를 먼저 확인하세요.","Check for updates first."));
            ISource from = new PackSource(feed);
            var installer=new Installer(library,feed,from,Progress,stop);
            active=installer.Run(active,zip,repair);
        }
        internal static Process OpenGame(Installation launch,int preset) {
            var start=new ProcessStartInfo(launch.StartFile,Arguments(preset)) {
                UseShellExecute=false, WorkingDirectory=launch.DirectoryName
            };
#if CHECKS
            start.Arguments+=" -ArenaPortableCheck -RenderOffscreen -windowed -ForceRes -ResX=1280 -ResY=720 -unattended -NoSteam -nosplash";
            start.WindowStyle=ProcessWindowStyle.Hidden;
#endif
            return Process.Start(start);
        }
        void StartGame(Installation launch,CancellationToken stop) {
            Progress(Words.Text("실행 파일 확인 중","Checking game"),0,0,false);
            Idle();
            Check.Require(launch.Matches(false,stop),Words.Text("게임 파일이 손상되었습니다. 설정에서 복구하세요.","Damaged game files. Repair in settings."));
            stop.ThrowIfCancellationRequested();
            using(var game=OpenGame(launch,mode)) { Check.Require(game!=null,Words.Text("게임 시작에 실패했습니다.","Could not start game.")); }
            Dispatcher.Invoke(new Action(delegate{WindowState=WindowState.Minimized;}));
        }
        // An older installation may only start on an explicit offline or rollback action.
        void Play(Installation launch) {
            if(launch==null || job!=null)return;
            launchAfterUpdate=false;
            current=false;
            Run(delegate(CancellationToken stop){StartGame(launch,stop);});
        }
        void PlayLatest(){
            if(job!=null)return;
            launchAfterUpdate=true;
            Run(Refresh);
        }
        void Ready(){
            resume=false;
            Display(current?Words.Text("최신 버전입니다.","Up to date."):Words.Text("시작할 때 최신 버전을 확인합니다.","Checks for updates on startup."),
                Words.Text("게임 시작","Play"),PlayLatest,Words.Text("업데이트 확인","Check for updates"),delegate{Run(Refresh);});
        }
        void Retry(string message) {
            Display(message,resume?Words.Text("이어받기","Resume"):launchAfterUpdate?Words.Text("업데이트 후 실행","Update & play"):Words.Text("다시 시도","Retry"),
                delegate{Run(Refresh);},active!=null?"v"+active.Index.Label+Words.Text(" 오프라인 실행"," Play offline"):null,
                delegate{Play(active);});
        }
        void Fail(Exception ex) {
            Panel(false);
            if(ex is UpdateError)Retry(ex.Message);
            else if(ex is UnauthorizedAccessException)Retry(Words.Text("이 폴더에 설치할 수 없습니다. 설치 위치를 확인하세요.","Check the installation folder."));
            else if(ex is WebException || ex is EndOfStreamException)Retry(Words.Text("GitHub에 연결하지 못했습니다. 연결을 확인하세요.","Cannot reach GitHub. Check your connection."));
            else if(ex is IOException)Retry(Words.Text("디스크 여유 공간과 파일 사용 여부를 확인하세요.","Check disk space and files in use."));
            else Retry(Words.Text("업데이트를 마치지 못했습니다. 다시 확인하세요.","Update incomplete. Try again."));
        }
#if CHECKS
        internal void Sample(int state) {
            if(state==3){
                mode=SelectMode("Lite",false);Panel(true);
                Item<TextBlock>("Location").Text=@"%LOCALAPPDATA%\BBAEBIUS\Game";
                Item<TextBlock>("Info").Text=Words.Text("런처 1.4    ·    1.2.5\n게임 시작 전에 자동으로 업데이트합니다.","Launcher 1.4    ·    1.2.5\nUpdates are installed before play.");
                return;
            }
            version.Text="v1.2.5";
            if(state==0){current=true;Ready();}
            else if(state==1)Fail(new WebException());
            else {Busy(Words.Text("게임 다운로드 중","Downloading game"));rate.Text="22.8 MB/s    64%";}
            version.Text="v1.2.5"; line.Width=state==2?224:state==0?350:0;
        }
#endif
    }
}

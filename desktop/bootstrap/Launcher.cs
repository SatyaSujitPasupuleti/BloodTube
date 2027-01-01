// Built with the Windows inbox .NET Framework compiler. Keep the pinned
// download digest in the launcher and the helper out of the application folder.
using System;
using System.Diagnostics;
using System.IO;
using System.Net;
using System.Security.Cryptography;
using System.Windows.Forms;

using System.ComponentModel;
using System.Drawing;
using System.Drawing.Drawing2D;

[assembly: System.Reflection.AssemblyFileVersion("0.1.3.0")]
[assembly: System.Reflection.AssemblyInformationalVersion("0.1.3")]

class Launcher : Form {
    sealed class Banner : Panel {
        protected override void OnPaint(PaintEventArgs e) {
            var g = e.Graphics;
            using (var bg = new LinearGradientBrush(ClientRectangle, Color.FromArgb(184,204,225),
                       Color.FromArgb(80,109,145), 90f))
                g.FillRectangle(bg, ClientRectangle);
            using (var brand = new Font("Segoe UI", 14, FontStyle.Bold))
            using (var title = new Font("Segoe UI", 11, FontStyle.Bold)) {
                float offset = g.MeasureString("Blood",brand).Width;
                var badge = new RectangleF(15+offset,11,g.MeasureString("Tube",brand).Width+4,32);
                using (var red = new LinearGradientBrush(badge, Color.FromArgb(255,85,64),Color.FromArgb(165,8,4),90f))
                using (var path = new GraphicsPath()) {
                    g.SmoothingMode = SmoothingMode.AntiAlias;
                    path.AddArc(badge.Left,badge.Top,12,12,180,90);
                    path.AddArc(badge.Right-12,badge.Top,12,12,270,90);
                    path.AddArc(badge.Right-12,badge.Bottom-12,12,12,0,90);
                    path.AddArc(badge.Left,badge.Bottom-12,12,12,90,90);
                    path.CloseFigure();
                    g.FillPath(red,path);
                }
                g.DrawString("Blood",brand,Brushes.MidnightBlue,16,14);
                g.DrawString("Tube",brand,Brushes.White,badge.Left+2,14);
                g.DrawString("Setup",title,Brushes.White,Width-70,17);
            }
        }
    }

    readonly Label heading = new Label { Left=22, Top=74, Width=350, Height=28, Font=new Font("Segoe UI", 12, FontStyle.Bold) };
    readonly Label detail = new Label { Left=22, Top=136, Width=412, Height=52 };
    readonly Label step = new Label { Left=375, Top=78, Width=60, TextAlign=ContentAlignment.TopRight };
    readonly ProgressBar bar = new ProgressBar { Left=22, Top=109, Width=412, Height=15 };
    readonly Button retry = new Button { Text="Retry", Left=350, Top=194, Width=84, Height=30 };
    readonly Button quit = new Button { Text="Cancel", Left=258, Top=194, Width=84, Height=30 };
    readonly string directory;
    volatile bool cancelled;
    volatile WebRequest pending;
    bool running;
    string component;

    Launcher(string dir) {
        directory = dir;
        Text = "BloodTube Setup";
        Font = new Font("Segoe UI", 10);
        BackColor = Color.FromArgb(241,244,248);
        ForeColor = Color.FromArgb(30,52,78);
        ClientSize = new Size(456,244);
        FormBorderStyle = FormBorderStyle.FixedDialog;
        StartPosition = FormStartPosition.CenterScreen;
        MaximizeBox = false;
        Controls.AddRange(new Control[] { new Banner { Dock=DockStyle.Top, Height=54 }, heading, detail, step, bar, retry, quit });
        CancelButton = quit;
        quit.Click += delegate { Close(); };
        retry.Click += delegate { StartSetup(); };
        Shown += delegate { StartSetup(); };
        FormClosing += delegate(object sender, FormClosingEventArgs args) {
            if (running) {
                args.Cancel = true;
                cancelled = true;
                heading.Text = "Closing setup…";
                quit.Enabled = false;
                var request = pending;
                if (request != null) request.Abort();
            }
        };
    }

    void Report(string action, long current=0, long total=0) {
        if (cancelled) throw new OperationCanceledException();
        string name = component;
        BeginInvoke((Action)delegate {
            if (cancelled) return;
            heading.Text = action + " " + name;
            step.Text = name == "video helper" ? "1 of 2" : "2 of 2";
            bar.Style = total > 0 ? ProgressBarStyle.Continuous : ProgressBarStyle.Marquee;
            if (total > 0) bar.Value = (int)Math.Min(100,current*100/total);
            detail.Text = total > 0 ? String.Format("{0:F1} of {1:F1} MB  •  {2}%",current/1e6,total/1e6,bar.Value)
                : current > 0 ? String.Format("{0:F1} MB downloaded",current/1e6)
                : "BloodTube will open automatically when setup finishes.";
        });
    }

    void StartSetup() {
        Text = "BloodTube Setup";
        running = true;
        retry.Visible = false;
        AcceptButton = null;
        quit.Left = 350;
        quit.Text = "Cancel";
        var worker = new BackgroundWorker();
        worker.DoWork += delegate {
            component = "video helper";
            Report("Checking");
            Install(directory);
            component = "video player";
            Report("Checking");
            Player(directory);
        };
        worker.RunWorkerCompleted += delegate(object sender, RunWorkerCompletedEventArgs args) {
            running = false;
            if (cancelled || args.Error == null) {
                DialogResult = cancelled ? DialogResult.Cancel : DialogResult.OK;
                Close();
                return;
            }
            heading.Text = "Setup couldn’t finish";
            bar.Style = ProgressBarStyle.Continuous;
            bar.Value = 0;
            detail.Text = args.Error is WebException ? "Can’t download from GitHub. Check your internet connection and retry."
                : args.Error.Message.Contains("checksum") ? "The download failed verification. Retry to get a fresh copy."
                : "Check available disk space and write permissions, then retry.";
            quit.Text = "Quit";
            quit.Left = 258;
            retry.Visible = true;
            AcceptButton = retry;
            retry.Focus();
            Text = "BloodTube Setup — Retry";
        };
        worker.RunWorkerAsync();
    }

    const string Version = "v0.4.0";
    const string Digest = "DD3D91835A505A4A3D5CF60B0DCB8188A32109FD5F06DB288E0D8BC63F84E0B8";

    static bool Valid(string file, string digest = Digest) {
        if (!File.Exists(file)) return false;
        using (var stream = File.OpenRead(file))
        using (var sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", "") == digest;
    }

    void Install(string dir) {
        Directory.CreateDirectory(dir);
        string target = Path.Combine(dir, "bdlp.exe");
        if (Valid(target)) return;
        string temp = Path.Combine(dir, Path.GetRandomFileName());
        try {
            Download("https://github.com/extoci/bdlp/releases/download/" + Version + "/bdlp.exe", temp);
            if (!Valid(temp)) throw new IOException("Video helper checksum mismatch.");
            if (File.Exists(target)) File.Replace(temp, target, null);
            else File.Move(temp, target);
        } finally { File.Delete(temp); }
    }

    void Download(string url, string temp) {
        ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;
        var request = WebRequest.Create(url);
        request.Timeout = 180000;
        pending = request;
        Report("Downloading");
        using (var response = request.GetResponse()) {
            if (response.ResponseUri.Scheme != "https") throw new IOException("Insecure redirect");
            using (var input = response.GetResponseStream())
            using (var output = File.Create(temp)) {
                byte[] buffer = new byte[65536];
                var timer = Stopwatch.StartNew();
                int n;
                while ((n = input.Read(buffer,0,buffer.Length)) > 0) {
                    output.Write(buffer,0,n);
                    if (timer.ElapsedMilliseconds >= 100) {
                        Report("Downloading",output.Length,response.ContentLength);
                        timer.Restart();
                    }
                }
                Report("Downloading",output.Length,response.ContentLength);
            }
            pending = null;
            Report("Verifying");
        }
    }

    void Player(string dir) {

        string target = Path.Combine(dir, "libmpv-2.dll");
        if (Valid(target, PlayerHash)) return;
        string stage = Directory.CreateDirectory(Path.Combine(dir, Path.GetRandomFileName())).FullName;
        try {
            string archive = Path.Combine(stage, "runtime.7z");
            Download("https://github.com/shinchiro/mpv-winbuild-cmake/releases/download/20261210/mpv-dev-x86_64-20261210-git-afd386480c.7z", archive);
            if (!Valid(archive, "9F7CB0C52E4E1297AA5AB2E33FE59273B81646A8D93B9361042D8D4C875D3AF5"))
                throw new IOException("Player archive checksum mismatch.");
            Report("Installing");
            var unpack = new ProcessStartInfo(Path.Combine(Environment.SystemDirectory, "tar.exe"), "-xf runtime.7z libmpv-2.dll");
            unpack.WorkingDirectory = stage;
            unpack.UseShellExecute = false;
            unpack.CreateNoWindow = true;
            using (var tar = Process.Start(unpack)) {
                tar.WaitForExit();
                if (tar.ExitCode != 0) throw new IOException("Windows tar could not extract the player.");
            }
            string dll = Path.Combine(stage, "libmpv-2.dll");
            if (!Valid(dll, PlayerHash)) throw new IOException("Player checksum mismatch.");
            if (File.Exists(target)) File.Replace(dll, target, null);
            else File.Move(dll, target);
        } finally { Directory.Delete(stage, true); }
    }

    const string PlayerHash = "0CDEA144D82472C0FA7B74E6184D30CBEA123D2BCAD9F4F8DEC9BDED4FCCB62A";
    // BloodTubeClient is a console-subsystem executable. Watch its actual UI
    // window instead of treating process creation (or a console) as success.
    static int RunClient(string root, string dir, bool software, out bool opened) {
        var info = new ProcessStartInfo(Path.Combine(root, "BloodTubeClient.exe"));
        info.UseShellExecute = false;
        info.CreateNoWindow = true;
        info.WorkingDirectory = root;
        info.EnvironmentVariables["BT_POSTER_HELPER"] = Application.ExecutablePath;
        info.EnvironmentVariables["PATH"] = dir + ";" + Environment.GetEnvironmentVariable("PATH");
        if (software) info.EnvironmentVariables["BLOOD_UI_FORCE_WARP"] = "1";
        opened = false;
        using (var app = Process.Start(info)) {
            while (!app.WaitForExit(100)) {
                app.Refresh();
                if (app.MainWindowHandle == IntPtr.Zero || app.MainWindowTitle != "BloodTube") continue;
                opened = true;
                app.WaitForExit();
                break;
            }
            return app.ExitCode;
        }
    }

    static string Failure(int code, bool opened) {
        string detail;
        switch (unchecked((uint)code)) {
            case 0xc0000135:
            case 0xc000007b:
            case 0xc0000139:
                detail = "Windows could not load a required library. Extract the complete x64 ZIP and check that Windows hasn’t blocked any files.";
                break;
            default:
                detail = opened ? "The client stopped unexpectedly." :
                    "The client closed before its main window opened. Check your Direct3D 12 drivers and extract both application files together.";
                break;
        }
        return detail + "\n\nClient exit code: 0x" + code.ToString("X8");
    }

    // The client invokes this mode off the UI thread with redirected stdout.
    static int Poster(string id) {
        if (!System.Text.RegularExpressions.Regex.IsMatch(id, @"\A[A-Za-z0-9_-]{11}\z")) return 1;
        try {
            ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;
            var req = (HttpWebRequest)WebRequest.Create("https://i.ytimg.com/vi/" + id + "/mqdefault.jpg");
            req.Timeout = req.ReadWriteTimeout = 5000;
            req.AllowAutoRedirect = false;
            using (var response = req.GetResponse())
            using (var input = response.GetResponseStream())
            using (var data = new MemoryStream()) {
                byte[] chunk = new byte[8192];
                int n;
                while ((n = input.Read(chunk, 0, chunk.Length)) > 0) {
                    if (data.Length + n > 524288) return 1;
                    data.Write(chunk, 0, n);
                }
                data.Position = 0;
                using (var bmp = new Bitmap(data)) {
                    if (bmp.Width != 320 || bmp.Height != 180) return 1;
                    var bits = bmp.LockBits(new Rectangle(0,0,320,180), System.Drawing.Imaging.ImageLockMode.ReadOnly,
                        System.Drawing.Imaging.PixelFormat.Format32bppArgb);
                    byte[] pixels = new byte[320*180*4];
                    try {
                        for (int y = 0; y < 180; y++)
                            System.Runtime.InteropServices.Marshal.Copy(IntPtr.Add(bits.Scan0, y*bits.Stride), pixels, y*1280, 1280);
                    } finally { bmp.UnlockBits(bits); }
                    for (int i = 0; i < pixels.Length; i += 4) {
                        byte b = pixels[i]; pixels[i] = pixels[i+2]; pixels[i+2] = b;
                    }
                    byte[] output = System.Text.Encoding.ASCII.GetBytes(Convert.ToBase64String(pixels));
                    using (var stream = Console.OpenStandardOutput()) stream.Write(output, 0, output.Length);
                    return 0;
                }
            }
        } catch (Exception) { return 1; }
    }

    [STAThread]
    static int Main(string[] args) {
        if (args.Length == 2 && args[0] == "--poster") return Poster(args[1]);
        try {
            string root = AppDomain.CurrentDomain.BaseDirectory;
            if (!File.Exists(Path.Combine(root, "BloodTubeClient.exe"))) {
                MessageBox.Show("Extract the entire ZIP first. BloodTubeClient.exe must be beside BloodTube.exe.", "BloodTube files missing");
                return 1;
            }
            string dir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "BloodTube", Version);
            bool ready = false;
            try {
                ready = Valid(Path.Combine(dir,"bdlp.exe")) && Valid(Path.Combine(dir,"libmpv-2.dll"), PlayerHash);
            } catch (IOException) {} catch (UnauthorizedAccessException) {}
            if (!ready) {
                Application.EnableVisualStyles();
                using (var setup = new Launcher(dir))
                    if (setup.ShowDialog() != DialogResult.OK) return 0;
            }
            bool opened;
            int code = RunClient(root, dir, false, out opened);
            if (!opened && Environment.GetEnvironmentVariable("BLOOD_UI_FORCE_WARP") != "1") {
                // Once only. Do not reopen a window the user has closed.
                code = RunClient(root, dir, true, out opened);
            }
            if (opened && code == 0) return 0;
            MessageBox.Show(Failure(code, opened), "BloodTube could not run", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return code == 0 ? 1 : code;
        } catch (Exception ex) {
            MessageBox.Show("BloodTube couldn’t start.\n" + ex.Message, "BloodTube startup failed");
            return 1;
        }
    }
}

// Built with the Windows inbox .NET Framework compiler. Keep the pinned
// download digest in the launcher and the helper out of the application folder.
using System;
using System.Diagnostics;
using System.IO;
using System.Net;
using System.Security.Cryptography;
using System.Windows.Forms;

class Launcher {
    const string Version = "v0.4.0";
    const string Digest = "DD3D91835A505A4A3D5CF60B0DCB8188A32109FD5F06DB288E0D8BC63F84E0B8";

    static bool Valid(string file, string digest = Digest) {
        if (!File.Exists(file)) return false;
        using (var stream = File.OpenRead(file))
        using (var sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", "") == digest;
    }

    static void Install(string dir) {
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

    static void Download(string url, string temp) {
        ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;
        var request = WebRequest.Create(url);
        request.Timeout = 180000;
        using (var response = request.GetResponse()) {
            if (response.ResponseUri.Scheme != "https") throw new IOException("Insecure redirect");
            using (var input = response.GetResponseStream())
            using (var output = File.Create(temp)) input.CopyTo(output);
        }
    }

    static void Player(string dir) {
        const string hash = "0CDEA144D82472C0FA7B74E6184D30CBEA123D2BCAD9F4F8DEC9BDED4FCCB62A";
        string target = Path.Combine(dir, "libmpv-2.dll");
        if (Valid(target, hash)) return;
        string stage = Directory.CreateDirectory(Path.Combine(dir, Path.GetRandomFileName())).FullName;
        try {
            string archive = Path.Combine(stage, "runtime.7z");
            Download("https://github.com/shinchiro/mpv-winbuild-cmake/releases/download/20261210/mpv-dev-x86_64-20261210-git-afd386480c.7z", archive);
            if (!Valid(archive, "9F7CB0C52E4E1297AA5AB2E33FE59273B81646A8D93B9361042D8D4C875D3AF5"))
                throw new IOException("Player archive checksum mismatch.");
            var unpack = new ProcessStartInfo(Path.Combine(Environment.SystemDirectory, "tar.exe"), "-xf runtime.7z libmpv-2.dll");
            unpack.WorkingDirectory = stage;
            unpack.UseShellExecute = false;
            unpack.CreateNoWindow = true;
            using (var tar = Process.Start(unpack)) {
                tar.WaitForExit();
                if (tar.ExitCode != 0) throw new IOException("Windows tar could not extract the player.");
            }
            string dll = Path.Combine(stage, "libmpv-2.dll");
            if (!Valid(dll, hash)) throw new IOException("Player checksum mismatch.");
            if (File.Exists(target)) File.Replace(dll, target, null);
            else File.Move(dll, target);
        } finally { Directory.Delete(stage, true); }
    }

    static int Main() {
        try {
            string dir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "BloodTube", Version);
            Install(dir);
            Player(dir);
            string root = AppDomain.CurrentDomain.BaseDirectory;
            var info = new ProcessStartInfo(Path.Combine(root, "BloodTubeClient.exe"));
            info.UseShellExecute = false;
            info.WorkingDirectory = root;
            info.EnvironmentVariables["PATH"] = dir + ";" + Environment.GetEnvironmentVariable("PATH");
            using (var app = Process.Start(info)) {
                app.WaitForExit();
                return app.ExitCode;
            }
        } catch (Exception ex) {
            MessageBox.Show("Check your connection to GitHub and restart BloodTube.\n" + ex.Message, "BloodTube setup failed");
            return 1;
        }
    }
}

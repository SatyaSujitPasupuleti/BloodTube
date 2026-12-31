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

    static bool Valid(string file) {
        if (!File.Exists(file)) return false;
        using (var stream = File.OpenRead(file))
        using (var sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", "") == Digest;
    }

    static void Install(string dir) {
        Directory.CreateDirectory(dir);
        string target = Path.Combine(dir, "bdlp.exe");
        if (Valid(target)) return;
        string temp = Path.Combine(dir, Path.GetRandomFileName());
        try {
            ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;
            var request = WebRequest.Create("https://github.com/extoci/bdlp/releases/download/" + Version + "/bdlp.exe");
            request.Timeout = 30000;
            using (var response = request.GetResponse()) {
                if (response.ResponseUri.Scheme != "https") throw new IOException("Insecure redirect");
                using (var input = response.GetResponseStream())
                using (var output = File.Create(temp)) input.CopyTo(output);
            }
            if (!Valid(temp)) throw new IOException("Video helper checksum mismatch.");
            if (File.Exists(target)) File.Replace(temp, target, null);
            else File.Move(temp, target);
        } finally { File.Delete(temp); }
    }

    static int Main() {
        try {
            string dir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "BloodTube", Version);
            Install(dir);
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

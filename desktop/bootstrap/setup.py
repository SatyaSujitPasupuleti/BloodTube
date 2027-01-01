"""GTK launcher. The worker owns the installers and GTK owns all widgets."""
import os
from pathlib import Path
import signal
import subprocess
import sys
import threading

import gi
gi.require_version("Gtk", "3.0")
gi.require_version("Gdk", "3.0")
from gi.repository import Gdk, GLib, Gtk

ROOT = Path(__file__).resolve().parent
STYLE = b"""
#setup { background: #f1f4f8; }
#setup label { color: #465e78; font-size: 13px; }
#setup #heading { font-size:17px; font-weight:bold; color:#1e344e; }
#header { background-image: linear-gradient(#b8cce1,#506d91); border-bottom:1px solid #354d69; padding:11px 18px; }
#header #blood, #header #tube { color:#142337; font-size:18px; font-weight:bold; }
#header #tube { color:white; padding:3px 6px; border-radius:7px; border:1px solid #9a1915;
    background-image:linear-gradient(#ff5540,#a50804); }
#header #caption { color:white; font-size:15px; font-weight:bold; }
#setup progressbar progress { background-image:linear-gradient(#7cc2ff,#1862b5); }
#setup button { min-width:70px; }
"""

class Setup(Gtk.Window):
    def __init__(self):
        super().__init__(title="BloodTube Setup")
        self.set_name("setup")
        self.set_position(Gtk.WindowPosition.CENTER)
        self.set_resizable(False)
        self.set_default_size(456, 244)
        css = Gtk.CssProvider()
        css.load_from_data(STYLE)
        Gtk.StyleContext.add_provider_for_screen(Gdk.Screen.get_default(), css,
                                                 Gtk.STYLE_PROVIDER_PRIORITY_APPLICATION)
        column = Gtk.Box(orientation=Gtk.Orientation.VERTICAL)
        self.add(column)
        header = Gtk.Box(name="header", spacing=2)
        column.pack_start(header, False, False, 0)
        header.add(Gtk.Label(label="Blood", name="blood"))
        header.add(Gtk.Label(label="Tube", name="tube"))
        header.pack_end(Gtk.Label(label="Setup", name="caption"), False, False, 0)
        body = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=12, border_width=22)
        column.add(body)
        line = Gtk.Box()
        body.add(line)
        self.heading = Gtk.Label(name="heading")
        self.step = Gtk.Label()
        line.add(self.heading)
        line.pack_end(self.step, False, False, 0)
        self.bar = Gtk.ProgressBar()
        body.add(self.bar)
        self.detail = Gtk.Label(xalign=0, yalign=0, wrap=True, max_width_chars=48)
        self.detail.set_size_request(410, 44)
        body.add(self.detail)
        buttons = Gtk.Box(spacing=10)
        body.add(buttons)
        self.retry = Gtk.Button(label="Retry", can_default=True)
        self.retry.get_style_context().add_class("suggested-action")
        self.quit = Gtk.Button(label="Cancel")
        buttons.pack_end(self.retry, False, False, 0)
        buttons.pack_end(self.quit, False, False, 0)
        self.connect("delete-event", self.cancel)
        self.connect("key-press-event", lambda w, e: e.keyval == Gdk.KEY_Escape and self.cancel())
        self.quit.connect("clicked", self.cancel)
        self.retry.connect("clicked", self.begin)
        self.child = None
        self.cancelled = False
        self.pulsing = False
        column.show_all()
        GLib.timeout_add(100, self.pulse)
        self.begin()

    def pulse(self):
        if self.pulsing:
            self.bar.pulse()
        return True

    def cancel(self, *_):
        self.cancelled = True
        self.quit.set_sensitive(False)
        if self.child and self.child.poll() is None:
            try:
                os.killpg(self.child.pid, signal.SIGTERM)
            except ProcessLookupError:
                pass
        Gtk.main_quit()
        return True

    def begin(self, *_):
        self.set_title("BloodTube Setup")
        self.retry.hide()
        self.quit.set_label("Cancel")
        self.heading.set_text("Checking downloads")
        self.detail.set_text("")
        threading.Thread(target=self.install, daemon=True).start()

    def update(self, index, component, event):
        self.show()
        self.step.set_text(f"{index} of 2")
        self.pulsing = event[0] != "download"
        if not self.pulsing:
            done, total = map(int, event[1:])
            fraction = min(done / total, 1.0)
            self.heading.set_text("Downloading " + component)
            self.bar.set_fraction(fraction)
            self.detail.set_text(f"{done/1e6:.1f} of {total/1e6:.1f} MB  •  {fraction:.0%}")
        else:
            self.heading.set_text(("Verifying " if event[0] == "verify" else "Installing ") + component)
            self.detail.set_text("BloodTube will open automatically when setup finishes.")

    def failed(self, reason):
        self.show()
        self.pulsing = False
        self.bar.set_fraction(0)
        self.heading.set_text("Setup couldn’t finish")
        self.detail.set_text({
            "network": "Can’t download from GitHub. Check your internet connection and retry.",
            "damaged": "The download failed verification. Retry to get a fresh copy."
        }.get(reason, "Check available disk space and write permissions, then retry."))
        self.quit.set_label("Quit")
        self.retry.show()
        self.retry.grab_default()
        self.retry.grab_focus()
        self.set_title("BloodTube Setup — Retry")

    def install(self):
        paths = []
        try:
            for index, (name, cmd) in enumerate([
                    ("graphics library", [sys.executable, ROOT / "graphics.py"]),
                    ("video helper", ["/bin/sh", ROOT / "helper.sh"])], 1):
                if self.cancelled:
                    return
                failure = None
                path = None
                with subprocess.Popen(cmd, stdout=subprocess.PIPE,
                                      start_new_session=True, text=True,
                                      env=dict(os.environ, BT_SETUP_PROGRESS="1")) as child:
                    self.child = child
                    for line in child.stdout:
                        if line.startswith("BT "):
                            event = line.split()[1:]
                            if event[0] in ("network", "damaged"):
                                failure = event[0]
                            else:
                                GLib.idle_add(self.update, index, name, event)
                        elif line.startswith("/"):
                            path = Path(line.rstrip("\n"))
                self.child = None
                if child.returncode or not path:
                    GLib.idle_add(self.failed, failure)
                    return
                paths.append(path)
            GLib.idle_add(self.launch, *paths)
        except OSError:
            GLib.idle_add(self.failed, None)

    def launch(self, graphics, helper):
        env = dict(os.environ, PATH=str(helper.parent) + ":" + os.environ["PATH"])
        env["BT_POSTER_HELPER"] = str(ROOT / "thumbnail.py")
        env["LD_LIBRARY_PATH"] = str(graphics) + (":" + env["LD_LIBRARY_PATH"] if env.get("LD_LIBRARY_PATH") else "")
        try:
            os.execve(ROOT / "BloodTube", ["BloodTube", *sys.argv[1:]], env)
        except OSError:
            self.failed(None)

if __name__ == "__main__":
    window = Setup()
    Gtk.main()

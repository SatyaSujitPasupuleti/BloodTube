"""Decode a bounded YouTube poster with the system GTK image loader."""
import base64
import re
import subprocess
import sys

from gi.repository import GdkPixbuf


def thumbnail(video):
    if not re.fullmatch(r"[A-Za-z0-9_-]{11}", video):
        raise ValueError("Invalid video ID")
    image = subprocess.check_output([
        "/usr/bin/curl", "-q", "-fsS", "--max-time", "5", "--max-filesize", "524288",
        f"https://i.ytimg.com/vi/{video}/mqdefault.jpg",
    ])
    loader = GdkPixbuf.PixbufLoader.new_with_type("jpeg")
    loader.set_size(320, 180)
    loader.write(image)
    loader.close()
    frame = loader.get_pixbuf()
    if (frame.get_width(), frame.get_height()) != (320, 180):
        raise ValueError("Unexpected thumbnail dimensions")
    return frame.add_alpha(False, 0, 0, 0).get_pixels()


if __name__ == "__main__":
    sys.stdout.buffer.write(base64.b64encode(thumbnail(sys.argv[1])))

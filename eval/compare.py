"""Build a local three-platform review sheet from matching visual fixtures."""
import base64
from pathlib import Path
import sys

SCREENS = "Featured Search Channel Favorites History Subscriptions Guide Player Live".split()
PLATFORMS = ["macOS", "Windows", "Linux"]


def compare(mac, windows, linux, output):
    html = ["""<!doctype html><meta charset="utf-8">
<title>BloodTube · Classic comparison</title>
<style>
body{margin:0;background:#111923;color:#f3f7fb;font:15px system-ui}
header{position:sticky;top:0;background:#162432;padding:16px 2vw;border-bottom:1px solid #334658}
b{font-size:19px} nav{display:flex;flex-wrap:wrap;gap:12px;margin-top:10px}
a{color:#9cd5fc;text-decoration:none}
section{padding:16px 2vw;scroll-margin-top:105px}section:nth-child(odd){background:#1a2533}
h2{font-size:17px;margin:0 0 14px}
.grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:14px}
figure{margin:0}img{width:100%;display:block;cursor:zoom-in}
figcaption{margin-bottom:8px;color:#b6cddf}
dialog{background:#111923;border:1px solid #465e74;padding:10px;max-width:93vw}
dialog::backdrop{background:#000b}dialog img{max-height:88vh;object-fit:contain;cursor:zoom-out}
p{padding:0 2vw;color:#b6cddf}
@media(max-width:800px){.grid{grid-template-columns:1fr}}
</style><header><b>BloodTube</b> &nbsp; Classic comparison<nav>"""]
    html.extend(f'<a href="#{name}">{name}</a>' for name in SCREENS)
    html.append('</nav></header><p>Each view uses the same sample library. Click a screenshot to enlarge it. The player and Live TV fixtures omit video frames.</p>')
    for name in SCREENS:
        html.append(f'<section id="{name}"><h2>{name}</h2><div class="grid">')
        for label, folder in zip(PLATFORMS, [mac, windows, linux]):
            raw = (folder / f"{name}.png").read_bytes()
            if not raw.startswith(b"\x89PNG\r\n\x1a\n"):
                raise ValueError(f"Invalid {name} capture on {label}")
            w, h = (int.from_bytes(raw[i:i+4], "big") for i in (16, 20))
            if w < 800 or h < 500:
                raise ValueError(f"Undersized {name} capture on {label}")
            src = base64.b64encode(raw).decode()
            html.append(f'<figure><figcaption>{label} · {w} × {h}</figcaption><img alt="{name} on {label}" src="data:image/png;base64,{src}"></figure>')
        html.append('</div></section>')
    html.append("""<dialog><img alt="Enlarged capture"></dialog>
<script>
const modal=document.querySelector("dialog");
document.querySelectorAll("figure img").forEach(img=>img.onclick=()=>{
  modal.firstChild.src=img.src;modal.showModal()
});
modal.onclick=()=>modal.close();
</script>""")
    output.write_text("".join(html), encoding="utf-8")


if __name__ == "__main__":
    if len(sys.argv) != 5:
        sys.exit("Usage: compare.py MAC_DIR WINDOWS_DIR LINUX_DIR OUTPUT.html")
    compare(*map(Path,sys.argv[1:]))

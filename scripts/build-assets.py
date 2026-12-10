"""Generate every app icon from logo.svg (pip install -r scripts/requirements-assets.txt)."""
import base64
import io
from pathlib import Path
import re

import cairosvg
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / 'logo.svg').read_text()
# Keep a white margin around the mark inside the black app tile.
content = source[source.index('<g '):source.index('</svg>')].replace('stroke="#000"', 'stroke="#fff"')
tile = ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 256 256" fill="none">'
        '<title>My Mirror</title><rect width="256" height="256" rx="52" fill="#000"/>'
        '<g transform="translate(24 24) scale(.8)">' + content + '</g></svg>\n')
brand = ROOT / 'docs/brand'
brand.mkdir(parents=True, exist_ok=True)
(brand / 'app-icon.svg').write_text(tile)


def png(svg, size):
    return cairosvg.svg2png(bytestring=svg.encode(), output_width=size, output_height=size)


(brand / 'app-icon.png').write_bytes(png(tile, 512))
(brand / 'logo.png').write_bytes(png(source, 512))
# Render each size directly from vectors for crisp edges even at 16px.
sizes = (16, 20, 24, 32, 40, 48, 64, 128, 256)
images = [Image.open(io.BytesIO(png(tile, size))).convert('RGBA') for size in sizes]
images[-1].save(ROOT / 'MyMirror.ico', format='ICO', sizes=[(s, s) for s in sizes],
                append_images=images[:-1])

linux = ROOT / 'linux/my_mirror.py'
text = linux.read_text()
for key, data in [('LOGO_PNG', png(source, 54)), ('ICON_PNG', png(tile, 64))]:
    value = base64.b64encode(data).decode()
    text, count = re.subn(r'^' + key + r' = ".*"$', key + ' = "' + value + '"', text, flags=re.M)
    if count != 1:
        raise ValueError('Missing unique generated constant: ' + key)
linux.write_text(text)
print('Generated SVG/PNG/ICO assets and embedded Linux icons from logo.svg')

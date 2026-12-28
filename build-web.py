"""Produce a self-contained offline installer with the SDK's Web MIDI updater."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import json, re, base64, hashlib, html, os, subprocess, sys
root = Path(__file__).resolve().parent
os.chdir(root)
build = root / 'build'
sdk = build / 'sdk'
sys.path.insert(0,str(sdk / 'tools'))
import fm1_install

releases = json.loads(Path("installer/release.json").read_text())
tags, options = [], []
embedded = re.findall(r'octet-stream">([^<]+)', Path("minesynth-pi/index.html").read_text())
for i, release in enumerate(releases):
    fw = build / release["file"]
    if not fw.exists():
        payload = base64.b64decode(embedded[i], validate=True)
        if hashlib.sha256(payload).hexdigest() != release["sha256"]:
            raise SystemExit("Missing matching firmware for " + release["file"])
        fw.write_bytes(payload)
    product, image = fm1_install.load_package(fw,False)
    raw = fw.read_bytes()
    if (product != release['product'] or fm1_install.package_board(image) != 'fm1'
            or hashlib.sha256(raw).hexdigest() != release['sha256']):
        raise SystemExit('Firmware verification failed for ' + fw.name)
    name = 'firmware' if not i else f'firmware-{i}'
    data = base64.b64encode(raw).decode()
    tags.append(f'<script id="{name}" type="application/octet-stream">{data}</script>')
    title = html.escape(release['version'] + ' · ' + release['label'])
    options.append(f'<option value="{i}">{title}</option>')
tool = os.getenv('ESBUILD', str(build / 'webtools/package/bin/esbuild'))
js = subprocess.check_output([tool,'web/install.js','--bundle','--preserve-symlinks','--target=es2019',
    '--legal-comments=inline','--define:import.meta.url="file:///install/index.html"'],text=True)
page = Path('web/install.html').read_text().replace('@OPTIONS@',''.join(options))
page = page.replace('@LICENSE@',html.escape((sdk/'LICENSE').read_text()))
page = page.replace('@FIRMWARE@','\n'.join(tags))
page = page.replace('@JS@',js)
(build/'MineSynth-Installer.html').write_text(page)
Path('minesynth-pi/index.html').write_bytes((build/'MineSynth-Installer.html').read_bytes())
with ZipFile(build/'MineSynth-Mac.zip', 'w', ZIP_DEFLATED) as archive:
    archive.writestr('MineSynth - Open in Chrome.html', page.encode())

site = build / 'pages'
site.mkdir(exist_ok=True)
(site/'index.html').write_bytes(page.encode())
native = root / 'installer/www'
native.mkdir(exist_ok=True)
(native/'index.html').write_bytes(page.encode())

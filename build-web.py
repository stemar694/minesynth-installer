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

release = json.loads(Path("installer/release.json").read_text())
fw = build / release["file"]
# Fresh Pages builds recover the pinned binary from the existing static release.
# Never overwrite a local firmware build or accept a digest from an HTML file.
if not fw.exists():
    data = re.search(r'octet-stream">([^<]+)', Path("minesynth-pi/index.html").read_text())
    payload = base64.b64decode(data[1], validate=True)
    if hashlib.sha256(payload).hexdigest() != release["sha256"]:
        raise SystemExit("Missing matching firmware for this release")
    fw.write_bytes(payload)
product, image = fm1_install.load_package(fw,False)
raw = fw.read_bytes()
digest = hashlib.sha256(raw).hexdigest()
if product != release['product'] or fm1_install.package_board(image) != 'fm1' or digest != release['sha256']:
    raise SystemExit('Firmware verification failed')
tool = os.getenv('ESBUILD', str(build / 'webtools/package/bin/esbuild'))
js = subprocess.check_output([tool,'web/install.js','--bundle','--preserve-symlinks','--target=es2019',
    '--legal-comments=inline','--define:import.meta.url="file:///install/index.html"'],text=True)
page = Path('web/install.html').read_text().replace('@HASH@',digest)
page = page.replace('@LICENSE@',html.escape((sdk/'LICENSE').read_text()))
page = page.replace('@DATA@',base64.b64encode(raw).decode())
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

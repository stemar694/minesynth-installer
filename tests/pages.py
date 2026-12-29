"""Reject unintended files, external assets and wrong firmware in the Pages site."""
from pathlib import Path
from html.parser import HTMLParser
import base64, hashlib, json, re

class StaticPage(HTMLParser):
    def handle_starttag(self, tag, attrs):
        for name, value in attrs:
            if name in ("src", "srcset", "href", "action", "poster", "data") and value:
                raise ValueError(f"Unexpected asset or URL in {tag}: {name}")

root = Path("build/pages")
page = root / "index.html"
if list(root.iterdir()) != [page] or page.is_symlink():
    raise ValueError("Publish only the generated index.html")
source = page.read_text()
StaticPage().feed(source)
if "url(" in source.split("</style>")[0] or 'id="diagnostics"' not in source:
    raise ValueError("Expected the standalone diagnostics page")
packages = re.findall('octet-stream">([^<]+)',source)
releases = json.loads(Path("installer/release.json").read_text())
assert len(packages) == len(releases) == 8
for i, (data, release) in enumerate(zip(packages, releases)):
    payload = base64.b64decode(data,validate=True)
    assert f'<option value="{i}">{release["version"]} · ' in source
    if hashlib.sha256(payload).hexdigest() != release["sha256"]:
        raise ValueError("Wrong firmware")
print("All eight firmware packages verified.")

"""Builds the phone's page (web/) and compresses it for the finish firmware.

PlatformIO runs this before building "finish"; it does nothing if web/ hasn't
changed. By hand: python tools/build_web.py. Needs Node.js.
"""
import gzip
import subprocess
from pathlib import Path

try:
    Import("env")  # noqa: F821 - defined when PlatformIO runs this
    root = Path(env["PROJECT_DIR"])  # noqa: F821
except NameError:
    root = Path(__file__).resolve().parent.parent

web = root / "web"
page = web / "dist" / "index.html"
packed = web / "dist" / "index.html.gz"
sources = [*web.glob("*.*"), *(web / "src").iterdir()]

if not packed.exists() or packed.stat().st_mtime < max(f.stat().st_mtime for f in sources):
    # In a shell, because npm on Windows is a script
    subprocess.run("npm ci --no-audit --no-fund && npm run build", cwd=web, shell=True, check=True)
    packed.write_bytes(gzip.compress(page.read_bytes()))
    print(f"Phone page: {packed.stat().st_size // 1024} KB compressed")

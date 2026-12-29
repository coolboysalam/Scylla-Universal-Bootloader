"""Fetch compatible stable grblHAL release packages; never flash hardware."""
import argparse
import hashlib
import json
import pathlib
import re
import tempfile
import urllib.request
from urllib.parse import urlparse
from scylla_package import package, MAX_IMAGE, BASE

REPO = "coolboysalam/Scylla-Universal-Bootloader"
PROFILE = "voron-cascade-scylla-v1"
BOARD = "BTT Scylla V1.0"
MCU = "STM32H723VGT6"
VERSION = re.compile(r"v?(\d+)\.(\d+)\.(\d+)")
META = "scylla-grblhal.json"

def version(value):
    match = VERSION.fullmatch(value)
    if not match:
        raise ValueError("Expected stable version x.y.z")
    return tuple(map(int, match.groups()))

def fetch(url, limit):
    if urlparse(url).scheme != "https":
        raise ValueError("HTTPS required")
    request = urllib.request.Request(url, headers={"User-Agent": "Scylla-Updater/0.1", "Accept": "application/vnd.github+json"})
    with urllib.request.urlopen(request, timeout=30) as response:
        if urlparse(response.geturl()).scheme != "https":
            raise ValueError("Insecure redirect")
        data = response.read(limit + 1)
    if len(data) > limit:
        raise ValueError("Download exceeds permitted size")
    return data

def asset(release, name):
    matches = [a for a in release["assets"] if a.get("name") == name]
    if len(matches) != 1:
        raise ValueError("Missing or duplicate release asset: " + name)
    a = matches[0]
    url = a["browser_download_url"]
    parsed = urlparse(url)
    if parsed.scheme != "https" or parsed.netloc != "github.com" or not parsed.path.startswith("/" + REPO + "/releases/download/"):
        raise ValueError("Unexpected release asset URL")
    return a

def checked_download(a, limit, getter=fetch):
    digest = a.get("digest", "")
    if not isinstance(digest, str) or not re.fullmatch(r"sha256:[0-9a-f]{64}", digest):
        raise ValueError("GitHub asset SHA256 is required")
    size = a.get("size")
    if type(size) is not int or not 0 < size <= limit:
        raise ValueError("Invalid asset size")
    data = getter(a["browser_download_url"], limit)
    if len(data) != size or "sha256:" + hashlib.sha256(data).hexdigest() != digest:
        raise ValueError("Asset digest or size mismatch")
    return data

def inspect_release(release, current, getter=fetch):
    if release.get("draft") or release.get("prerelease"):
        raise ValueError("Only stable published releases are supported")
    tag = release["tag_name"]
    if version(tag) <= version(current):
        return None
    meta = json.loads(checked_download(asset(release, META), 16384, getter))
    expected = {"schema": 1, "component": "grblHAL", "board": BOARD, "mcu": MCU,
                "profile": PROFILE, "base": BASE, "version": tag}
    if any(meta.get(k) != v for k, v in expected.items()):
        raise ValueError("Incompatible firmware metadata")
    if meta.get("asset") != "scylla-grblhal.bin" or not re.fullmatch(r"[0-9a-f]{64}", meta.get("sha256", "")):
        raise ValueError("Invalid firmware metadata")
    binary = asset(release, meta["asset"])
    if binary.get("digest") != "sha256:" + meta["sha256"]:
        raise ValueError("Metadata digest differs from GitHub digest")
    return tag, binary, meta

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--current", required=True, help="Installed release version (x.y.z)")
    parser.add_argument("--download", type=pathlib.Path, help="New directory for verified SD package")
    args = parser.parse_args()
    try:
        release = json.loads(fetch("https://api.github.com/repos/" + REPO + "/releases/latest", 1048576))
        result = inspect_release(release, args.current)
        if result is None:
            print("No newer stable release")
            return
        tag, binary, meta = result
        print("Compatible update:", tag)
        print(str(release.get("body") or "")[:8000])
        if args.download:
            data = checked_download(binary, MAX_IMAGE)
            with tempfile.TemporaryDirectory() as tmp:
                source = pathlib.Path(tmp) / "firmware.bin"
                source.write_bytes(data)
                print(json.dumps(package(source, args.download), indent=2))
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.exit(1, f"Update unavailable: {exc}\n")

if __name__ == "__main__":
    main()

"""Build or verify a Gentle distribution from the release source directory."""
import argparse
import hashlib
from pathlib import Path
import re
from zipfile import ZipFile, ZIP_DEFLATED

docs = "BUILD.md CHANGELOG.md GUIDE.txt README.md SECURITY.md VISE-LICENSE.txt".split()
paths = docs + ["plugins/Gentle.asi", "plugins/Gentle.ini"]

def require(condition, message):
    if not condition:
        raise SystemExit(message)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("version")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    v = args.version
    require(re.fullmatch(r"[0-9]+[.][0-9]+[.][0-9]+(?:-[A-Za-z0-9.-]+)?", v), "Invalid version")
    files = {}
    for name in paths:
        path = Path(name)
        require(path.is_file() and not path.is_symlink(), "Missing or linked file " + name)
        files[name] = path.read_bytes()
        require(files[name].strip(), "Empty file " + name)
    guide = files["GUIDE.txt"].decode("utf-8-sig")
    require(guide.startswith(f"GENTLE {v} | DEFAULT CONTROLS |") and
            "QUICK START" in guide[:600], "Update the controls-first guide")
    for name in ("README.md", "CHANGELOG.md", "plugins/Gentle.ini"):
        require(re.search(r"(?<![0-9.])" + re.escape(v) + r"(?![0-9.-])", files[name].decode("utf-8-sig")[:250]),
                "Version mismatch in " + name)
    asi = files["plugins/Gentle.asi"]
    require(asi.startswith(b"MZ") and b"vise_plugin_init" in asi and
            v.encode() + b"\0" in asi, "Check the VISE binary and version")
    out = Path(f"Gentle-{v}.zip")
    if not args.check:
        with ZipFile(out, "w", ZIP_DEFLATED) as archive:
            for name, data in files.items():
                archive.writestr(name, data)
    with ZipFile(out) as archive:
        require(sorted(archive.namelist()) == sorted(paths), "Unexpected ZIP layout")
        for name, data in files.items():
            require(archive.read(name) == data, "Stale or changed file " + name)
    print(hashlib.sha256(out.read_bytes()).hexdigest(), out)

if __name__ == "__main__":
    main()

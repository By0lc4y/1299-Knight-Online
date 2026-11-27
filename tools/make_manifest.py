#!/usr/bin/env python3
"""Patch klasöründeki dosyalardan launcher'ın okuduğu manifest.json'u üretir.

Kullanım:
  python3 tools/make_manifest.py KLASÖR --version 12 [--game-exe Knight1299.exe] [--notice "metin"]
"""
import argparse, hashlib, json, os, sys


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("folder")
    ap.add_argument("--version", type=int, required=True)
    ap.add_argument("--game-exe", default="Knight1299.exe")
    ap.add_argument("--notice", default="")
    a = ap.parse_args()

    files = []
    for root, _dirs, names in os.walk(a.folder):
        for n in sorted(names):
            if n == "manifest.json":
                continue
            full = os.path.join(root, n)
            rel = os.path.relpath(full, a.folder).replace(os.sep, "/")
            files.append({"path": rel, "sha256": sha256(full), "size": os.path.getsize(full)})
    files.sort(key=lambda f: f["path"])
    if not any(f["path"] == a.game_exe for f in files):
        print(f"uyarı: {a.game_exe} klasörde yok", file=sys.stderr)

    manifest = {"version": a.version, "game_exe": a.game_exe, "notice": a.notice, "files": files}
    with open(os.path.join(a.folder, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=1)
    print(f"manifest.json: sürüm {a.version}, {len(files)} dosya")


if __name__ == "__main__":
    main()

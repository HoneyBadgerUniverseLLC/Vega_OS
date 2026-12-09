#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Copy the initial SD payload without overwriting different existing files."""
import hashlib
from pathlib import Path
import shutil
import sys

root=Path(__file__).resolve().parents[1]/"sdcard"
if len(sys.argv)!=2:
    raise SystemExit("Usage: python3 tools/prepare_sd.py /Volumes/Vega_OS")
dest=Path(sys.argv[1])
if not dest.is_dir() or not dest.is_mount():
    raise SystemExit("Destination must be a mounted filesystem.")
files=[p for p in sorted(root.rglob("*")) if p.is_file()]
for p in files:
    target=dest/p.relative_to(root)
    if target.exists() and (not target.is_file() or target.read_bytes()!=p.read_bytes()):
        raise SystemExit(f"Conflicting file, refusing to overwrite: {target}")
for p in files:
    target=dest/p.relative_to(root)
    target.parent.mkdir(parents=True,exist_ok=True)
    if not target.exists():
        shutil.copyfile(p,target)
    digest=hashlib.sha256(target.read_bytes()).hexdigest()
    if digest!=hashlib.sha256(p.read_bytes()).hexdigest():
        raise SystemExit(f"Verification failed: {target}")
    print(digest, p.relative_to(root))
print(f"Verified {len(files)} files")

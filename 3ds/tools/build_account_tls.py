#!/usr/bin/env python3
"""Compile bundled upstream mbedTLS locally; never installs packages or uses network."""
import hashlib
import os
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

root = Path(__file__).resolve().parents[1]
vendor = root / "third_party/mbedtls"
build = root / "build/account_tls"
build.mkdir(parents=True, exist_ok=True)
devkit = Path(os.environ.get("DEVKITARM", "/opt/devkitpro/devkitARM"))
sdk = Path(os.environ.get("DEVKITPRO", "/opt/devkitpro"))
cc, ar = devkit / "bin/arm-none-eabi-gcc", devkit / "bin/arm-none-eabi-ar"
sources = sorted((vendor / "library").glob("*.c"))
if len(sources) < 80:
    raise SystemExit("Bundled mbedTLS sources are missing or incomplete.")
flags = ["-O2", "-g", "-ffunction-sections", "-fdata-sections", "-mword-relocations", "-march=armv6k", "-mtune=mpcore", "-mfloat-abi=hard", "-mtp=soft", "-D__3DS__", '-DMBEDTLS_CONFIG_FILE="account_tls_config.h"']
flags += ["-I" + str(p) for p in [root / "include", vendor / "include", vendor / "library", sdk / "libctru/include"]]
hashing = hashlib.sha256(str(cc).encode() + repr(flags).encode())
for p in sorted((vendor / "include").rglob("*.h")) + sorted((vendor / "library").glob("*.h")) + [root / "include/account_tls_config.h"]:
    hashing.update(p.read_bytes())
signature = hashing.hexdigest()
def compile_one(source):
    obj = build / (source.stem + ".o")
    mark = build / (source.stem + ".sha256")
    expected = hashlib.sha256(source.read_bytes() + signature.encode()).hexdigest()
    if not obj.exists() or not mark.exists() or mark.read_text() != expected:
        result = subprocess.run([str(cc)] + flags + ["-c", str(source), "-o", str(obj)], capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(source.name + "\n" + result.stdout + result.stderr)
        mark.write_text(expected)
    return obj
with ThreadPoolExecutor(max_workers=2) as pool:
    objects = list(pool.map(compile_one, sources))
library = build / "libaccount_tls.a"
if not library.exists() or any(obj.stat().st_mtime > library.stat().st_mtime for obj in objects):
    subprocess.run([str(ar), "rcs", str(library)] + [str(o) for o in objects], check=True)
print(f"Account TLS 1.2: {len(objects)} upstream mbedTLS units ready")

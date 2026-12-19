#!/usr/bin/env python3
"""Run offline tests. No network request or real account is used."""
import os
import shutil
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
compiler = os.environ.get("CXX") or shutil.which("clang++") or shutil.which("g++")
if not compiler:
    raise SystemExit("Install a C++17 host compiler to run the offline tests.")
subprocess.run(["python3", str(root / "tools/export_account_ids.py")], check=True)
with tempfile.TemporaryDirectory(prefix="pokesurvivor-account-") as directory:
    tmp = Path(directory)
    flags = [compiler, "-std=c++17", "-Wall", "-Wextra", "-Wno-unused-variable", "-g", "-fsanitize=address,undefined"]
    flags += ["-I" + str(root / part) for part in ["include", "source", "tests"]]
    def build_and_run(name, sources, args):
        target = tmp / name
        subprocess.run(flags + [str(s) for s in sources] + ["-o", str(target)], check=True)
        subprocess.run([str(target)] + [str(a) for a in args], check=True)
    fixture = root / "tests/account-cloud-fixture.json"
    build_and_run("import-test", [root / "tests/account_test.cpp"], [fixture, tmp / "storage"])
    build_and_run("http-test", [root / "tests/account_http_test.cpp"], [])
    # Use the production client; only its hardware include is substituted.
    client = (root / "source/account.cpp").read_text()
    assert client.count('#include "game.h"') == 1
    host = tmp / "account-host.cpp"
    host.write_text(client.replace('#include "game.h"', '#include "account_platform.h"'))
    build_and_run("session-test", [host, root / "tests/account_session_test.cpp"], [fixture])

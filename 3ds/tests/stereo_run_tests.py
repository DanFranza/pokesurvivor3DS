#!/usr/bin/env python3
"""Host geometry regression tests. No 3DS SDK, display, or console required."""
from pathlib import Path
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix="pokesurvivor-stereo-tests-") as temp:
    binary = Path(temp) / "stereo_depth_test"
    subprocess.run([
        os.environ.get("CXX", "clang++"), "-std=c++17", "-Wall", "-Wextra", "-Werror", "-O1",
        "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
        "-I" + str(root / "tests/stereo_mock"), "-I" + str(root / "source"),
        str(root / "tests/stereo_depth_test.cpp"), str(root / "source/stereo.cpp"),
        "-o", str(binary),
    ], check=True)
    subprocess.run([str(binary)], check=True)

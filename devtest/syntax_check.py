"""Syntax-checks a translation unit with the NDK's own clang, reusing the exact flags the
Android build used (from compile_commands.json) but compiling to nothing.

Usage: python devtest/syntax_check.py [path-fragment ...]
"""
import json
import os
import re
import subprocess
import sys

ROOT = r"E:\SotC-Android"
DB = os.path.join(ROOT, r"app\.cxx\Debug\i2s3g4n5\arm64-v8a\compile_commands.json")

db = json.load(open(DB, encoding="utf-8"))
targets = [t.replace("/", "\\") for t in
           (sys.argv[1:] or ["amdgpu\\liverpool.cpp", "renderer_vulkan\\vk_rasterizer.cpp"])]

for e in db:
    path = e["file"]
    if not any(t in path for t in targets):
        continue
    cmd = e["command"]
    # Compile to nothing instead of an object file.
    cmd = re.sub(r"\s-c\s", " -fsyntax-only ", cmd, count=1)
    cmd = re.sub(r'\s-o\s+("[^"]+"|\S+)', "", cmd, count=1)
    print("=== checking", os.path.basename(path), flush=True)
    p = subprocess.run(cmd, shell=True, capture_output=True, text=True, cwd=ROOT)
    err = p.stderr
    errors = [ln for ln in err.splitlines() if re.search(r"\berror\b", ln)]
    for ln in errors[:30]:
        print(ln, flush=True)
    print("errors:", len(errors), "exit:", p.returncode, flush=True)

"""Downloads the Android SDK components the build needs (NDK, platform, build-tools, cmake)
into the local SDK folder. Run with: python3 devtest/get_sdk.py"""
import os
import re
import shutil
import urllib.request
import zipfile

SDK = r"E:\Hokkaido Fork\android-sdk"
TMP = r"E:\SotC-Android\devtest\tmp"
REPO = "https://dl.google.com/android/repository/repository2-3.xml"
os.makedirs(TMP, exist_ok=True)


def fetch(url, dest):
    if os.path.exists(dest) and os.path.getsize(dest) > 0:
        print("have", os.path.basename(dest), flush=True)
        return dest
    print("downloading", url, flush=True)
    with urllib.request.urlopen(url, timeout=300) as r, open(dest, "wb") as f:
        while True:
            chunk = r.read(1 << 20)
            if not chunk:
                break
            f.write(chunk)
    print("got", os.path.basename(dest), os.path.getsize(dest) // (1 << 20), "MB", flush=True)
    return dest


repo_path = os.path.join(TMP, "repo.xml")
fetch(REPO, repo_path)
data = open(repo_path, encoding="utf-8", errors="replace").read()


def urls_for(pkg):
    m = re.search(r'<remotePackage path="%s"(.*?)</remotePackage>' % re.escape(pkg), data, re.S)
    if not m:
        return []
    return re.findall(r"<url>([^<]+)</url>", m.group(1))


def pick(urls, kind):
    """The windows archive of a package."""
    win = [u for u in urls if "windows" in u.lower() and u.endswith(".zip")]
    if win:
        return win[0]
    plain = [u for u in urls if u.endswith(".zip")]
    return plain[0] if plain else None


jobs = [
    ("ndk;28.2.13676358", os.path.join(SDK, "ndk")),
    ("build-tools;36.0.0", os.path.join(SDK, "build-tools")),
    ("platforms;android-36", os.path.join(SDK, "platforms")),
    ("cmake;3.31.5", os.path.join(SDK, "cmake")),
]

for pkg, into in jobs:
    name = pkg.split(";")[1]
    dst = os.path.join(into, name)
    if os.path.isdir(dst) and os.listdir(dst):
        print("installed already", pkg, flush=True)
        continue
    url = pick(urls_for(pkg), pkg)
    if not url:
        print("SKIP (no url)", pkg, flush=True)
        continue
    if not url.startswith("http"):
        url = "https://dl.google.com/android/repository/" + url
    zp = os.path.join(TMP, os.path.basename(url))
    fetch(url, zp)
    work = os.path.join(TMP, "unzip_" + name)
    if os.path.isdir(work):
        shutil.rmtree(work)
    os.makedirs(work)
    print("unzipping", os.path.basename(zp), flush=True)
    with zipfile.ZipFile(zp) as z:
        z.extractall(work)
    top = [e for e in os.listdir(work) if os.path.isdir(os.path.join(work, e))]
    if len(top) != 1:
        print("UNEXPECTED layout", pkg, top, flush=True)
        continue
    os.makedirs(into, exist_ok=True)
    if os.path.isdir(dst):
        shutil.rmtree(dst)
    shutil.move(os.path.join(work, top[0]), dst)
    print("installed", pkg, "->", dst, flush=True)

print("done", flush=True)

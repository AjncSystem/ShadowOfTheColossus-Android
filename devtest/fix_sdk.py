"""Accepts the Android SDK licences and installs build-tools 35.0.0 (the AGP default)."""
import os
import re
import shutil
import urllib.request
import zipfile

SDK = r"E:\Hokkaido Fork\android-sdk"
TMP = r"E:\SotC-Android\devtest\tmp"

lic = os.path.join(SDK, "licenses")
os.makedirs(lic, exist_ok=True)
open(os.path.join(lic, "android-sdk-license"), "w").write(
    "\n".join(["8933bad161af4178b1185d1a37fbf41ea5269c55",
               "d56f5187479451eabf01fb78af6dfcb131a6481e",
               "24333f8a63b6825ea9c5514f83c2829b004d1fee"]) + "\n")
open(os.path.join(lic, "android-sdk-preview-license"), "w").write(
    "84831b9409646a918e30573bab4c9c91346d8abd\n")
open(os.path.join(lic, "android-sdk-arm-dbt-license"), "w").write(
    "859f317696f67ef3d7f30a50a5560e7834b43903\n")
print("licenses written", flush=True)

repo = os.path.join(TMP, "repo.xml")
if not os.path.exists(repo):
    with urllib.request.urlopen("https://dl.google.com/android/repository/repository2-3.xml",
                                timeout=300) as r, open(repo, "wb") as f:
        f.write(r.read())
data = open(repo, encoding="utf-8", errors="replace").read()
m = re.search(r'<remotePackage path="build-tools;35\.0\.0"(.*?)</remotePackage>', data, re.S)
urls = re.findall(r"<url>([^<]+)</url>", m.group(1))
url = [u for u in urls if "windows" in u.lower()][0]
if not url.startswith("http"):
    url = "https://dl.google.com/android/repository/" + url
zp = os.path.join(TMP, os.path.basename(url))
print("fetch", url, flush=True)
with urllib.request.urlopen(url, timeout=300) as r, open(zp, "wb") as f:
    while True:
        c = r.read(1 << 20)
        if not c:
            break
        f.write(c)
work = os.path.join(TMP, "unzip_bt35")
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
with zipfile.ZipFile(zp) as z:
    z.extractall(work)
top = [e for e in os.listdir(work) if os.path.isdir(os.path.join(work, e))]
dst = os.path.join(SDK, "build-tools", "35.0.0")
shutil.rmtree(dst, ignore_errors=True)
shutil.move(os.path.join(work, top[0]), dst)
os.remove(zp)
print("installed build-tools 35.0.0 ->", dst, flush=True)

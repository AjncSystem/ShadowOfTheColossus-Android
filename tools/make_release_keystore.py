#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Creates the release keystore and the keystore.properties that app/build.gradle reads.

The keystore signs the published APK. Keep both files out of the repository's history and back
them up: if the keystore is lost, Android refuses any update to the app already installed (the
signature has to match), and the app has to be reinstalled from scratch.

    python3 tools/make_release_keystore.py

The password is generated here and written to keystore.properties; it is never printed.
"""
import argparse
import os
import secrets
import shutil
import subprocess
import sys
from pathlib import Path

DNAME = "CN=ShadowOfTheColossus-Android, O=AjncSystem, C=BR"


def find_keytool(explicit):
    candidates = []
    if explicit:
        candidates.append(explicit)
    java_home = os.environ.get("JAVA_HOME")
    if java_home:
        candidates.append(str(Path(java_home) / "bin" / ("keytool.exe" if os.name == "nt" else "keytool")))
    found = shutil.which("keytool")
    if found:
        candidates.append(found)
    for candidate in candidates:
        if candidate and Path(candidate).exists():
            return candidate
    return None


def main():
    root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description="Creates the release keystore.")
    parser.add_argument("--alias", default="sotc")
    parser.add_argument("--store", default="release.keystore")
    parser.add_argument("--properties", default="keystore.properties")
    parser.add_argument("--keytool", default=os.environ.get("SOTC_KEYTOOL"))
    parser.add_argument("--force", action="store_true",
                        help="overwrite an existing keystore (the published app can no longer be updated in place)")
    args = parser.parse_args()

    store = (root / args.store).resolve()
    props = (root / args.properties).resolve()

    for path, what in ((store, "keystore"), (props, "properties file")):
        if path.exists() and not args.force:
            print(f"ERROR: {path} already exists; refusing to overwrite the {what}.")
            print("       Move it aside first (--force overwrites it).")
            return 1

    keytool = find_keytool(args.keytool)
    if not keytool:
        print("ERROR: keytool not found; set JAVA_HOME or SOTC_KEYTOOL.")
        return 1

    password = secrets.token_hex(24)
    env = dict(os.environ)
    env["SOTC_KEYSTORE_PW"] = password
    base = [keytool, "-genkeypair", "-v",
            "-keystore", str(store), "-alias", args.alias,
            "-keyalg", "RSA", "-keysize", "4096", "-validity", "10000",
            "-dname", DNAME]
    # -storepass:env keeps the password out of the command line; older keytools reject it.
    result = subprocess.run(base + ["-storepass:env", "SOTC_KEYSTORE_PW",
                                    "-keypass:env", "SOTC_KEYSTORE_PW"],
                            capture_output=True, text=True, env=env)
    if result.returncode != 0:
        result = subprocess.run(base + ["-storepass", password, "-keypass", password],
                                capture_output=True, text=True, env=env)
    if result.returncode != 0:
        print(result.stdout + result.stderr)
        return result.returncode

    props.write_text(
        f"# Release signing of the APK. Keep this file and {args.store} out of the repository and\n"
        f"# back them up: losing them means the app can no longer be updated in place.\n"
        f"storeFile={args.store}\n"
        f"storePassword={password}\n"
        f"keyAlias={args.alias}\n"
        f"keyPassword={password}\n",
        encoding="utf-8")

    print(f"keystore:   {store}")
    print(f"properties: {props}")
    print("Back up both files somewhere outside this repository.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

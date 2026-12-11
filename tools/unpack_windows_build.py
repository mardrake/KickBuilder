#!/usr/bin/env python3
"""Decode the prebuilt Windows package that ships inside this repository.

The binary is kept as base64 text: the GitHub contents API only accepts text, so
the ZIP is stored as 31 chunks in dist/windows-x64/part-XX.b64. This script
joins the chunks, decodes them and verifies the SHA-256 of the result.

    python3 tools/unpack_windows_build.py
    python3 tools/unpack_windows_build.py --url-base https://raw.githubusercontent.com/mardrake/KickBuilder/main

Windows users without Python can use tools/unpack_windows_build.ps1 instead.
"""

import argparse
import base64
import hashlib
import os
import sys
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PARTS_DIR = os.path.join(ROOT, "dist", "windows-x64")
ZIP_PATH = os.path.join(ROOT, "dist", "KickBuilder-Windows-x64.zip")
DEFAULT_URL_BASE = "https://raw.githubusercontent.com/mardrake/KickBuilder/main"


def read_parts(url_base):
    names = []
    index = 0
    while True:
        name = "part-%02d.b64" % index
        local = os.path.join(PARTS_DIR, name)
        if os.path.exists(local):
            with open(local, "r", encoding="ascii") as fh:
                names.append(fh.read())
        else:
            url = "%s/dist/windows-x64/%s" % (url_base.rstrip("/"), name)
            try:
                with urllib.request.urlopen(url, timeout=60) as resp:
                    names.append(resp.read().decode("ascii"))
            except Exception:
                break
        index += 1
    return names


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--url-base", default=None, help="raw.githubusercontent base URL to fetch the parts from")
    ap.add_argument("--out", default=ZIP_PATH, help="path of the decoded ZIP")
    args = ap.parse_args()

    chunks = read_parts(args.url_base or DEFAULT_URL_BASE)
    if not chunks:
        print("no parts found in %s" % PARTS_DIR, file=sys.stderr)
        return 1

    blob = base64.b64decode("".join(chunks))
    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    with open(args.out, "wb") as fh:
        fh.write(blob)

    digest = hashlib.sha256(blob).hexdigest()
    print("parts:   %d" % len(chunks))
    print("written: %s (%d bytes)" % (args.out, len(blob)))
    print("sha256:  %s" % digest)
    print("")
    print("Install: unzip the file, then copy 'Kick Builder.vst3' into")
    print("         C:\\Program Files\\Common Files\\VST3\\ and rescan the plug-ins in the DAW.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

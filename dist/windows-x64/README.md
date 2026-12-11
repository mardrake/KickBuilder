# Prebuilt Windows package

`KickBuilder-Windows-x64.zip` is stored here as base64 text, split into 31 chunks
(`part-00.b64` ... `part-30.b64`). GitHub's contents API only accepts text, so a
binary file cannot be committed directly.

* `SHA256SUMS.txt` - SHA-256 of the decoded ZIP.
* `../..`/`tools/unpack_windows_build.py` - decoder (Python 3, no dependencies).
* `../../tools/unpack_windows_build.ps1` - decoder for Windows without Python.

```bash
git clone https://github.com/mardrake/KickBuilder.git
cd KickBuilder
python3 tools/unpack_windows_build.py
```

```powershell
git clone https://github.com/mardrake/KickBuilder.git
cd KickBuilder
powershell -ExecutionPolicy Bypass -File tools\unpack_windows_build.ps1
```

The result is `dist/KickBuilder-Windows-x64.zip` - it contains the VST3 bundle
(`Kick Builder.vst3`), the standalone application and this README.

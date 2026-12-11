# Decode the prebuilt Windows package that ships inside this repository.
# The ZIP is stored as base64 text in dist\windows-x64\part-XX.b64.
#
#   powershell -ExecutionPolicy Bypass -File tools\unpack_windows_build.ps1

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$parts = Get-ChildItem (Join-Path $root "dist\windows-x64\part-*.b64") | Sort-Object Name
if (-not $parts) { throw "no parts found in dist\windows-x64" }

$b64 = ($parts | ForEach-Object { (Get-Content -Raw $_.FullName) -replace "\s", "" }) -join ""
$zip = Join-Path $root "dist\KickBuilder-Windows-x64.zip"
[IO.File]::WriteAllBytes($zip, [Convert]::FromBase64String($b64))

$hash = (Get-FileHash -Algorithm SHA256 $zip).Hash.ToLower()
Write-Host ("written: " + $zip + " (" + (Get-Item $zip).Length + " bytes)")
Write-Host ("sha256:  " + $hash)
Write-Host ""
Write-Host "Install: expand the zip, then copy 'Kick Builder.vst3' into"
Write-Host "         C:\Program Files\Common Files\VST3\ and rescan the plug-ins in the DAW."

#!/usr/bin/env python3
"""Writes the VST3 moduleinfo.json for a built bundle.

JUCE normally runs a small helper program to do this. When the plugin is cross
compiled the helper would be a Windows executable, so it cannot run on the build
machine - this script writes the same file instead.

usage: make_vst3_manifest.py <bundle.vst3> [--sdk-version 'VST 3.7.8']
"""
import argparse
import json
import re
from pathlib import Path


def sdk_version(juce_root: Path) -> str:
    header = juce_root / 'modules/juce_audio_processors/format_types/VST3_SDK/pluginterfaces/vst/vsttypes.h'
    if header.exists():
        m = re.search(r'#define\s+kVstVersionString\s+"([^"]+)"', header.read_text(errors='ignore'))
        if m:
            return m.group(1)
    return 'VST 3.7.8'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('bundle')
    ap.add_argument('--name', default='Kick Builder')
    ap.add_argument('--vendor', default='Kick Builder Project')
    ap.add_argument('--version', default='1.0.0')
    ap.add_argument('--sdk-version', default=None)
    ap.add_argument('--juce-root', default=None)
    ap.add_argument('--manufacturer-cid', default='ABCDEF019182FAEB')
    ap.add_argument('--plugin-cid', default='4B626B624B626275')
    args = ap.parse_args()

    bundle = Path(args.bundle)
    out = bundle / 'Contents' / 'Resources' / 'moduleinfo.json'
    out.parent.mkdir(parents=True, exist_ok=True)

    sdk = args.sdk_version
    if sdk is None:
        root = Path(args.juce_root) if args.juce_root else bundle
        sdk = sdk_version(root)

    m = args.manufacturer_cid
    p = args.plugin_cid
    sub = ['Instrument', 'Drum', 'Synth']

    def cls(cid, category, flags):
        return {
            'CID': cid,
            'Category': category,
            'Name': args.name,
            'Vendor': args.vendor,
            'Version': args.version,
            'SDKVersion': sdk,
            **({'Sub Categories': sub} if category != 'Plugin Compatibility Class' else {}),
            'Class Flags': flags,
            'Cardinality': 2147483647,
            'Snapshots': [],
        }

    info = {
        'Name': args.name,
        'Version': args.version,
        'Factory Info': {
            'Vendor': args.vendor,
            'URL': '',
            'E-Mail': '',
            'Flags': {
                'Unicode': True,
                'Classes Discardable': False,
                'Component Non Discardable': False,
            },
        },
        'Classes': [
            cls(m + p, 'Audio Module Class', 2),
            cls('ABCDEF011234ABCD' + p, 'Component Controller Class', 2),
            cls('ABCDEF01C0DEF00D' + p, 'Plugin Compatibility Class', 0),
        ],
    }
    out.write_text(json.dumps(info, indent=2))
    print('wrote', out)


if __name__ == '__main__':
    main()
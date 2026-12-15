#!/usr/bin/env python3
"""Writes a local stand-in for a GitHub release, to test the update check and the auto-update without a public
release (docs/update-test.md).

    python3 tools/make_update_test.py <ExtendedShops-Setup-X.exe> <test folder> [--restart yes|no] [--bad-hash]

The test folder gets the Setup and release.json in the form of GitHub's releases/latest answer: tag, notes (with the
"Restart needed:" line the mod reads) and the Setup as an asset with its size and SHA-256 ("digest"). --bad-hash
writes a wrong SHA-256, so the download must be refused and deleted (UPD-E01). The mod reads the folder only with
developer=1 and [Developer] update_test_folder set to it.
"""
import argparse
import hashlib
import json
import re
import shutil
from pathlib import Path


def main() -> None:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("setup", type=Path)
    p.add_argument("folder", type=Path)
    p.add_argument("--restart", choices=["yes", "no"], default="no")
    p.add_argument("--bad-hash", action="store_true")
    a = p.parse_args()

    m = re.fullmatch(r"ExtendedShops-Setup-(\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?)\.exe", a.setup.name)
    if not m:
        raise SystemExit("the Setup must be named ExtendedShops-Setup-<version>.exe")
    version = m.group(1)
    a.folder.mkdir(parents=True, exist_ok=True)
    target = a.folder / a.setup.name
    if target.resolve() != a.setup.resolve():
        shutil.copyfile(a.setup, target)
    data = target.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    if a.bad_hash:
        digest = ("0" if digest[0] != "0" else "1") + digest[1:]
    notes = (
        f"## [{version}] - update test\n\n### Highlights\n\n"
        "- A local test of the update, not a real release.\n\n"
        f"Restart needed: {a.restart}\n\n### Changed\n\n- Nothing: this package only tests the update itself.\n"
    )
    release = {
        "tag_name": f"v{version}",
        "name": f"ExtendedShops {version} (update test)",
        "draft": False,
        "prerelease": False,
        "body": notes,
        "assets": [
            {
                "name": a.setup.name,
                "size": len(data),
                "digest": f"sha256:{digest}",
                "browser_download_url": "https://github.com/iMex6K/ExtendedShops/releases/download/"
                f"v{version}/{a.setup.name}",
            }
        ],
    }
    (a.folder / "release.json").write_text(json.dumps(release, indent=2) + "\n", encoding="utf-8")
    print(f"{a.folder / 'release.json'}: v{version}, {len(data)} bytes, sha256 {digest}, restart {a.restart}"
          + (" (WRONG hash on purpose)" if a.bad_hash else ""))


if __name__ == "__main__":
    main()

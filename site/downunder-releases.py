#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors
"""Copy stable release firmware and its verified checksums into the Pages build."""

import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

VERSION = re.compile(r"v(\d+)\.(\d+)(?:\.(\d+))?")


def gh(*args):
    return subprocess.check_output(["gh", *args], text=True)


def main():
    root = Path(sys.argv[1])
    repo = sys.argv[2]
    image = sys.argv[3]
    board = re.fullmatch(r"rfoundry_([a-z0-9_]+)\.bin", image).group(1)
    releases = json.loads(gh("api", "--paginate", "--slurp", f"repos/{repo}/releases?per_page=100"))
    versions = []
    for release in (entry for page in releases for entry in page):
        tag = release["tag_name"]
        match = VERSION.fullmatch(tag)
        assets = {a["name"] for a in release["assets"] if a["state"] == "uploaded"}
        if not match or release["draft"] or release["prerelease"] or not {image, "SHA256SUMS"} <= assets:
            continue
        folder = root / "downunder-firmware" / tag
        folder.mkdir(parents=True, exist_ok=True)
        gh("release", "download", tag, "--repo", repo, "--pattern", image, "--pattern", "SHA256SUMS",
           "--dir", str(folder), "--clobber")
        hashes = [line.split() for line in (folder / "SHA256SUMS").read_text().splitlines()]
        digest = hashlib.sha256((folder / image).read_bytes()).hexdigest()
        if [digest, image] not in hashes:
            raise ValueError(f"{tag}: firmware checksum mismatch")
        major, minor, patch = match.groups()
        versions.append(((int(major), int(minor), int(patch or 0)),
                         {"version": tag, "prerelease": release["prerelease"], "sha256": digest, "board": board}))
    versions.sort(key=lambda item: item[0], reverse=True)
    entries = [entry for _, entry in versions]
    latest = None
    if entries:
        published_latest = json.loads(gh("api", f"repos/{repo}/releases/latest"))["tag_name"]
        latest = published_latest if any(entry["version"] == published_latest for entry in entries) else entries[0]["version"]
    (root / "data" / "downunder-releases.json").write_text(json.dumps({"latest": latest, "releases": entries}) + "\n")


if __name__ == "__main__":
    main()

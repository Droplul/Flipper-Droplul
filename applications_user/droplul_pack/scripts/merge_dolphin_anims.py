#!/usr/bin/env python3
"""Merge custom SD animations into the official compiled /ext/dolphin tree.

Keeps every official animation and appends unique custom ones from the
sibling tree flipper-dolphin-100/sd/dolphin (400 levelled anims). Skips Crypto Live names.
"""
from __future__ import annotations

import os
import shutil
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
DEFAULT_CUSTOM = REPO.parent / "flipper-dolphin-100" / "sd" / "dolphin"
OFFICIAL_MANIFEST = REPO / "assets" / "dolphin" / "external" / "manifest.txt"
SKIP_NAME = ("crypto live", "cryptolive", "cryptolivenl", "@cryptolivenl")


def configured_path(env_name: str, default: Path) -> Path | None:
    """Resolve an asset path. None means "skip this source".

    DROPLUL_BUNDLE_SD_ASSETS=0 disables optional SD asset bundling.
    An empty env override also skips. A set-but-missing path fails the build.
    """
    flag = os.environ.get("DROPLUL_BUNDLE_SD_ASSETS", "1").strip().lower()
    if flag in ("0", "false", "no"):
        return None
    raw = os.environ.get(env_name)
    if raw is not None:
        if raw.strip() == "":
            return None
        return Path(raw)
    return default


def is_blocked(name: str) -> bool:
    low = name.lower()
    return any(s in low for s in SKIP_NAME)


def existing_names(manifest: Path) -> set[str]:
    names: set[str] = set()
    if not manifest.is_file():
        return names
    for line in manifest.read_text(errors="replace").splitlines():
        if line.startswith("Name: "):
            names.add(line.split(":", 1)[1].strip())
    return names


def custom_blocks(manifest: Path, skip: set[str]) -> list[str]:
    text = manifest.read_text(errors="replace")
    blocks: list[str] = []
    current: list[str] = []
    current_name = ""
    for line in text.splitlines():
        if line.startswith("Name: "):
            if current and current_name and current_name not in skip and not is_blocked(current_name):
                blocks.append("\n".join(current).strip() + "\n")
            current = [line]
            current_name = line.split(":", 1)[1].strip()
        elif line.startswith("Filetype:") or line.startswith("Version:"):
            continue
        else:
            if current:
                current.append(line)
    if current and current_name and current_name not in skip and not is_blocked(current_name):
        blocks.append("\n".join(current).strip() + "\n")
    return blocks


def main(argv: list[str]) -> int:
    if len(argv) < 2:
        print("usage: merge_dolphin_anims.py <official_dolphin_out_dir>", file=sys.stderr)
        return 2
    dest = Path(argv[1])
    # Official builder may write dest/ or dest/dolphin/
    if (dest / "manifest.txt").is_file():
        out = dest
    elif (dest / "dolphin" / "manifest.txt").is_file():
        out = dest / "dolphin"
    else:
        print(f"No manifest in {dest}", file=sys.stderr)
        return 1
    custom = configured_path("DROPLUL_DOLPHIN_DIR", DEFAULT_CUSTOM)
    if custom is None:
        print("Skipping custom dolphin merge (DROPLUL_BUNDLE_SD_ASSETS disabled)")
        leftover = Path(__file__).resolve().parents[1] / "resources" / "dolphin_themes"
        if leftover.is_dir():
            shutil.rmtree(leftover)
            print(f"Removed leftover theme packs from {leftover}")
        (out / ".droplul_merged").write_text("skipped\n", encoding="utf-8")
        return 0
    if not custom.is_dir():
        print(f"ERROR: custom dolphin dir missing: {custom}", file=sys.stderr)
        print("Set DROPLUL_DOLPHIN_DIR to a valid path or DROPLUL_BUNDLE_SD_ASSETS=0", file=sys.stderr)
        return 1

    official = existing_names(OFFICIAL_MANIFEST) if OFFICIAL_MANIFEST.is_file() else existing_names(out / "manifest.txt")
    # Drop leftovers from an older merge (e.g. v2's 108 anims) so /ext/dolphin
    # is official stock + the current custom pack only.
    current = existing_names(out / "manifest.txt")
    keep = official | set()
    if (custom / "manifest.txt").is_file():
        for line in (custom / "manifest.txt").read_text(errors="replace").splitlines():
            if line.startswith("Name: "):
                keep.add(line.split(":", 1)[1].strip())
    stale = current - official  # remove previously merged custom names first
    # Rewrite dest back to official-only, then append current custom below.
    if OFFICIAL_MANIFEST.is_file() and current != official:
        for name in sorted(current - official):
            stale_dir = out / name
            if stale_dir.is_dir():
                shutil.rmtree(stale_dir)
        shutil.copy2(OFFICIAL_MANIFEST, out / "manifest.txt")
        official = existing_names(out / "manifest.txt")
        print(f"Reset dolphin tree to {len(official)} official animations (dropped leftovers)")

    official = existing_names(out / "manifest.txt")
    blocks = custom_blocks(custom / "manifest.txt", official)
    copied = 0
    for block in blocks:
        name = ""
        for line in block.splitlines():
            if line.startswith("Name: "):
                name = line.split(":", 1)[1].strip()
                break
        src = custom / name
        if not src.is_dir():
            print("missing anim dir", name)
            continue
        shutil.copytree(src, out / name, dirs_exist_ok=True)
        copied += 1
    if blocks:
        with (out / "manifest.txt").open("a", encoding="utf-8") as fh:
            if not fh.tell() and False:
                pass
            fh.write("\n")
            for block in blocks:
                fh.write(block)
                fh.write("\n")
    # marker for scons
    (out / ".droplul_merged").write_text(f"added {copied}\n", encoding="utf-8")
    print(f"Merged {copied} custom animations into {out} (official kept: {len(official)})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))

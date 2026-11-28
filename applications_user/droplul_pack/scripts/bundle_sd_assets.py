#!/usr/bin/env python3
"""Bundle theme packs, music and (optionally) extra assets onto the SD pack.

Themes come from dolphin_themes-all.zip -> resources/dolphin_themes/.
FMF jingles from flipper-sounds go to resources/music_player/.
Custom dolphin animations are merged later into the official /ext/dolphin
output (see merge_dolphin_anims.py) so we do not fight the official copytree.

No Crypto Live / @CryptoLiveNL content is copied.
"""
from __future__ import annotations

import os
import shutil
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().owners if False else Path(__file__).resolve()
REPO = ROOT.parents[3]  # /workspace/flipper
# script is applications_user/droplul_pack/scripts/bundle_sd_assets.py -> parents[3] is flipper
PACK_RES = ROOT.parents[1] / "resources"
DEFAULT_THEMES_ZIP_V3 = Path("/workspace/flipper-dolphin-100/zips/flipper-dolphin-100-dolphin_themes-only.zip")
DEFAULT_THEMES_SD_V3 = Path("/workspace/flipper-dolphin-100/sd/dolphin_themes")
DEFAULT_THEMES_ZIP = Path("/workspace/flipper-firmware-features/zips/dolphin_themes-all.zip")
DEFAULT_THEMES_SD = Path("/workspace/flipper-firmware-features/sd/dolphin_themes")
DEFAULT_SOUNDS_FMF = Path("/workspace/flipper-sounds/fmf")

SKIP_NAME = ("crypto live", "cryptolive", "cryptolivenl", "@cryptolivenl")


def configured_path(env_name: str, default: Path) -> Path | None:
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


def main() -> int:
    PACK_RES.mkdir(parents=True, exist_ok=True)
    dest_themes = PACK_RES / "dolphin_themes"
    if dest_themes.exists():
        shutil.rmtree(dest_themes)
    dest_themes.mkdir(parents=True)

    themes_sd_v3 = configured_path("DROPLUL_THEMES_DIR", DEFAULT_THEMES_SD_V3)
    themes_zip_v3 = configured_path("DROPLUL_THEMES_ZIP", DEFAULT_THEMES_ZIP_V3)
    themes_sd = configured_path("DROPLUL_THEMES_DIR_FALLBACK", DEFAULT_THEMES_SD)
    themes_zip = configured_path("DROPLUL_THEMES_ZIP_FALLBACK", DEFAULT_THEMES_ZIP)
    sounds_fmf = configured_path("DROPLUL_SOUNDS_FMF", DEFAULT_SOUNDS_FMF)

    skip_themes = os.environ.get("DROPLUL_BUNDLE_SD_ASSETS", "1").strip().lower() in (
        "0",
        "false",
        "no",
    )
    if skip_themes:
        print("Skipping theme pack bundle (DROPLUL_BUNDLE_SD_ASSETS disabled)")
        # FMF jingles are not part of the dirty dolphin packs; copy if present.
        if sounds_fmf is not None and sounds_fmf.is_dir():
            dest_music = PACK_RES / "music_player"
            dest_music.mkdir(parents=True, exist_ok=True)
            count = 0
            for src in sounds_fmf.rglob("*"):
                if not src.is_file() or is_blocked(str(src)):
                    continue
                rel = src.relative_to(sounds_fmf)
                target = dest_music / rel
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(src, target)
                count += 1
            print(f"FMF sounds copied: {count} -> {dest_music}")
        return 0

    # If an explicit path was set, it must exist.
    for label, path in (
        ("DROPLUL_THEMES_DIR", os.environ.get("DROPLUL_THEMES_DIR")),
        ("DROPLUL_THEMES_ZIP", os.environ.get("DROPLUL_THEMES_ZIP")),
        ("DROPLUL_SOUNDS_FMF", os.environ.get("DROPLUL_SOUNDS_FMF")),
    ):
        if path and path.strip() and not Path(path).exists():
            print(f"ERROR: {label} is set but missing: {path}", file=sys.stderr)
            return 1

    # v3 packs replace the earlier 55 packs (same ids, plus 50 new roles).
    theme_zip = themes_zip_v3 if themes_zip_v3 and themes_zip_v3.is_file() else themes_zip
    theme_sd = themes_sd_v3 if themes_sd_v3 and themes_sd_v3.is_dir() else themes_sd

    if theme_sd is not None and theme_sd.is_dir() and themes_sd_v3 is not None and themes_sd_v3.is_dir():
        for src in theme_sd.iterdir():
            if is_blocked(src.name):
                continue
            if src.is_dir():
                shutil.copytree(src, dest_themes / src.name, dirs_exist_ok=True)
    elif theme_zip is not None and theme_zip.is_file():
        with zipfile.ZipFile(theme_zip) as zf:
            for info in zf.infolist():
                if info.is_dir():
                    continue
                name = info.filename
                if is_blocked(name):
                    print("skip", name)
                    continue
                # zip may contain dolphin_themes/<id>/... or <id>/...
                parts = Path(name).parts
                if parts and parts[0] == "dolphin_themes":
                    rel = Path(*parts[1:])
                else:
                    rel = Path(name)
                if not rel.parts or is_blocked(str(rel)):
                    continue
                target = dest_themes / rel
                target.parent.mkdir(parents=True, exist_ok=True)
                with zf.open(info) as src, open(target, "wb") as out:
                    shutil.copyfileobj(src, out)
    elif themes_sd is not None and themes_sd.is_dir():
        for src in themes_sd.iterdir():
            if is_blocked(src.name):
                continue
            if src.is_dir():
                shutil.copytree(src, dest_themes / src.name, dirs_exist_ok=True)
    else:
        print("ERROR: no theme pack found (set DROPLUL_THEMES_DIR or DROPLUL_THEMES_ZIP)", file=sys.stderr)
        return 1

    packs = [p.name for p in dest_themes.iterdir() if p.is_dir()]
    print(f"Themes installed: {len(packs)} -> {dest_themes}")

    if sounds_fmf is not None and sounds_fmf.is_dir():
        dest_music = PACK_RES / "music_player"
        dest_music.mkdir(parents=True, exist_ok=True)
        count = 0
        for src in sounds_fmf.rglob("*"):
            if not src.is_file() or is_blocked(str(src)):
                continue
            rel = src.relative_to(sounds_fmf)
            target = dest_music / rel
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, target)
            count += 1
        print(f"FMF sounds copied: {count} -> {dest_music}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

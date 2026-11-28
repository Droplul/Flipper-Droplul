#!/usr/bin/env python3
"""Bundle theme packs, music and (optionally) extra assets onto the SD pack.

Themes come from dolphin_themes-all.zip -> resources/dolphin_themes/.
FMF jingles from flipper-sounds go to resources/music_player/.
Custom dolphin animations are merged later into the official /ext/dolphin
output (see merge_dolphin_anims.py) so we do not fight the official copytree.

No Crypto Live / @CryptoLiveNL content is copied.
"""
from __future__ import annotations

import shutil
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().owners if False else Path(__file__).resolve()
REPO = ROOT.parents[3]  # /workspace/flipper
# script is applications_user/droplul_pack/scripts/bundle_sd_assets.py -> parents[3] is flipper
PACK_RES = ROOT.parents[1] / "resources"
THEMES_ZIP_V3 = Path("/workspace/flipper-dolphin-100/zips/flipper-dolphin-100-dolphin_themes-only.zip")
THEMES_SD_V3 = Path("/workspace/flipper-dolphin-100/sd/dolphin_themes")
THEMES_ZIP = Path("/workspace/flipper-firmware-features/zips/dolphin_themes-all.zip")
THEMES_SD = Path("/workspace/flipper-firmware-features/sd/dolphin_themes")
SOUNDS_FMF = Path("/workspace/flipper-sounds/fmf")

SKIP_NAME = ("crypto live", "cryptolive", "cryptolivenl", "@cryptolivenl")


def is_blocked(name: str) -> bool:
    low = name.lower()
    return any(s in low for s in SKIP_NAME)


def main() -> int:
    PACK_RES.mkdir(parents=True, exist_ok=True)
    dest_themes = PACK_RES / "dolphin_themes"
    if dest_themes.exists():
        shutil.rmtree(dest_themes)
    dest_themes.mkdir(parents=True)

    # v3 packs replace the earlier 55 packs (same ids, plus 50 new roles).
    theme_zip = THEMES_ZIP_V3 if THEMES_ZIP_V3.is_file() else THEMES_ZIP
    theme_sd = THEMES_SD_V3 if THEMES_SD_V3.is_dir() else THEMES_SD

    if theme_sd.is_dir() and THEMES_SD_V3.is_dir():
        for src in theme_sd.iterdir():
            if is_blocked(src.name):
                continue
            if src.is_dir():
                shutil.copytree(src, dest_themes / src.name, dirs_exist_ok=True)
    elif theme_zip.is_file():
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
    elif THEMES_SD.is_dir():
        for src in THEMES_SD.iterdir():
            if is_blocked(src.name):
                continue
            if src.is_dir():
                shutil.copytree(src, dest_themes / src.name, dirs_exist_ok=True)
    else:
        print("No theme pack found", file=sys.stderr)
        return 1

    packs = [p.name for p in dest_themes.iterdir() if p.is_dir()]
    print(f"Themes installed: {len(packs)} -> {dest_themes}")

    if SOUNDS_FMF.is_dir():
        dest_music = PACK_RES / "music_player"
        dest_music.mkdir(parents=True, exist_ok=True)
        count = 0
        for src in SOUNDS_FMF.rglob("*"):
            if not src.is_file() or is_blocked(str(src)):
                continue
            rel = src.relative_to(SOUNDS_FMF)
            target = dest_music / rel
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, target)
            count += 1
        print(f"FMF sounds copied: {count} -> {dest_music}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

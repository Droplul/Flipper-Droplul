#!/usr/bin/env python3
"""Check and maintain the Droplul SD theme packs.

  apply <dolphin_themes dir>   write theme_display_names.txt into every pack's theme.txt
  check <dolphin_themes dir>   validate display names (<= 7 chars, unique) and sounds.txt
  check-tests                  validate the test packs in ../test_packs (48 / 60 notes)

Limits mirror the firmware: THEME_DISPLAY_NAME_MAX (theme_logic.h) and
SOUND_THEME_NOTES_MAX (sound_theme.c).
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

PACK_DIR = Path(__file__).resolve().parents[1]
NAMES_FILE = PACK_DIR / "theme_display_names.txt"
TEST_PACKS = PACK_DIR / "test_packs"

DISPLAY_NAME_MAX = 7
NOTES_MAX = 48
NOTE_MS_MAX = 2000
TOTAL_MS_MAX = 3000
HZ_MIN, HZ_MAX = 20, 12000


def load_names() -> dict[str, str]:
    names: dict[str, str] = {}
    for line in NAMES_FILE.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        pack_id, _, name = line.partition("=")
        names[pack_id.strip()] = name.strip()
    return names


def read_name(theme_txt: Path) -> str | None:
    match = re.search(r"^Name: *(.*)$", theme_txt.read_text(encoding="utf-8"), re.M)
    return match.group(1).strip() if match else None


def sound_keys(sounds_txt: Path) -> dict[str, list[int]]:
    keys: dict[str, list[int]] = {}
    for line in sounds_txt.read_text(encoding="utf-8").splitlines():
        if line.startswith("#") or ":" not in line:
            continue
        key, _, rest = line.partition(":")
        if key in ("Filetype", "Version"):
            continue
        keys[key.strip()] = [int(v) for v in rest.split()]
    return keys


def apply(themes: Path) -> int:
    names = load_names()
    changed = 0
    for pack_id, name in names.items():
        theme_txt = themes / pack_id / "theme.txt"
        if not theme_txt.is_file():
            print(f"missing pack: {pack_id}")
            return 1
        text = theme_txt.read_text(encoding="utf-8")
        new_text, count = re.subn(r"^Name: .*$", f"Name: {name}", text, count=1, flags=re.M)
        if count != 1:
            print(f"no Name line in {theme_txt}")
            return 1
        if new_text != text:
            theme_txt.write_text(new_text, encoding="utf-8")
            changed += 1
    print(f"{changed} of {len(names)} packs renamed")
    return 0


def check_sounds(pack: Path, errors: list[str], notes_cap: int) -> None:
    sounds_txt = pack / "sounds.txt"
    if not sounds_txt.is_file():
        return
    for key, values in sound_keys(sounds_txt).items():
        if len(values) % 2:
            errors.append(f"{pack.name}/{key}: odd number of values")
        notes = len(values) // 2
        if notes > notes_cap:
            errors.append(f"{pack.name}/{key}: {notes} notes > {notes_cap}")
        pairs = list(zip(values[0::2], values[1::2]))
        if any(ms > NOTE_MS_MAX for _, ms in pairs):
            errors.append(f"{pack.name}/{key}: note longer than {NOTE_MS_MAX} ms")
        if any(hz and not HZ_MIN <= hz <= HZ_MAX for hz, _ in pairs):
            errors.append(f"{pack.name}/{key}: frequency outside {HZ_MIN}..{HZ_MAX} Hz")
        if sum(ms for _, ms in pairs) > TOTAL_MS_MAX:
            errors.append(f"{pack.name}/{key}: longer than {TOTAL_MS_MAX} ms in total")


def check(themes: Path) -> int:
    errors: list[str] = []
    names = load_names()
    seen: dict[str, str] = {}
    packs = sorted(p for p in themes.iterdir() if p.is_dir() and not p.name.startswith("."))
    for pack in packs:
        name = read_name(pack / "theme.txt")
        if name is None:
            errors.append(f"{pack.name}: no Name in theme.txt")
            continue
        if len(name) > DISPLAY_NAME_MAX:
            errors.append(f"{pack.name}: name '{name}' is {len(name)} chars > {DISPLAY_NAME_MAX}")
        if name in seen:
            errors.append(f"{pack.name}: name '{name}' duplicates {seen[name]}")
        seen[name] = pack.name
        if pack.name in names and names[pack.name] != name:
            errors.append(f"{pack.name}: '{name}' differs from theme_display_names.txt")
        check_sounds(pack, errors, 32)  # shipped packs stay at <= 32 notes
    for error in errors:
        print("ERROR", error)
    print(f"{len(packs)} packs checked, {len(errors)} problems")
    return 1 if errors else 0


def check_tests() -> int:
    errors: list[str] = []
    expected = {"zz_clamp48": 48, "zz_clamp60": 60}
    for pack_id, notes in expected.items():
        pack = TEST_PACKS / pack_id
        name = read_name(pack / "theme.txt")
        if name is None or len(name) > DISPLAY_NAME_MAX:
            errors.append(f"{pack_id}: bad display name {name!r}")
        keys = sound_keys(pack / "sounds.txt")
        for key in ("Boot", "Launch", "Exit"):
            count = len(keys.get(key, [])) // 2
            if count != notes:
                errors.append(f"{pack_id}/{key}: {count} notes, expected {notes}")
        check_sounds(pack, errors, notes)
    for error in errors:
        print("ERROR", error)
    print(f"{len(expected)} test packs checked, {len(errors)} problems")
    return 1 if errors else 0


def main(argv: list[str]) -> int:
    if len(argv) == 3 and argv[1] == "apply":
        return apply(Path(argv[2]))
    if len(argv) == 3 and argv[1] == "check":
        return check(Path(argv[2]))
    if len(argv) == 2 and argv[1] == "check-tests":
        return check_tests()
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))

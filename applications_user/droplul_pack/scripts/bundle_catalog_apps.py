#!/usr/bin/env python3
"""Download official Flipper catalog FAPs for API 88.2 and stage them in the pack resources.

Excludes apps whose name, alias or description indicates Sub-GHz jamming,
BLE spam, or MAC/serial spoofing.
"""

from __future__ import annotations

import json
import re
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

API = "88.2"
TARGET = "f7"
HOST = "https://catalog.flipperzero.one"
LIMIT = 100

# Exact catalog aliases that attack other people's equipment or enable
# identity fraud (deauth, jamming, BLE spam, mag/RFID/MAC spoof, Tesla
# charge-port tools, DCF77 clock spoof). Keep this in sync with BLOCKLIST.md.
BLOCKLIST_ALIASES = {
    "esp32_wifi_marauder",
    "marauder_gui",
    "ghost_esp",
    "flip_wifi",
    "magspoof",
    "tesla_mod",
    "dcf77_clock_spoof",
}

# Word-level patterns for aliases, names and descriptions. Do not match a
# bare "marauder" in a description: some apps only mention Marauder hardware.
EXCLUDE_PATTERNS = [
    re.compile(r"\bjammer\b", re.I),
    re.compile(r"\bjamming\b", re.I),
    re.compile(r"\bsub-?ghz\s+jam\b", re.I),
    re.compile(r"\bdeauth", re.I),
    re.compile(r"\bble[\s_-]*spam\b", re.I),
    re.compile(r"\bbluetooth[\s_-]*spam\b", re.I),
    re.compile(r"\bsour[\s_-]*apple\b", re.I),
    re.compile(r"\bapple[\s_-]*juice\b", re.I),
    re.compile(r"\bcontinuity[\s_-]*spam\b", re.I),
    re.compile(r"\bfast[\s_-]*pair[\s_-]*spam\b", re.I),
    re.compile(r"\bmac[\s_-]*spoof", re.I),
    re.compile(r"\bspoof(?:ing)?[\s_-]*mac\b", re.I),
    re.compile(r"\bserial[\s_-]*spoof", re.I),
    re.compile(r"\bspoof(?:ing)?[\s_-]*serial\b", re.I),
    re.compile(r"\bmagspoof\b|\bmag[\s_-]*spoof", re.I),
    re.compile(r"\brfid[\s_-]*spoof|spoof(?:ing)?[\s_-]*rfid", re.I),
]

ROOT = Path(__file__).resolve().parents[1]
OUT_APPS = ROOT / "resources" / "apps"
MANIFEST_PATH = ROOT / "catalog_bundle_manifest.json"


def haystack(app: dict) -> str:
    cv = app.get("current_version") or {}
    return " ".join(
        str(x or "")
        for x in (
            app.get("alias"),
            cv.get("name"),
            cv.get("short_description"),
            app.get("author"),
        )
    )


def exclusion_reason(app: dict) -> str | None:
    alias = str(app.get("alias") or "").strip().lower()
    if alias in BLOCKLIST_ALIASES:
        return f"blocklist alias:{alias}"
    name = str((app.get("current_version") or {}).get("name") or app.get("name") or "")
    # Alias/name only for companion-attack tools, so hardware mentions in a
    # description (e.g. a passive census on a Marauder board) stay included.
    ident = f"{alias} {name}"
    for pat, label in (
        (re.compile(r"marauder", re.I), "marauder"),
        (re.compile(r"ghost[\s_-]*esp", re.I), "ghost_esp"),
        (re.compile(r"flip[\s_-]*wifi", re.I), "flip_wifi"),
        (re.compile(r"tesla", re.I), "tesla"),
    ):
        if pat.search(ident):
            return f"blocklist name:{label}"
    text = haystack(app)
    for pat in EXCLUDE_PATTERNS:
        if pat.search(text):
            return pat.pattern
    return None


def get_json(url: str):
    with urllib.request.urlopen(url, timeout=60) as resp:
        return json.load(resp)


def fetch_categories() -> dict[str, str]:
    data = get_json(f"{HOST}/api/v0/0/category?target={TARGET}&api={API}")
    return {item["_id"]: item["name"] for item in data}


def fetch_apps() -> list[dict]:
    apps: list[dict] = []
    offset = 0
    while True:
        url = (
            f"{HOST}/api/v0/0/application?limit={LIMIT}&offset={offset}"
            f"&api={API}&target={TARGET}"
        )
        batch = get_json(url)
        if not batch:
            break
        apps.extend(batch)
        print(f"listed {len(apps)} apps...", flush=True)
        if len(batch) < LIMIT:
            break
        offset += LIMIT
    ready = []
    for app in apps:
        cv = app.get("current_version") or {}
        sdk = ((cv.get("current_build") or {}).get("sdk") or {})
        if cv.get("status") == "READY" and sdk.get("api") == API and sdk.get("target") == TARGET:
            ready.append(app)
    return ready


def download_fap(version_id: str, dest: Path, retries: int = 4) -> None:
    url = (
        f"{HOST}/api/v0/0/application/version/{version_id}/"
        f"build/compatible?target={TARGET}&api={API}"
    )
    last_err: Exception | None = None
    for attempt in range(retries):
        try:
            with urllib.request.urlopen(url, timeout=90) as resp:
                data = resp.read()
            if not data.startswith(b"\x7fELF"):
                raise RuntimeError(f"not an ELF/FAP ({data[:8]!r})")
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(data)
            return
        except (urllib.error.URLError, TimeoutError, RuntimeError) as exc:
            last_err = exc
            time.sleep(1.5 * (attempt + 1))
    raise RuntimeError(f"failed to download {version_id}: {last_err}")


def main() -> int:
    categories = fetch_categories()
    apps = fetch_apps()
    included: list[dict] = []
    excluded: list[dict] = []
    failed: list[dict] = []

    # Start from a clean staged tree so removed/excluded apps do not linger.
    if OUT_APPS.exists():
        for path in OUT_APPS.rglob("*.fap"):
            path.unlink()

    def process(index_app):
        index, app = index_app
        cv = app["current_version"]
        alias = app["alias"]
        category = categories.get(app["category_id"], "Tools")
        record = {
            "alias": alias,
            "name": cv.get("name"),
            "category": category,
            "version": cv.get("version"),
            "author": app.get("author"),
            "description": cv.get("short_description"),
        }
        reason = exclusion_reason(app)
        if reason:
            record["excluded_because"] = reason
            print(f"[{index}/{len(apps)}] SKIP {alias} ({reason})", flush=True)
            return "excluded", record
        dest = OUT_APPS / category / f"{alias}.fap"
        try:
            download_fap(cv["_id"], dest)
            record["path"] = str(dest.relative_to(ROOT))
            record["size"] = dest.stat().st_size
            print(f"[{index}/{len(apps)}] OK {category}/{alias}.fap ({record['size']} B)", flush=True)
            return "included", record
        except Exception as exc:  # noqa: BLE001
            record["error"] = str(exc)
            print(f"[{index}/{len(apps)}] FAIL {alias}: {exc}", flush=True)
            return "failed", record

    with ThreadPoolExecutor(max_workers=8) as pool:
        futures = [pool.submit(process, item) for item in enumerate(apps, start=1)]
        for fut in as_completed(futures):
            kind, record = fut.result()
            if kind == "included":
                included.append(record)
            elif kind == "excluded":
                excluded.append(record)
            else:
                failed.append(record)
    included.sort(key=lambda r: (r.get("category") or "", r.get("alias") or ""))
    excluded.sort(key=lambda r: (r.get("category") or "", r.get("alias") or ""))
    failed.sort(key=lambda r: (r.get("category") or "", r.get("alias") or ""))

    manifest = {
        "api": API,
        "target": TARGET,
        "source": f"{HOST}/api",
        "official_good_faps": "https://github.com/flipperdevices/flipperzero-good-faps",
        "official_catalog": "https://github.com/flipperdevices/flipper-application-catalog",
        "counts": {
            "ready_in_catalog": len(apps),
            "included": len(included),
            "excluded": len(excluded),
            "failed": len(failed),
        },
        "excluded": excluded,
        "failed": failed,
        "included": included,
    }
    MANIFEST_PATH.write_text(json.dumps(manifest, indent=2, ensure_ascii=False) + "\n")
    print(
        f"Done. included={len(included)} excluded={len(excluded)} failed={len(failed)}",
        flush=True,
    )
    print(f"Manifest: {MANIFEST_PATH}", flush=True)
    return 0 if not failed else 1


if __name__ == "__main__":
    sys.exit(main())

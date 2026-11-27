# Bundled Flipper app pack

This folder ships official catalog apps with the firmware update package.

- Sources: [flipper-application-catalog](https://github.com/flipperdevices/flipper-application-catalog), prebuilt FAPs from the official catalog API (`api=88.2`, `target=f7`), plus official apps maintained in [flipperzero-good-faps](https://github.com/flipperdevices/flipperzero-good-faps) (also published through that catalog).
- Refresh: `python3 applications_user/droplul_pack/scripts/bundle_catalog_apps.py`
- On the device the FAPs land in `/ext/apps/<category>/` after a full `updater_package` install.
- Intentionally omitted: Sub-GHz jamming, BLE spam, and MAC/serial spoofing apps.

See `catalog_bundle_manifest.json` for the exact include/exclude lists from the last download.

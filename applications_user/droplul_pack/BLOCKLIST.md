# Catalog app blocklist

The official catalog FAP pack ships with Droplul v3, but apps that interfere
with other people's equipment or enable identity fraud are excluded.

The filter lives in `scripts/bundle_catalog_apps.py` (`BLOCKLIST_ALIASES` plus
keyword patterns). Re-running that script on a clean tree will skip the same
aliases. This list is the source of the README claim that the bundled pack
contains no jamming, BLE-spam, deauth, MAC/serial spoof, mag/RFID spoof, or
Tesla charge-port tools.

## Excluded aliases (v3)

| Alias | Catalog name | Reason |
|---|---|---|
| `esp32_wifi_marauder` | [ESP32] WiFi Marauder | Wi-Fi/BT attack companion |
| `marauder_gui` | Marauder GUI | Wi-Fi/BT attack companion |
| `ghost_esp` | [ESP32] Ghost ESP | Ghost ESP attack-firmware companion |
| `flip_wifi` | FlipWiFi | Includes deauth |
| `magspoof` | [MAG] MagSpoof | Wireless magstripe transmission |
| `tesla_mod` | Tesla Mod | Tesla charge-port / CAN toolkit |
| `dcf77_clock_spoof` | DCF77 Clock Spoof | Spoofs a radio time signal |

Keyword patterns also exclude future catalog entries whose alias, name or
description clearly indicates jamming, deauth, BLE spam, or MAC/serial/mag/RFID
spoofing. Apps that only mention Marauder or Ghost ESP hardware as a *passive*
backend (for example a Wi-Fi census or an internet-availability monitor)
stay in the pack.

No Crypto Live content is bundled.

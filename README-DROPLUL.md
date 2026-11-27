# Droplul Flipper Zero-firmware

Aangepaste firmware op basis van de officiële Flipper Zero OS 1.5.1 (Furi, API 88.2).
Gebouwd voor Roberts eigen apparaat. GPLv3. Niet officieel van Flipper Devices.

## Belangrijke waarschuwing (eigen risico)

Deze build bevat op uitdrukkelijk verzoek van de eigenaar een region-unlock,
verruimde Sub-GHz-frequentiebanden en het verzenden van opgeslagen rolling-codesignalen.

- **Jij bent zelf verantwoordelijk** voor legaal zendgebruik. Zenden buiten de
  voor jouw land toegestane banden of zonder vergunning kan illegaal zijn.
- **Extended bands kunnen de radiochip (CC1101) beschadigen.** Het PLL kan
  buiten de officiële specificatie niet vergrendelen. Gebruik op eigen risico.
- Deze firmware bevat **geen** jamming, BLE-spam, MAC- of serienummer-spoofing,
  en geen Sub-GHz-bruteforce- of seed-tools.

Bij de eerste start van Sub-GHz verschijnt een waarschuwing die je moet bevestigen.
Je kunt die later teruglezen via Sub-GHz → TX Unlock Warning en via Region Information.

## Wat zit erin

1. **Battery View** — Instellingen → Desktop: batterijweergave OFF / balk / % / omgekeerd % / Retro 3 / Retro 5 / balk + %.
2. **App-pack** — Officiële catalog-apps (API 88.2) meegebundeld in het updater-pakket, uitgezonderd de hierboven genoemde verboden categorieën.
3. **Eigen naam** — Instellingen → Desktop → Change Flipper Name. Alleen weergave- en Bluetooth-naam; MAC en serienummer blijven ongewijzigd.
4. **Bestandsbeheer** — Mappen eerst, pad in beeld, zoeken, knippen/kopiëren/plakken in Archive.
5. **Hoofdmenu** — Instellingen → Desktop → Main Menu: apps herordenen, favoriet (bovenaan), verbergen. Settings en Applications blijven onderaan.
6. **Lockscreen** — Lock on Boot (standaard aan als er een pincode is), klok op het lockscreen, hint aan/uit, Power Off met lange Back wanneer vergrendeld.
7. **Sub-GHz UX** — Laatste frequentie en modulatie worden onthouden (`/ext/subghz/assets/last_subghz.settings`). De Frequency Analyzer zet bij verlaten de laatst vergrendelde frequentie op de ontvanger. Geschiedenis tot 64 items.
8. **Sub-GHz unlock (eigen risico)** — Region-lock uit, extended banden (circa 281–361, 378–481, 749–962 MHz), en verzenden van opgeslagen/opgevangen rolling-codesignalen. Zie de waarschuwing hierboven.

## Installeren

Kopieer het updater-archief naar de SD-kaart van je Flipper (map `update`) en start de update op het apparaat, of flash het `.dfu`-bestand via qFlipper / dfu-util.

Bestanden na deze build:

- updater: `dist/f7-C/flipper-z-f7-update-local.tgz` (kopie: `flipper-artifacts/flipper-z-f7-update-droplul-merge.tgz`)
- DFU: `dist/f7-C/flipper-z-f7-full-local.dfu` (kopie: `flipper-artifacts/flipper-z-f7-full-droplul-merge.dfu`)

Catalog-apps blijven compatibel met API 88.2. De firmware past in het flashgeheugen (ruim 260 KB vrij).

Bronnen van inspiratie (GPLv3): Unleashed en Momentum. Officiële basis: tag 1.5.1.

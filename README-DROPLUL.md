# Droplul Flipper Zero-firmware (versie 2)

Aangepaste firmware op basis van de **officiële Flipper Zero OS 1.5.1**
(commit `9e810dc`, Furi, **API 88.2**). Gebouwd voor Roberts eigen apparaat.
GPLv3. Niet officieel van Flipper Devices.

De versie is zichtbaar in **Instellingen → Systeem → About / FW Version Info**
als `Droplul v2 / OFW 1.5.1`.

## Belangrijke waarschuwing (eigen risico)

Sub-GHz **region-unlock**, verruimde frequentiebanden en rolling-code-TX zijn
**optioneel en standaard UIT**. Je zet ze aan via **Sub-GHz → Radio Settings →
TX unlock**. Bij het inschakelen verschijnt een waarschuwing die je moet
bevestigen. Je kunt die later teruglezen via Sub-GHz → TX Unlock Warning en
Region Information.

- **Jij bent zelf verantwoordelijk** voor legaal zendgebruik. Zenden buiten de
  voor jouw land toegestane banden of zonder vergunning kan illegaal zijn.
- **Extended bands kunnen de radiochip (CC1101) beschadigen.** Het PLL kan
  buiten de officiële specificatie niet vergrendelen.
- **Rolling-code-TX kan echte ontvangers desynchroniseren** (auto-afstandsbediening,
  poorten, alarmen). Alleen gebruiken als je begrijpt wat dat betekent.
- Deze firmware bevat **geen** jamming, BLE-spam, MAC- of serienummer-spoofing,
  en geen Sub-GHz-bruteforce- of seed-tools.
- Er zit **geen Crypto Live- of @CryptoLiveNL-content** in deze build.

## Wat zit erin

1. **Battery View** — Instellingen → Desktop: batterijweergave OFF / balk / % / omgekeerd % / Retro 3 / Retro 5 / balk + %.
2. **App-pack** — Officiële catalog-apps (API 88.2) meegebundeld in het updater-pakket, uitgezonderd de hierboven genoemde verboden categorieën.
3. **Eigen naam** — Instellingen → Desktop → Change Flipper Name. Alleen weergave- en Bluetooth-naam; MAC en serienummer blijven ongewijzigd.
4. **Bestandsbeheer** — Mappen eerst, pad in beeld, zoeken, knippen/kopiëren/plakken in Archive.
5. **Hoofdmenu** — Instellingen → Desktop → Main Menu: apps herordenen, naar boven verplaatsen, verbergen, of vastpinnen in Favorites. Settings en Apps blijven onderaan.
6. **Favorites** — Tot 12 apps vastpinnen (Instellingen → Desktop → Favorites). Gepinde apps staan bovenaan het hoofdmenu. Houd **OK** ingedrukt op het bureaublad voor het favorietenmenu (standaard; je kunt OK Long ook aan een andere app koppelen).
7. **Desktop Shortcuts** — Negen sneltoetsen: Left/Right/Up/Down kort of lang, plus OK Long. Lege Up/Down/OK Long houden de standaardactie (lockmenu, vergrendelen, Archive, Debug, Favorites).
8. **Lockscreen** — Lock on Boot (standaard aan als er een pincode is), klok op het lockscreen, hint aan/uit, Power Off met lange Back wanneer vergrendeld. Deursluiting is versneld.
9. **Sub-GHz UX** — Laatste frequentie en modulatie worden onthouden (`/ext/subghz/assets/last_subghz.settings`). De Frequency Analyzer zet bij verlaten de laatst vergrendelde frequentie op de ontvanger. Geschiedenis tot 64 items.
10. **Sub-GHz unlock (optioneel, standaard UIT, eigen risico)** — Region-lock, extended banden (circa 281–361, 378–481, 749–962 MHz) en rolling-code-TX alleen als TX unlock aan staat. Zie de waarschuwing hierboven.
11. **Thema-engine** — Instellingen → Theme: kies een pack van de SD (`/ext/dolphin_themes/<id>/`). Boot-splash, menu-iconen, passport-achtergrond, feestdag- en nacht-packs, level-up-animatie. Ontbreekt of is een pack/animatie beschadigd, dan valt de firmware terug op stock (`/ext/dolphin` en interne animaties).
12. **Geluiden** — Boot-jingle, app-blips en level-up komen uit `sounds.txt` in het actieve themapakket op de SD (niet uit flash-tabellen). Stealth en het volume onder Instellingen → Notification worden gevolgd. De notification-thread wordt niet geblokkeerd.
13. **Dolphin-animaties** — Officiële animaties plus extra packs op `/ext/dolphin/` (SD, niet intern flash).
14. **12- en 24-uursnotatie** — Alles wat de theme-engine als tijd toont (boot-splash, nacht-uren in de kiezer, en de bestaande bureaublad-/lockscreen-klok) volgt **Instellingen → Systeem → Time Format**. In 12-uursmodus met AM/PM. De nachtmodus rekent intern altijd in 24 uur (23:00–07:00).

## SD versus interne flash

Op de **SD-kaart** (`/ext`): themapacks (`/ext/dolphin_themes/`), dolphin-animaties (`/ext/dolphin/`), FMF-deuntjes (`/ext/music_player/`), catalog-apps (`/ext/apps/`), Sub-GHz last-settings.

In het **interne flash**: de firmware zelf (services, theme-engine, kleine fallback-deuntjes). Geen 41 KB geluidstabellen.

## Thema- en geluidsformaat (hardware-onafhankelijk)

Documentatie en hook-punten: `/workspace/flipper-firmware-features/README.md` en `/workspace/flipper-sounds/INTEGRATIE.md`.

- `theme.txt` — `Filetype: Flipper Theme` / `Version: 1`
- `sounds.txt` — `Filetype: Flipper Theme Sounds` / `Version: 1` (paren `hz ms`, 0 Hz = pauze; sleutels `Boot:`, `Launch:`, `Exit:`, `Levelup:`, plus optionele app-sleutels)
- Animaties — standaard Flipper Animation Manifest + `frame_N.bm`
- Hardware-specifieke code (services, HAL) staat in de firmware; de packs zelf zijn data op de SD.

## Licenties van assets

Pixel-art in de themapacks is origineel werk voor privégebruik (zie de README bij flipper-matrix-theme). Korte Matrix-citaten, Solana als 1-bit homage (geen officieel logo), en generic game-homages. Geen Crypto Live-branding. Firmware-patches zijn GPLv3, net als de officiële 1.5.1-basis.

## Terug naar officiële 1.5.1

1. In qFlipper: verbind de Flipper, kies de officiële firmware 1.5.1 en installeer die.
2. Alternatief: zet de Flipper in DFU (linker knop + back bij opstarten, of via Instellingen) en flash het officiële `flipper-z-f7-full-1.5.1.dfu` (of newer official) met qFlipper of `dfu-util`.
3. Instellingen op `/int` (desktop, thema, naam, favorieten) kunnen na een downgrade ongeldig zijn; wis zo nodig de betreffende `.settings`-bestanden of reset de Flipper.
4. SD-content (thema's, extra animaties, FAP-pack) blijft staan en stoort de officiële firmware niet.

## Changelog (versie 2)

- Theme-engine en sound-theme van New Bot, als **aparte commit** op basis `e3af97f` (terug te draaien).
- Geluiden laden van SD; boot-jingle op een eigen worker-thread (notification-thread blijft vrij).
- Boot-splash en boot-jingle worden overgeslagen als PIN + Lock on Boot actief zijn, zodat het PIN-scherm voorrang heeft.
- Level-up-geluid/-animatie alleen na bevestiging van een echte level-up (niet bij alleen de New Mail-animatie).
- Stack van loader-menu en passport (2 KB) nagelopen: geen grote stack-arrays, heap voor iconen; niet op hardware getest.
- 12/24-uursweergave volgens systeemlocale.
- Sub-GHz-unlock standaard UIT, met waarschuwing (wet, chip, desync).
- SD-packs mee in het updater-archief. Geen Crypto Live-content.
- Versie zichtbaar in About.

## Korte testlijst

1. Flash het updater-pakket, SD met themapacks aanwezig, reboot.
2. Instellingen → About: `Droplul v2 / OFW 1.5.1`, API 88.2.
3. Instellingen → Theme: kies een thema (bijv. Matrix). Desktop-animatie wisselt. Preview boot screen. Hoofdmenu toont themiconen. Passport toont themachtergrond.
4. Reboot **zonder** PIN: splash + boot-jingle. Reboot **met** PIN + Lock on Boot: PIN eerst, geen splash eroverheen.
5. Start NFC of Sub-GHz: korte launch-blip (niet in Stealth, volume > 0).
6. Instellingen → Systeem → Time Format 12h: boot-klok en "Night hours" tonen AM/PM; nachtmodus wisselt intern nog steeds om 23:00/07:00.
7. Sub-GHz → Radio Settings: TX unlock staat UIT. Frequentielijst volgt de regio. Rolling-codes zijn niet te zenden tot je unlock aanzet en de waarschuwing bevestigt.
8. Ontbreekt `/ext/dolphin_themes` of is een pack kapot: gedrag valt terug op stock-animaties.
9. Favorites, Battery View, naam wijzigen en file browser werken zoals in versie 1.

## Installeren

Kopieer het updater-archief naar de SD-kaart van je Flipper (map `update`) en start de update op het apparaat, of flash het `.dfu`-bestand via qFlipper / dfu-util.

Bestanden na deze build (paden worden na de compile ingevuld):

- updater: `/workspace/flipper-artifacts/flipper-z-f7-update-droplul-v2.tgz`
- DFU: `/workspace/flipper-artifacts/flipper-z-f7-full-droplul-v2.dfu`

Catalog-apps blijven compatibel met API 88.2.

Interne flash na deze build (COMPACT=1 DEBUG=0): `.text` 621884 (607.31 K),
`.rodata` 169484 (165.51 K), **256244 bytes vrij (250.24 K)**. Firmware: 194
flash-pagina's (laatste pagina 44% vol).


Bronnen van inspiratie (GPLv3): Unleashed, Momentum, en New Bot-theme/sound-werk tegen officiële 1.5.1. Officiële basis: tag 1.5.1, commit `9e810dc`.

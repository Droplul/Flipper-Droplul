# Droplul Flipper Zero-firmware (versie 3)

Aangepaste firmware op basis van de **officiële Flipper Zero OS 1.5.1**
(commit `9e810dc`, Furi, **API 88.2**). Gebouwd voor Roberts eigen apparaat.
GPLv3. Niet officieel van Flipper Devices.

De versie is zichtbaar in **Instellingen → Systeem → About / FW Version Info**
als `Droplul v3 / OFW 1.5.1`.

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
  en geen Sub-GHz-bruteforce- of seed-tools. Het catalogus-FAP-pack sluit
  dezelfde categorie uit (zie Catalogus-blocklist).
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
11. **Thema-engine** — Instellingen → Theme: kies een pack van de SD (`/ext/dolphin_themes/<id>/`). **50** dolfijn-thema's (een curatie van de 100 dolphin-100-packs; lijst en motivering in `applications_user/droplul_pack/THEME_PACKS.md`). Elk thema houdt zijn levels. Boot-splash, menu-iconen, passport-achtergrond, feestdag- en nacht-packs. Ontbreekt of is een pack/animatie beschadigd, dan valt de firmware terug op stock (`/ext/dolphin` en interne animaties).
12. **Geluiden** — Boot-jingle, app-blips en level-up komen uit `sounds.txt` in het actieve themapakket op de SD (niet uit flash-tabellen). Stealth en het volume onder Instellingen → Notification worden gevolgd. De notification-thread wordt niet geblokkeerd.
13. **Dolphin-animaties met levels** — Op `/ext/dolphin/` (SD) staan de 32 officiële animaties plus **200** dolfijn-animaties in stock-stijl: per thema `_L1` (level 1), `_L2` (level 2), `_L3` (level 3) en `_Max` (feestje op level 3). Bij een gekozen thema gebruikt de engine het pack-manifest (7 animaties: L1/L1B, L2/L2B, L3/L3B, Max).
14. **Drie level-up-stappen** — Zoals stock: `levelup1_*` bij 1→2, `levelup2_*` bij 2→3, plus `levelup3_*` (MAX-feestje) achter de 2→3-animatie. Ontbreekt een set, dan `levelup_*` en daarna stock. Alleen na bevestigen van de New Mail-prompt.
15. **12- en 24-uursnotatie** — Alles wat de theme-engine als tijd toont (boot-splash, nacht-uren in de kiezer, en de bestaande bureaublad-/lockscreen-klok) volgt **Instellingen → Systeem → Time Format**. In 12-uursmodus met AM/PM. De nachtmodus rekent intern altijd in 24 uur (23:00–07:00).

## SD versus interne flash

Op de **SD-kaart** (`/ext`): **50** themapacks (`/ext/dolphin_themes/`), officiële + **200** level-animaties (`/ext/dolphin/`), FMF-deuntjes (`/ext/music_player/`), catalog-apps (`/ext/apps/`), Sub-GHz last-settings.

Let op SD-clustergrootte: de packs zijn een paar MB data maar duizenden kleine bestanden, die op FAT/exFAT veel meer ruimte kunnen innemen (zie de README van flipper-dolphin-100). Installeer het updater-archief het liefst met een kaartlezer, niet via Bluetooth.

In het **interne flash**: de firmware zelf (services, theme-engine, kleine fallback-deuntjes, ~17 KB RAM-cache voor het animatiemanifest). Geen 41 KB geluidstabellen.

## Laadtijd van het dolfijn-manifest

Zonder optimalisatie zou de firmware het hele manifest bij **elke** idle-animatiekeuze opnieuw met FlipperFormat van de SD lezen. Bij 400 blokken was dat geschat **1–3 seconden** per keuze; het standaardmanifest is nu korter.

**Keuze: compacte cache plus een 50-pack-mix met stock-fallback.** Het SD-pakket zet standaard het mix-manifest van **182 regels** neer (32 stock + 50 thema's × L1/L2/L3). Alternatieven (200 zonder stock / 82 per level / alleen stock) staan in `/ext/dolphin-manifests/`. De firmware leest `manifest.txt` één keer en houdt de metadata compact in RAM; bij een idle-keuze komen alleen entries van het huidige level/butthurt in de lijst (max 150). Bij een themawissel (andere map) wordt de cache opnieuw opgebouwd. Een gekozen thema-pack heeft een eigen manifest van 7 animaties. In Instellingen → Theme gebruikt een gekozen pack dat kleine manifest. De eerste cache-opbouw logt `AnimationStorage: Manifest cache: N entries in X ms`.

## Thema- en geluidsformaat (hardware-onafhankelijk)

Het thema- en geluidsformaat staat hieronder beschreven (theme.txt, sounds.txt, animaties).

- `theme.txt` — `Filetype: Flipper Theme` / `Version: 1`
- `sounds.txt` — `Filetype: Flipper Theme Sounds` / `Version: 1` (paren `hz ms`, 0 Hz = pauze; sleutels `Boot:`, `Launch:`, `Exit:`, `Levelup:`, plus optionele app-sleutels)
- Animaties — standaard Flipper Animation Manifest + `frame_N.bm`
- Hardware-specifieke code (services, HAL) staat in de firmware; de packs zelf zijn data op de SD.

## Licenties van assets

De originele 1-bit pixel-art van de themapacks, custom dolfijn-animaties,
bootsplash-, passport- en menu-iconen en `sounds.txt` staat onder
**Creative Commons Attribution 4.0 International (CC BY 4.0)**. Zie
`LICENSE-ASSETS` in deze repo (SPDX: CC-BY-4.0,
https://creativecommons.org/licenses/by/4.0/). De assets blijven in de
publieke tree. Vermeld bij hergebruik: „Droplul theme assets, CC BY 4.0".

Herkomst (kort, details in `LICENSE-ASSETS`): het tekenwerk is origineel
voor dit project (o.a. New Bot / dolphin-100). Sommige packs zijn
hommages, geen officieel materiaal: korte Matrix-citaten of -parafrasen
(The Matrix, Warner Bros. / Village Roadshow), generic game-hommages
(geen geripte sprites) en een 1-bit Solana-hommage (geen officieel logo).
Er zit geen Crypto Live- of @CryptoLiveNL-content in.

De firmware zelf blijft GPLv3, net als de officiële 1.5.1-basis. De 32
officiële dolfijn-animaties vallen onder de Flipper Devices-voorwaarden.
Catalog-FAP's behouden de licentie van hun auteur.

## Catalogus-blocklist

Het meegeleverde FAP-pack is de officiële catalogus (API 88.2) minus apps
die andermans apparatuur verstoren of identiteitsfraude mogelijk maken.
Uitgesloten aliassen: `esp32_wifi_marauder`, `marauder_gui`, `ghost_esp`,
`flip_wifi`, `magspoof`, `tesla_mod`, `dcf77_clock_spoof`. De filter en
motivering staan in `applications_user/droplul_pack/BLOCKLIST.md` en in
`scripts/bundle_catalog_apps.py`. Daarmee klopt de claim dat deze release
geen jamming, BLE-spam, deauth, MAC/serial-spoof, mag-/RFID-spoof of
Tesla-charge-port-tools meelevert.

## Terug naar officiële 1.5.1

1. In qFlipper: verbind de Flipper, kies de officiële firmware 1.5.1 en installeer die.
2. Alternatief: zet de Flipper in DFU (linker knop + back bij opstarten, of via Instellingen) en flash het officiële `flipper-z-f7-full-1.5.1.dfu` (of newer official) met qFlipper of `dfu-util`.
3. Instellingen op `/int` (desktop, thema, naam, favorieten) kunnen na een downgrade ongeldig zijn; wis zo nodig de betreffende `.settings`-bestanden of reset de Flipper.
4. SD-content (thema's, extra animaties, FAP-pack) blijft staan en stoort de officiële firmware niet.

## Changelog (versie 3)

- Theme-engine en sound-theme van New Bot, als **aparte commit** op basis `e3af97f` (terug te draaien).
- Geluiden laden van SD; boot-jingle op een eigen worker-thread (notification-thread blijft vrij).
- Boot-splash en boot-jingle worden overgeslagen als PIN + Lock on Boot actief zijn, zodat het PIN-scherm voorrang heeft.
- Level-up-geluid/-animatie alleen na bevestiging van een echte level-up (niet bij alleen de New Mail-animatie).
- Stack van loader-menu en passport (2 KB) nagelopen: geen grote stack-arrays, heap voor iconen; niet op hardware getest.
- 12/24-uursweergave volgens systeemlocale.
- Sub-GHz-unlock standaard UIT, met waarschuwing (wet, chip, desync).
- SD-packs mee in het updater-archief. Geen Crypto Live-content.
- Versie zichtbaar in About.
- Review-fixes (stack van power/theme/sound_theme, 12u AM/PM, lockscreenklok, nachtlabel, geluidsduur, icon-cache, sounds.txt-doorval, Sub-GHz ±1 kHz, lint, configureerbare asset-paden).
- SD-assets komen uit de herstelde dolphin-100-zips (geen oude vuile packs). Daarna teruggebracht tot **50** themapacks; standaardmanifest: **182-mix** (32 stock + 50 × L1/L2/L3). Officiële 32 animatiemappen komen uit de firmware-updater. Zie `THEME_PACKS.md`.
- TX-waarschuwing in het Sub-GHz-menu is alleen-lezen; unlock gaat alleen aan via Radio Settings na bevestigen. Enige persistente bron: `/int/.droplul_tx_unlock` (`TxUnlock` in last_subghz.settings wordt genegeerd).
- Region Information toont of unlock echt aan of uit staat. Bij uitzetten wordt een extended frequentie eerst teruggezet naar een legale band.
- Catalogus-blocklist (7 aliassen + trefwoorden); zie `LICENSE-ASSETS` (CC BY 4.0) voor thema-assets.
- Met TX-unlock UIT zijn rolling-code-bestanden niet zendbaar (strenger dan stock OFW). Dat is bewust: rolling-code-TX alleen na waarschuwing.
- Aantal themapacks teruggebracht van 100 naar 50 (curatie van de mooiste packs, levels per thema behouden). Standaard idle-manifest is de 182-mix met stock-fallback.
- Sub-GHz-exit crash (use-after-free): last_settings worden opgeslagen voor subghz_txrx_free.
- Sound-theme-notencap in de firmware is 48 (buffer op de heap van de service, +128 B). De meegeleverde packs hebben hoogstens 32 noten per geluid en passen daar ruim in.
- Idle-lijst (max 150): eerst officiële stock, dan thema-animaties van het huidige level, daarna de rest.
- Lockscreen-klok en AM/PM krijgen een lichte achtergrondbox zodat ze leesbaar blijven over de animatie.
- Kortere labels in Desktop-instellingen: Lock Power Off en Lock Hint, zodat ze niet over de waarde heen vallen.
- Standaard Battery View is Bar %. Dat was bewust zo gekozen bij het toevoegen van de stijlen (niet per ongeluk); stock OFW toont alleen de balk. Je kunt het terugzetten onder Instellingen, Desktop.
- Vrije-flashcijfer in de docs gecorrigeerd: bruikbare applicatie-flash is ~83 K (85076 bytes na -p8; 85996 na P3; 86308 in v3.1), niet het .free_flash-sectiecijfer van ~250 K.
- SD-assets vervangen door de gevalideerde 50-pack-set van New Bot: weergavenamen in theme.txt hoogstens 10 tekens, geluiden hoogstens 32 noten. Firmware-cap blijft 48. Zie THEME_PACKS.md.
- Archive-zoekthread krijgt de stopvlag voor de join bij sluiten. Ongebruikte WarningAck-vlag verwijderd; DroplulRadio-type staat op één plek. README verwijst niet meer naar private /workspace-paden.
- P3-verbeteringen (v3.1+): themanamen in Instellingen → Theme hoogstens 7 tekens (23 packs korter, firmware kapt ook zelf af); manifest >48 KB logt een waarschuwing en laat de afgekapte laatste entry weg; testpacks `zz_clamp48`/`zz_clamp60` voor de notencap; host-tests in `applications_user/droplul_pack/tests/host/run.sh`. Zie `THEME_PACKS.md`.


## Korte testlijst

1. Flash het updater-pakket, SD met themapacks aanwezig, reboot.
2. Instellingen → About: `Droplul v3 / OFW 1.5.1`, API 88.2.
3. Instellingen → Theme: er zijn **50** packs. Kies bijvoorbeeld Matrix. Desktop toont `Matrix_L1` (of L2/L3 passend bij het dolfijnlevel). Preview boot screen. Hoofdmenu-iconen en passport-achtergrond horen bij het thema.
3b. Zet Theme op Off: idle-animaties rouleren over de 50 thema's + de officiële set, passend bij het level. De wissel moet vlot aanvoelen (geen pauze van seconden).
3c. Level-up: na de New Mail-prompt speelt 1→2 `levelup1`, 2→3 `levelup2` gevolgd door het MAX-feestje.
4. Reboot **zonder** PIN: splash + boot-jingle. Reboot **met** PIN + Lock on Boot: PIN eerst, geen splash eroverheen.
5. Start NFC of Sub-GHz: korte launch-blip (niet in Stealth, volume > 0).
6. Instellingen → Systeem → Time Format 12h: boot-klok en "Night hours" tonen AM/PM; nachtmodus wisselt intern nog steeds om 23:00/07:00.
7. Sub-GHz → Radio Settings: TX unlock staat UIT. Frequentielijst volgt de regio. Rolling-codes zijn niet te zenden tot je unlock aanzet en de waarschuwing bevestigt.
8. Ontbreekt `/ext/dolphin_themes` of is een pack kapot: gedrag valt terug op stock-animaties.
9. Favorites, Battery View, naam wijzigen en file browser werken zoals in versie 1.

## Installeren

Het complete updater-archief is groter dan 25 MB. Daarom is v3 gesplitst
in een firmware-pakket en een losse SD-zip, zodat elk bestand onder de
limiet blijft. Korte handleiding: `INSTALLEER-v3-p3.txt` in dezelfde map.

1. Flash **eerst** `flipper-z-f7-update-droplul-v3-p3-fw.tgz` met qFlipper
   (of kopieer de map `f7-update-local` uit het archief naar `update/` op de SD en
   start de update op de Flipper). Dit zet o.a. de 32 officiële
   dolfijn-animaties in `/ext/dolphin/`.
2. Pak daarna `flipper-z-f7-sd-dolphin-v3-p3.zip` uit in de **root van de
   SD-kaart**, zodat `/ext/dolphin/`, `/ext/dolphin_themes/` en
   `/ext/dolphin-manifests/` ontstaan. Gebruik het liefst een kaartlezer.
   Overschrijf bestaande mappen als daarom wordt gevraagd. Had je eerder
   de 100-pack-zip, verwijder dan oude mappen onder `/ext/dolphin_themes/`
   die niet in de 50-lijst staan, of overschrijf de hele map. Het standaard
   `manifest.txt` is de 182-mix (32 stock + 50 thema's × L1/L2/L3; stock
   blijft kiesbaar). Verwijder de officiële animatiemappen niet.
3. Het `.dfu`-bestand is alleen voor herstel (qFlipper/DFU), zonder thema's.

Bestanden (elk onder 25 MB / 26214400 bytes), naast deze README in de releasemap,
gebouwd vanaf een schone tree (`BUILD_DIRTY 0`):

- firmware-updater: `flipper-z-f7-update-droplul-v3-p3-fw.tgz` (24287739 bytes, 23,16 MiB)
- SD-thema's en animaties: `flipper-z-f7-sd-dolphin-v3-p3.zip` (4977428 bytes, 4,75 MiB; 50 packs met weergavenamen van hoogstens 7 tekens, `LICENSE-ASSETS` en `THEME_PACKS.md`)
- DFU (herstel): `flipper-z-f7-full-droplul-v3-p3.dfu` (794953 bytes, 0,76 MiB)

Firmware-commit van de P3-bestanden: `505f14ec9`. De heap-/stabiliteitsbuilds `-p5` t/m `-p8` (zie hieronder) zijn gebouwd uit `droplul-merge`; firmware-commit van `-p8`: `f4b0d021a` (`BUILD_DIRTY 0`; latere commits zijn alleen documentatie). De oudere bestanden zonder `-p3` zijn vervangen (superseded) en hebben nog lange themanamen. Catalog-apps blijven compatibel met API 88.2.

Interne flash na de P3-build (COMPACT=1 DEBUG=0): `.text` 624012 (609,39 K),
`.rodata` 169668 (165,69 K). De **bruikbare vrije applicatie-flash** (ruimte
tussen het einde van de firmware en de radio-stack op `0x080D7000`) was daar
**85996 bytes (83,98 K)**.

Na `-p8` (commit `f4b0d021a`): `.text` 624900 (610,25 K), `.rodata` 169700
(165,72 K); bruikbare vrije flash **85076 bytes (83,08 K)**, gemeten met
`scripts/fwsize.py free build/f7-firmware-C/firmware.elf` (radio-stack op
`0x080D7000`). Het
ELF-sectiecijfer `.free_flash` (~254 K) loopt door tot het einde van de
interne flash en telt de gereserveerde 164 K voor de Bluetooth-radiostack
mee; dat is geen beschikbare ruimte. Firmware-image: 195 flash-pagina's
(laatste pagina 0,49% vol).



## Heap en stabiliteit (-p5 t/m -p8)

Op een MIFARE Classic 1K liep de NFC-app uit het geheugen. Wat er veranderd is (bestanden in `droplul-merge`):

- **Vijf parsers niet meer gebouwd:** `social_moscow`, `plantain`, `disney_infinity`, `aic` en `ndef_mfc` (uitgecommentarieerd in `applications/main/nfc/application.fam`; een oude kopie op de SD wordt ook overgeslagen). Hun lees- en parse-ondersteuning is weg; kaarten van die soorten worden als gewone MIFARE Classic getoond.
- **Parser-vangnet:** een supported-card-parser wordt niet geladen als er minder dan 16 KB heap vrij is (`nfc_supported_cards_logic.h`); de kaart wordt dan zonder parser getoond in plaats van een out-of-memory-crash.
- **Archive-zoeken:** maximaal 120 treffers, stopt onder 48 KB vrije heap met één melding ("refine"), en doorloopt `/ext/dolphin` en `/ext/dolphin_themes` niet.
- **Thema-menu-iconen:** worden vrijgegeven zodra een app start en worden niet vrijgegeven zolang een menu ze nog gebruikt.
- **Theme- en sound-service** draaien op één thread; power-service-stack 1 KB; LoaderMenu-stack 1,5 KB (stock 1 KB, Droplul eerder 2 KB). De NfcWorker-stack blijft op de stock-waarde van 8 KB, omdat ook third-party NFC-apps die gebruiken.

Gemeten in de emulator (niet op echte hardware): het laagste vrije geheugen tijdens NFC Read van een MFC 1K ligt op stock-niveau (~20–21 KB).

Bronnen van inspiratie (GPLv3): Unleashed, Momentum, en New Bot-theme/sound-werk tegen officiële 1.5.1. Officiële basis: tag 1.5.1, commit `9e810dc`.

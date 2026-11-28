# Droplul v3 — 50 themapacks

Robert vond 100 packs (en de 152-mix) te veel. Deze curatie houdt **50**
thema's, elk met de oorspronkelijke levels (`_L1`, `_L2`, `_L3` en `_Max`
in `/ext/dolphin/`; in het pack bovendien `_L1B`/`_L2B`/`_L3B`).

Selectie op 1-bit-beeldtaal: duidelijke scène, leesbare props en een
zichtbare groei van L1 naar L3. Daarnaast een gevarieerde mix van iconische
packs (Matrix, Space, Cyberpunk), Nederlandse feestdagen, Flipper-achtige
thema's (Radio, Circuit) en fantasy. Bij bijna-duplicaten bleef de
sterkere scène (bijvoorbeeld Ocean in plaats van Seaking; Pizza in plaats
van Chef/Baker). Sparse sport- en minigame-packs (zoals Tennis, Gym,
Paddles, Snake, Maze) vielen af.

## Gekozen (50)

alien, angel, arctic, astronomer, aviation, beach, carnival, castle,
cat, christmas, circus, circuit, coffee, cowboy, cyberpunk, desert,
dino, dj, dragon, dutch, egypt, ghost, glitch, halloween, hero,
jungle, kingsday, lighthouse, matrix, newyear, night, ninja, ocean,
pirate, pizza, radio, retro, robot, samurai, sinterklaas, solana,
space, spring, steampunk, sub, vaporwave, viking, winter, wizard, zen

## Niet meegeleverd (50)

archer, autumn, baker, basketball, bees, birthday, blocks, bookworm,
boxer, camping, chef, chess, climber, cyclist, detective, doctor, dog,
drummer, easter, farmer, firefighter, football, forest, golf, graduate,
guitar, gym, invaders, karate, magician, maze, olympics, paddles,
painter, photo, pianist, racing, royal, sailor, scientist, seaking,
server, skate, snake, storm, tennis, train, valentine, volcano, vr

De pixel-art blijft CC BY 4.0; zie `LICENSE-ASSETS`.

## Weergavenamen en geluiden

Weergavenamen in `theme.txt` zijn ten hoogste **7 tekens**. Meer raakt de
`<`/`>`-pijlen in Instellingen → Theme (zie QEMU-screenshots: 8-10 tekens
vullen het hele waardeveld). De lijst staat in `theme_display_names.txt`
(`<pack-id>=<naam>`); map- en id-namen zijn ongewijzigd. 23 van de 50 namen
werden korter, bijvoorbeeld Dinosaurus → Dino, Koningsdag → Oranje,
Onderzeeer → Sub, Printplaat → Circuit, Halloween → Pompoen, Nieuwjaar →
Oliebol. Toepassen en controleren:

```
python3 scripts/theme_packs_tool.py apply <SD>/dolphin_themes
python3 scripts/theme_packs_tool.py check <SD>/dolphin_themes
```

Als vangnet kapt de firmware zelf elke weergavenaam in Instellingen → Theme af
op 7 tekens (`THEME_DISPLAY_NAME_MAX` in `theme_logic.h`, UTF-8-veilig), ook
voor eigen packs. Map en id veranderen daar nooit door.

Alle geluiden hebben ten hoogste **32 noten** (21 boot-jingles zijn
herschreven). De firmware-cap blijft **48 noten**; sleutels met meer noten
worden afgekapt op 48 (een oneven laatste waarde valt weg).

## Testpacks voor de notencap

`test_packs/zz_clamp48` (48 noten, precies de cap) en `test_packs/zz_clamp60`
(60 noten, klem-pad: alleen de eerste 48 klinken, de hoge 3000 Hz-staart mag
nooit te horen zijn). Ze zitten bewust niet in de SD-zip; kopieer ze naar
`/ext/dolphin_themes/` om te testen. Zie `test_packs/README.md`.

## Manifestlimiet (48 KB)

De manifest-leesbuffer blijft **48 KB**. Een 400-animatie-manifest is ~34 KB,
de 182-mix 16 KB. Verhogen kost RAM (≈40 B per entry in de cache, reallocs
verdubbelen) op een toestel met weinig heap, dus de limiet blijft; wel is het
afkappen nu zichtbaar en veilig: boven 48 KB logt de firmware
`FURI_LOG_W` ("Manifest longer than 49152 bytes: cut off, using the first N
animations"), en de laatste, mogelijk halve regel en entry worden weggelaten
(geen entry met halve of nul-velden). Zie `animation_manifest.h`.

## Host-tests

`tests/host/run.sh` compileert de echte firmware-headers (`theme_logic.h`,
`animation_manifest.h`) met de host-compiler (ASan + UBSan) en test: noten-clamp
(48/60-testpacks), weergavenaam-inkorting, manifest-parser (chunkgrenzen,
CRLF, 48 KB-afkap) en de volgorde van de idle-lijst (vergeleken met de
v3.1-referentie op 300 willekeurige manifesten, plus alle 6 meegeleverde
manifesten).

## Manifesten

| Bestand | Regels | Inhoud |
|---|---|---|
| `manifest_stock-plus-mix_182.txt` | 182 | **standaard:** 32 stock + 50 thema's × L1/L2/L3 |
| `manifest_dolphin-only_200.txt` | 200 | 50 thema's × L1/L2/L3/Max, geen stock |
| `manifest_stock-plus-L1_82.txt` | 82 | 32 stock + 50 × L1 |
| `manifest_stock-plus-L2_82.txt` | 82 | 32 stock + 50 × L2 |
| `manifest_stock-plus-L3_82.txt` | 82 | 32 stock + 50 × L3 |
| `manifest_stock-only_32.txt` | 32 | alleen de officiële animaties |

Het standaardbestand wordt als `/ext/dolphin/manifest.txt` gezet. De
varianten staan in `/ext/dolphin-manifests/`. Officiële animatiemappen
komen uit de firmware-updater; verwijder die niet.

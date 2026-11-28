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

De gevalideerde packs (New Bot, `flipper-dolphin-50-curated-fixed`) gebruiken
in `theme.txt` een weergavenaam van ten hoogste **10 tekens**, zodat die in
Instellingen → Theme in het waardeveld past (map- en id-namen zijn
ongewijzigd). Voorbeelden: Sterrenkijker → Astronoom, Crypto/munten → Munten,
Sinterklaas → Sintklaas, Afgestudeerd zat niet in deze 50.

Alle geluiden hebben ten hoogste **32 noten** (21 boot-jingles zijn
herschreven). De firmware-cap blijft **48 noten** (compatibel en
future-proof).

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

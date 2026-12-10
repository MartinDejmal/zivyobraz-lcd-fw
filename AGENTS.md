# Pokyny pro AI agenty – zivyobraz-lcd-fw

Firmware pro LCD a MIP displeje, který zobrazuje obrázky ze služby Živý obraz
(zivyobraz.eu). Jeden zdrojový kód, více desek. Každá deska = jedna hlavička
v `include/boards/` + jedno `[env:...]` v `platformio.ini`.

Než začneš měnit kód, přečti si:

- `docs/adding-a-board.md` – postup pro novou desku (hlavní úkol v tomto projektu)
- `docs/architecture.md` – vrstvy firmwaru a kde co je
- `docs/build-and-run.md` – sestavení, tabulka desek, Windows
- `zivyobraz-protocol-description_cs.md` – protokol se serverem

## Přidání nového displeje / desky

1. **Zjisti, jestli backend už existuje** (`include/board_defs.h`):
   - `ZO_BACKEND_TFT_ESPI` – SPI TFT přes TFT_eSPI (ST7789, ILI9341, ILI9488, ST7796 …)
   - `ZO_BACKEND_SHARP_MIP` – Sharp Memory LCD přes U8g2
   - `ZO_BACKEND_ST7701_RGB` – Waveshare kulaté 480×480 (ST7701 + TCA9554)
   - `ZO_BACKEND_RGB_CH422G` – RGB panel + expander CH422G (Waveshare 4.3" / 5" / 7")
2. **Existující backend:** vytvoř `include/boards/<deska>.h` podle nejbližší
   existující desky a přidej `[env:<Nazev-Desky>]` s `extends =` správné skupiny
   (`backend_tft_espi`, `backend_sharp_mip`, `waveshare_s3_rgb`). Nic dalšího se
   neupravuje – `main.cpp`, konfigurace ani web UI ne.
3. **Nový backend:** nová konstanta v `board_defs.h` (další volné číslo je 5),
   třída implementující `IDisplay` (`src/display/display_hal.h`), větev
   v `src/display/display_factory.cpp`, skupina `[backend_xyz]` v `platformio.ini`
   s vlastními `lib_deps` a `lib_ignore` pro knihovny ostatních backendů.
   Celý `.cpp` backendu obal `#if ZO_DISPLAY_BACKEND == ZO_BACKEND_XYZ … #endif`.
4. Název nového env přidej do `default_envs` v `platformio.ini` a do matrixu
   v `.github/workflows/build.yml`. `build_firmware.bat` si menu desek čte
   z `platformio.ini` sám.
5. Doplň řádek do tabulky desek v `docs/build-and-run.md` a do `README.md`.

Piny, časování a inicializaci displeje ber z ověřeného zdroje (demo výrobce,
schéma, projekt, kde deska prokazatelně běží) a v hlavičce uveď, odkud jsou.
Nehádej je.

## Pravidla

- **Neměň číslo verze** (`ZO_FW_VERSION`, `ZO_API_VERSION` v `platformio.ini`),
  pokud o to uživatel výslovně nežádá. Firmware se hlásí jako 3.2.
- Hlavička desky smí obsahovat jen `#define` – čte ji i C kód knihoven přes
  `include/tft_setup.h`.
- Všechny desky jsou na jedné platformě (pioarduino, Arduino-ESP32 3.x / IDF 5.5,
  nastavená v `[env]`). Pro jednu desku jinou platformu nezaváděj.
- Po každé změně sestav **všechny envy, kterých se změna může týkat**
  (`pio run -e <env>`), u sdíleného kódu všechny (`pio run`). Hotovo je až když
  se přeloží bez chyb.
- `build_firmware.bat` musí zůstat s konci řádků CRLF. V CMD bloku v závorkách
  nesmí být `)` ani v `rem`/`echo` (uzavře blok) – používej `goto`.
- Komentáře v kódu anglicky, dokumentace v `docs/` česky.
- Výstup sestavení: `firmware/<env>/` – `.bin` (aplikace od 0x10000),
  `_full.bin` (celý flash od 0x0) a `manifest.json` pro ESP Web Tools.
  Vyrábí ho `scripts/export_firmware.py`, needituj ho ručně.

## Známé pasti (už jednou stály čas)

- TFT_eSPI: bez `LOAD_GLCD` se text tiše nevykreslí; na ESP32-S3 je nutné
  `USE_HSPI_PORT` nebo `USE_FSPI_PORT`, jinak pád v `init()` (StoreProhibited,
  EXCVADDR 0x10).
- RGB panely: framebuffer jen jeden (`num_fbs = 1`) v PSRAM + bounce buffery;
  dvojitý framebuffer a bounce buffery se nekombinují. Bounce buffery drž malé
  (10 řádků), TLS handshake potřebuje ~32 kB interní RAM.
- Waveshare kulaté desky: bzučák je na EXIO8 expanderu TCA9554 a musí být
  držený v log. 0, jinak deska píská.
- Waveshare 7": podsvícení je jen zap/vyp přes EXIO2 (CH422G), nejde stmívat.
  GPIO0 (BOOT) je tam datová linka RGB.
- ESP32-C3 a desky se 4 MB flash: `min_spiffs.csv`, jinak se firmware nevejde.
- Wi-Fi portál: během běžícího AP neskenuj sítě (telefon se odpojí) –
  seznam se načte před spuštěním AP.

## Ověření na hardwaru

Agent desku fyzicky nemá. Po změně řekni uživateli, co přesně otestovat,
a požádej o sériový log (115200 Bd; na Waveshare deskách je i na UART0).

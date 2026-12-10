# Architektura

## Entry point

- Firmware vstupuje přes `setup()` a `loop()` v `src/main.cpp`.
- `setup()` inicializuje: serial, config manager, Wi-Fi manager, protocol service, display, scheduler a web UI.
- `loop()` volá `Scheduler::tick()`, `WebUI::tick()` a periodicky vykreslí status screen, pokud zatím není validní obraz.

## Modulární rozdělení

### Core
- `src/core/boot.*`
- Inicializace serial linky a boot log banneru (FW/API/build/chip/reset reason).

### Configuration
- `src/config/config_manager.*`
- Správa runtime konfigurace (`RuntimeConfig`) a perzistence přes `Preferences` (NVS namespace `zo_cfg`).
- Generuje/validuje 8místný numerický API klíč.

### Networking
- `src/net/wifi_manager.*`
- STA připojení + reconnect logika.
- Fallback do AP+STA režimu s captive DNS (`DNSServer`) při chybějícím SSID nebo neúspěšném connectu.

### Protocol compatibility
- `src/protocol/protocol_compat.*`, `src/protocol/protocol_models.h`, `src/protocol/http_body_stream.*`
- Staví JSON metadata payload, odesílá HTTP/HTTPS POST, parsuje status line + hlavičky.
- Předává body stream callbacku pro dekodér bez plného bufferování payloadu.

### Image pipeline
- `src/image/image_decoder.*`, `src/image/indexed_framebuffer.*`
- Signaturový probe (`PNG/Z1/Z2/Z3`) v okně `probeLimit`.
- Dekódování `PNG` (pngle) a `Z1/Z2/Z3` do `IndexedFramebuffer`.

### Funkce převzaté ze zivyobraz-fw 3.2
- `src/sensors/sensor_manager.*` – I2C senzory (SHT4x, BME280, SCD4x, STCC4), data jdou do JSON `sensors`.
- `src/core/board_info.*` – teplota čipu, napětí baterie, důvod resetu (texty jako v 3.2).
- `src/net/ota_updater.*` – OTA podle `X-OTA-Update` (HTTPUpdate).
- `src/net/improv_service.*` – Improv Wi-Fi přes sériovou linku, aktivní v AP režimu.

### Deska a display
- `include/board.h` + `include/boards/<deska>.h`: vše, co je specifické pro desku (název, backend displeje, rozlišení, kulatý/hranatý, piny). Env v `platformio.ini` vybírá hlavičku přes `ZO_BOARD_HEADER`.
- `src/display/display_hal.h`: rozhraní `IDisplay`.
- `src/display/display_factory.*`: vytvoří backend podle `ZO_DISPLAY_BACKEND`, `main.cpp` pracuje jen s `IDisplay`.
- Backendy (kompiluje se vždy jen ten zvolený):
  - `tft_espi_display.*` – SPI TFT přes TFT_eSPI (ST7789, ILI9488); TFT_eSPI čte nastavení z hlavičky desky přes `include/tft_setup.h`.
  - `sharp_mip_display.*` – Sharp Memory-in-Pixel přes U8g2.
  - `rgb_display.*` – společný displej pro RGB panely přes `esp_lcd`: framebuffer v PSRAM + bounce buffery, text přes Adafruit GFX. Panel vybírá backend:
    - `st7701/*` – ST7701 (Waveshare kulaté 2.1" / 2.8C, 480×480), init sekvence přes SPI + TCA9554.
    - `rgb_ch422g/*` – čistý RGB panel bez init sekvence + expander CH422G (Waveshare 7" 800×480; stejná rodina jako 4.3" / 5").
- Render indexovaných barev (0..6) na RGB565 a mapování souřadnic podle rotace.

### Runtime orchestrace
- `src/runtime/scheduler.*`
- Tick-based state machine (interval 90 s), koordinuje sync/decode/render, rozhoduje o commitu timestampu.

### Diagnostics
- `src/diagnostics/*`
- Log makra do serialu + ring bufferu pro web debug.
- Systémové informace (chip/flash/SDK).

### Web UI
- `src/web/web_ui.*`
- HTTP server (port 80), SPA stránka + API endpointy pro status, konfiguraci, preview, logy a restart.

## Datový tok (aktuální implementace)

1. Scheduler při ticku ověří Wi-Fi stav.
2. Při aktivním spojení zavolá `ProtocolCompatService::performSync(...)`.
3. Body callback dekóduje image stream do framebufferu.
4. Při úspěchu se renderuje do display backendu.
5. Timestamp se uloží do konfigurace pouze při úspěšném decode+render scénáři pro změněný obsah.

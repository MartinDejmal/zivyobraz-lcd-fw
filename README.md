# Živý obraz LCD firmware (ESP32 + LCD/TFT displeje)

Firmware pro ESP32 (Arduino / PlatformIO), který se periodicky připojuje k serveru Živý obraz, stahuje obrazová data a vykresluje je na LCD/TFT displej. Projekt obsahuje i lokální webové rozhraní pro konfiguraci, stav zařízení a náhled posledního framebufferu.

Funkčně odpovídá e-ink firmwaru zivyobraz-fw 3.2 (serveru se hlásí jako verze 3.2): formáty PNG/Z1/Z2/Z3, interval podle `PreciseSleep`, I2C senzory, Improv Wi-Fi a stejná data o zařízení. Co je u LCD jinak, je v [`docs/zivyobraz-3.2-funkce.md`](docs/zivyobraz-3.2-funkce.md).

## Hlavní funkce

- Periodický sync přes HTTP/HTTPS `POST /index.php?timestampCheck={0|1}` s hlavičkou `X-API-Key`.
- Parsování řídicích hlaviček (`Timestamp`, `PreciseSleep`, `Rotate`, `PartialRefresh`, `ShowNoWifiError`, `ForceWifiFullScan`, `X-OTA-Update`).
- Dekódování obrazových streamů `PNG` (pngle), `Z1`, `Z2`, `Z3` do interního indexovaného framebufferu.
- Interval synchronizace podle hlavičky `PreciseSleep` (15 s až 24 h, bez hlavičky 90 s).
- OTA aktualizace podle hlavičky `X-OTA-Update` – připravená, zatím vypnutá (`ZO_FEATURE_OTA=0`).
- I2C senzory SHT4x, BME280, SCD4x, STCC4 (na deskách s `ZO_I2C_SDA/SCL`), napětí baterie, teplota čipu.
- Improv Wi-Fi přes sériovou linku (nastavení Wi-Fi z webového flasheru).
- Render framebufferu na displej (včetně rotace podle hlavičky `Rotate`).
- Wi-Fi STA režim + fallback do captive AP portálu při chybějící/selhané konfiguraci.
- Web UI na portu 80 (`/`, `/api/status`, `/api/config`, `/api/preview.bmp`, `/api/log`, `/api/wifi/scan`, `/api/restart`).

## Architektura (high-level)

- `main.cpp`: boot, inicializace modulů, hlavní `loop()`.
- `src/runtime/scheduler.*`: periodický orchestration cyklu Wi-Fi -> protocol sync -> decode -> render -> timestamp commit.
- `src/protocol/*`: request/response kompatibilita a streamování HTTP body.
- `src/image/*`: signaturový probe a dekódování `Z1/Z2/Z3`.
- `include/boards/*`: definice desek (piny, displej, backend) – jedna hlavička na desku.
- `src/display/*`: HAL + backendy (TFT_eSPI, Sharp MIP, RGB panely ST7701 a CH422G) a factory.
- `src/net/wifi_manager.*`: STA připojení, reconnect, AP portal a captive DNS.
- `src/config/config_manager.*`: runtime konfigurace + perzistence v NVS (`Preferences`).
- `src/web/web_ui.*`: SPA + REST endpointy pro správu zařízení.

## Konfigurace

Hlavní konfigurační oblasti:
- Wi-Fi (`ssid`, `password`)
- Server (`host`, `useHttps`, endpoint path)
- Display (`width`, `height`, piny, rotace)
- Protokol (`apiKey`, `wireDebug`, diagnostický fallback `timestampCheck=0`)

Výchozí hodnoty jsou v `ConfigManager::loadDefaults()` a část konfigurace je persistována do NVS.

## Getting started

1. Otevřete projekt v PlatformIO.
2. Vyberte env své desky v `platformio.ini` (tabulka níže).
3. Připojte ESP32 (default serial/upload 115200).
4. Nahrajte firmware.
5. Po startu sledujte Serial monitor.
   - Pokud není nastavena Wi-Fi, zařízení spustí captive AP (SSID ve tvaru `<device>-<hex>`, heslo `zivyobraz-setup`).
6. Otevřete web UI na `http://<ip-adresa-zarizeni>/` a nastavte Wi-Fi + server.

## Podporované desky

| Env | Deska | Displej |
|---|---|---|
| `esp32dev` | ESP32 DevKit | ST7789 240×240 |
| `esp32c3-sharp-ls027b7dh01` | ESP32-C3 | Sharp LS027B7DH01 400×240 |
| `LaskaKit-ESPD-35` | LaskaKit ESPD-3.5 | ILI9488 480×320 |
| `Waveshare-ESP32-S3-Touch-LCD-2_1` | Waveshare ESP32-S3-Touch-LCD-2.1 | kulatý ST7701 480×480 |
| `Waveshare-ESP32-S3-Touch-LCD-2_8C` | Waveshare ESP32-S3-Touch-LCD-2.8C | kulatý ST7701 480×480 |
| `Waveshare-ESP32-S3-Touch-LCD-7` | Waveshare ESP32-S3-Touch-LCD-7 | 7" RGB 800×480 (ST7262) |

Přidání další desky: [`docs/adding-a-board.md`](docs/adding-a-board.md).

## Build / flash / run

`build_firmware.bat` (Windows) nabídne seznam desek a sestaví vybranou nebo všechny; `pio run` / `build_all.sh` sestaví všechny. Do `firmware/<env>/` uloží
pro každou samostatný `.bin` (aplikace) a `_full.bin` (vše v jednom, nahrává se na 0x0).
Podrobný postup je v `docs/build-and-run.md`.

## Dokumentace

- Rozcestník: [`docs/README.md`](docs/README.md)
- Architektura: [`docs/architecture.md`](docs/architecture.md)
- Konfigurace: [`docs/configuration.md`](docs/configuration.md)
- Runtime + networking: [`docs/runtime-and-networking.md`](docs/runtime-and-networking.md)
- Web UI a API: [`docs/web-ui.md`](docs/web-ui.md)
- Build/flash: [`docs/build-and-run.md`](docs/build-and-run.md)
- Troubleshooting a omezení: [`docs/troubleshooting.md`](docs/troubleshooting.md)

## Aktuální omezení

- `PartialRefresh` je předán do renderu jen jako hint; LCD vždy překreslí celý obraz (na LCD to nevadí).
- `lastTimestamp` se při bootu nenačítá z NVS (po restartu se vždy začíná novou synchronizací).

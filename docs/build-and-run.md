# Build, flash a spuštění

## Požadavky

- PlatformIO (CLI nebo VS Code extension)
- jedna z podporovaných desek (tabulka níže)

## Podporované desky

| Env | Deska | Displej | Backend | Platforma |
|---|---|---|---|---|
| `esp32dev` | ESP32 DevKit | ST7789 240×240 SPI | TFT_eSPI | espressif32 6.13.0 (Arduino 2.x) |
| `esp32c3-sharp-ls027b7dh01` | ESP32-C3 DevKitM | Sharp LS027B7DH01 400×240 MIP | U8g2 | espressif32 6.13.0 (Arduino 2.x) |
| `LaskaKit-ESPD-35` | LaskaKit ESPD-3.5 (ESP32-S3) | ILI9488 480×320 SPI | TFT_eSPI | espressif32 6.13.0 (Arduino 2.x) |
| `Waveshare-ESP32-S3-Touch-LCD-2_1` | Waveshare ESP32-S3-Touch-LCD-2.1 | ST7701 480×480 RGB, kulatý | esp_lcd + Adafruit GFX | pioarduino 55.03.34 (Arduino 3.3) |
| `Waveshare-ESP32-S3-Touch-LCD-2_8C` | Waveshare ESP32-S3-Touch-LCD-2.8C | ST7701 480×480 RGB, kulatý | esp_lcd + Adafruit GFX | pioarduino 55.03.34 (Arduino 3.3) |
| `Waveshare-ESP32-S3-Touch-LCD-7` | Waveshare ESP32-S3-Touch-LCD-7 | ST7262 800×480 RGB + CH422G | esp_lcd + Adafruit GFX | pioarduino 55.03.34 (Arduino 3.3) |

Piny a parametry každé desky jsou v `include/boards/<deska>.h`. Waveshare desky potřebují OPI PSRAM (framebuffer 450 kB, u 7" 750 kB), env to nastavuje samo. Podsvícení 7" jde jen zapnout/vypnout (EXIO2 na expanderu), stmívat nejde.

## Build všech desek najednou

```bash
pio run            # všechny desky z default_envs
./build_all.sh     # totéž (Linux/macOS)
build_firmware.bat # Windows: nabídka, vybereš desku (nebo A = všechny)
```

Po každém buildu skript `scripts/export_firmware.py` uloží výsledek do `firmware/<env>/`:

| Soubor | K čemu |
|---|---|
| `zivyobraz-lcd_<env>_v<verze>.bin` | jen aplikace (OTA / webová aktualizace) |
| `zivyobraz-lcd_<env>_v<verze>_full.bin` | bootloader + tabulka oddílů + aplikace v jednom, nahrává se na adresu **0x0** |
| `manifest.json` | manifest pro ESP Web Tools (webový flasher) |

Nahrání sloučeného souboru z příkazové řádky:

```bash
esptool.py --chip esp32s3 write_flash 0x0 firmware/LaskaKit-ESPD-35/zivyobraz-lcd_LaskaKit-ESPD-35_v3.2_full.bin
```

Nebo přes webový flasher (např. esp32flasher.chiptron.cz) – stačí vybrat `_full.bin` a adresu 0x0.

## Jedna deska

```bash
pio run -e LaskaKit-ESPD-35
pio run -e LaskaKit-ESPD-35 -t upload
pio device monitor -b 115200
```

Windows: `build_firmware.bat LaskaKit-ESPD-35`.

## GitHub Actions

`.github/workflows/build.yml` sestaví každou desku zvlášť (matrix) a nahraje `firmware/<env>/` jako artefakt. Při pushnutí tagu `v*` se BIN soubory všech desek přiloží k GitHub Release.

## Zprovoznění zařízení

1. Flash firmware.
2. Otevřít serial monitor (`115200`). Waveshare desky logují přes nativní USB (USB CDC).
3. Pokud není STA konfigurace, zařízení spustí AP portal.
4. Otevřít `http://<ip>` (v AP režimu typicky `http://192.168.4.1/`).
5. Nastavit SSID/heslo a server host + HTTPS.
6. Po úspěšném připojení běží periodický sync přes scheduler.

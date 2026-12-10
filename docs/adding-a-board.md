# Přidání nové desky

Všechno, co je specifické pro desku, je na dvou místech:

1. **`include/boards/<deska>.h`** – název, backend displeje, rozlišení, piny.
2. **`platformio.ini`** – jedno `[env:...]`, které vybere hlavičku, platformu a knihovny.

`main.cpp`, `config_manager.cpp` ani nic dalšího se neupravuje.

## 1. Deska s displejem, pro který už backend existuje

Příklad: další SPI TFT (ST7789, ILI9341, ILI9488, ST7796 …) přes TFT_eSPI.

**`include/boards/moje_deska.h`**

```c
#pragma once
#define ZO_BOARD_NAME "Moje-Deska"          // posílá se serveru jako "board"
#define ZO_DISPLAY_BACKEND ZO_BACKEND_TFT_ESPI
#define ZO_DISPLAY_TYPE "st7796"             // posílá se serveru jako display.type
#define ZO_DISPLAY_WIDTH 480                 // rozměr obrázku ze serveru (po rotaci)
#define ZO_DISPLAY_HEIGHT 320
#define ZO_DISPLAY_ROTATION 1
#define ZO_DISPLAY_ROUND 0                   // 1 = kulatý displej

#define ZO_PIN_MOSI 11
#define ZO_PIN_SCLK 12
#define ZO_PIN_CS 10
#define ZO_PIN_DC 9
#define ZO_PIN_RST -1
#define ZO_PIN_BL 45

// TFT_eSPI setup – knihovna ho načte přes include/tft_setup.h
#define USER_SETUP_LOADED 1
#define ST7796_DRIVER 1
#define TFT_WIDTH 320
#define TFT_HEIGHT 480
#define TFT_MOSI ZO_PIN_MOSI
#define TFT_SCLK ZO_PIN_SCLK
#define TFT_CS ZO_PIN_CS
#define TFT_DC ZO_PIN_DC
#define TFT_RST ZO_PIN_RST
#define TFT_BL ZO_PIN_BL
#define TFT_BACKLIGHT_ON HIGH
#define SPI_FREQUENCY 40000000
#define LOAD_GLCD          // bez fontu se text tiše nevykreslí!
// ESP32-S3 + Arduino-ESP32 >= 2.0.15: nutné USE_HSPI_PORT (nebo USE_FSPI_PORT),
// jinak TFT_eSPI spadne v init() (StoreProhibited, EXCVADDR 0x10)
```

**`platformio.ini`**

```ini
[env:Moje-Deska]
extends = backend_tft_espi
board = esp32-s3-devkitm-1
build_flags =
  ${env.build_flags}
  -D ZO_BOARD_HEADER=\"boards/moje_deska.h\"
```

A název env přidat do `default_envs` a do matrixu v `.github/workflows/build.yml`.
Hotovo: `pio run -e Moje-Deska` → `firmware/Moje-Deska/`.

Další Waveshare kulatá deska se stejným zapojením (ST7701) = hlavička se
`ZO_DISPLAY_BACKEND ZO_BACKEND_ST7701_RGB` + env s `extends = waveshare_s3_rgb`.

Další deska s čistým RGB panelem a expanderem CH422G (Waveshare 4.3" / 5") =
kopie `include/boards/waveshare_s3_lcd7.h` s jejím rozlišením, piny `ZO_RGB_*`,
časováním a linkami `ZO_EXIO_*` + env s `extends = waveshare_s3_rgb`.

## 2. Displej, pro který backend ještě není

1. Přidat konstantu do `include/board_defs.h` (`#define ZO_BACKEND_XYZ 5`, další volné číslo).
2. Napsat třídu implementující `IDisplay` (`src/display/display_hal.h`):
   `begin`, `clear`, `drawTestPattern`, `drawStatusScreen`, `renderIndexed`, `setBacklight`.
   Celý `.cpp` obalit `#if ZO_DISPLAY_BACKEND == ZO_BACKEND_XYZ … #endif`, aby se
   kompiloval jen v envech, které ho používají.
3. Přidat větev do `src/display/display_factory.cpp`.
4. V `platformio.ini` založit skupinu `[backend_xyz]` s platformou, `lib_deps`
   a `lib_ignore` (knihovny ostatních backendů), a desky ji rozšiřují přes `extends`.

## Pravidla hlavičky desky

| Makro | Povinné | Význam |
|---|---|---|
| `ZO_BOARD_NAME` | ano | identifikace desky pro server a log |
| `ZO_DISPLAY_BACKEND` | ano | `ZO_BACKEND_TFT_ESPI` / `ZO_BACKEND_SHARP_MIP` / `ZO_BACKEND_ST7701_RGB` / `ZO_BACKEND_RGB_CH422G` |
| `ZO_DISPLAY_TYPE` | ano | typ displeje pro server (`display.type`) |
| `ZO_DISPLAY_WIDTH`, `ZO_DISPLAY_HEIGHT` | ano | rozlišení, které se posílá serveru a alokuje framebuffer |
| `ZO_DISPLAY_ROTATION` | ne (0) | rotace panelu |
| `ZO_DISPLAY_ROUND` | ne (0) | kulatý displej – stavová obrazovka se drží uvnitř kruhu |
| `ZO_PIN_MOSI/SCLK/CS/DC/RST/BL` | ne (-1) | piny (pro web UI, log a podsvícení) |
| `ZO_ST7701_PANEL` | jen ST7701 | `ZO_ST7701_PANEL_WAVESHARE_21` / `_28C` |
| `ZO_I2C_SDA`, `ZO_I2C_SCL` | ne | I2C pro senzory; bez nich jsou senzory vypnuté |
| `ZO_BAT_ADC_PIN`, `ZO_BAT_DIVIDER` | ne | ADC pin a poměr děliče pro `vccVoltage`; bez nich se napětí neposílá |

Hlavička smí obsahovat jen `#define` (čte ji i C kód knihoven přes `tft_setup.h`).

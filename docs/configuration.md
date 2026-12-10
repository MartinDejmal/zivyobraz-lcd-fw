# Konfigurace

## RuntimeConfig struktura

Definice je v `include/project_config.h`:
- `boardName`
- `display` (`typeName`, `round`, `width`, `height`, `pins`, `rotation`)
- `wifi` (`ssid`, `password`)
- `server` (`host`, `useHttps`, `endpointPath`)
- `versions` (`fwVersion`, `apiVersion`)
- `apiKey`
- `lastTimestamp`
- `protocolDebug` (`wireDebug`, `forceTimestampCheckZeroOnMissingTimestamp`)

## Výchozí hodnoty

Nastavuje `ConfigManager::loadDefaults()`:
- board a display: z hlavičky desky `include/boards/<deska>.h` (`ZO_BOARD_NAME`, `ZO_DISPLAY_*`, `ZO_PIN_*`), viz [`adding-a-board.md`](adding-a-board.md)
- server: `cdn.zivyobraz.eu`, HTTPS zapnuto, path `/index.php`
- Wi-Fi: prázdné SSID/password
- API key: při startu validace; pokud chybí/invalid, vygeneruje se nový 8-digit key

## NVS perzistence

Ukládá se namespace `zo_cfg`, klíče:
- `wifi_ssid`, `wifi_pass`, `host`, `https`, `api_key`, `last_ts`

## Důležité chování

- `lastTimestamp` se z NVS při `load()` záměrně nenačítá.
- `setWifi()` vyžaduje neprázdné SSID; prázdné heslo znamená „ponechat stávající“.
- `setServer()` ponechá původní host, pokud je nový host prázdný.

## Build-time přepínače

`platformio.ini` definuje:
- `ZO_BOARD_HEADER` (per env) – která hlavička desky se použije
- `ZO_FW_VERSION`, `ZO_API_VERSION`, `ZO_BUILD_DATE`
- feature flagy (`ZO_FEATURE_WIFI`, `ZO_FEATURE_HTTPS`, `ZO_FEATURE_OTA` – OTA je zatím vypnuté, `1` ho zapne)
- `PROTOCOL_WIRE_DEBUG`

`PROTOCOL_WIRE_DEBUG=1` zapíná wire debug default už v konfiguraci.

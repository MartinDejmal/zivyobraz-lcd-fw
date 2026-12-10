# Funkce převzaté ze zivyobraz-fw 3.2

LCD firmware je samostatný kód. Se zivyobraz-fw (e-ink) sdílí protokol, ne zdrojáky.
Funkčně ale odpovídá verzi 3.2, a proto se serveru hlásí jako `fwVersion` i `apiVersion` 3.2.

## Přehled

| Funkce | zivyobraz-fw 3.2 | LCD firmware |
|---|---|---|
| PNG | pngle, převod na barvy displeje | pngle, převod na 7 barev (stejné prahy jako typ 7C) |
| `PreciseSleep` | délka hlubokého spánku | interval synchronizace, omezený na 15 s až 24 h |
| `X-OTA-Update` | HTTPUpdate, restart | **zatím vypnuto** (`ZO_FEATURE_OTA=0`, hlavička se jen zaloguje). Po zapnutí: HTTPUpdate, restart; posílá `x-ESP32-version: <deska>/<fw>`; po selhání pauza 1 h pro stejnou URL |
| `ForceWifiFullScan` | smaže cache BSSID/kanálu pro rychlé probuzení | přijme a zaloguje (LCD nespí a žádnou cache nemá) |
| Senzory SHT4x / BME280 / SCD4x / STCC4 | měření po probuzení, CO2 single-shot (čekání až 35 s) | stejné senzory; CO2 senzory běží kontinuálně, čtení nikdy neblokuje web UI |
| JSON `system.cpuTemp` | ano | ano |
| JSON `system.vccVoltage` | ano | jen desky s děličem (`ZO_BAT_ADC_PIN`), např. ESPD-3.5 |
| JSON `system.resetReason` | text (`poweron`, `software`…) | text, stejné hodnoty |
| JSON `network.lastDownloadDuration` | ano | ano (doba synchronizace bez vykreslení) |
| JSON `display.lastRefreshDuration` | ano | ano (doba vykreslení) |
| JSON `sensors` | ano | ano |
| Improv Wi-Fi (sériová linka) | ano, v AP režimu | ano, v AP režimu; po úspěchu uloží Wi-Fi a restartuje |

## Senzory podle desky

| Deska | I2C | Baterie |
|---|---|---|
| LaskaKit ESPD-3.5 | μŠup: SDA 42, SCL 2 | GPIO 9, dělič 1,769 |
| ESP32 DevKit | SDA 21, SCL 22 | – |
| ESP32-C3 + Sharp | vypnuto (doplnit `ZO_I2C_SDA/SCL` podle zapojení) | – |
| Waveshare 2.1" / 2.8C | SDA 15, SCL 7 (sdílená sběrnice s expanderem) | – |
| Waveshare 7" | SDA 8, SCL 9 (sdílená s CH422G a dotykem GT911) | – |

Senzor se hledá jednou po startu, v pořadí SHT4x → BME280 → SCD4x → STCC4.
Použije se první nalezený. Hodnota se čte každých 10 s a posílá se s každou synchronizací.

## Tabulka oddílů

Desky se 4 MB flash (`esp32dev`, `esp32c3-sharp-ls027b7dh01`) používají `min_spiffs.csv`
(2× 1,9 MB pro aplikaci). Výchozí tabulka má jen 2× 1,25 MB a firmware s PNG,
senzory a OTA by se do ní nevešel. Tabulku oddílů nejde změnit přes OTA, takže
první nahrání nové verze na tyto desky musí jít přes USB (`_full.bin` na 0x0).

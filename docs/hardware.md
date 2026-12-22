# Hardware

**Adafruit ESP32-S3 Reverse TFT Feather**: ESP32-S3 with 4 MB flash and 2 MB
PSRAM, a 240 × 135 ST7789 colour TFT on the front, and three buttons, D0, D1 and
D2, beside the screen. Nothing else is needed: power it from USB-C (or a LiPo on
the battery socket).

## Block diagram

```mermaid
flowchart LR
    subgraph F["ESP32-S3 Reverse TFT Feather"]
        USB["USB-C<br/>power + serial"]
        S3["ESP32-S3<br/>Wi-Fi 2.4 GHz"]
        TFT["ST7789 TFT<br/>240 x 135"]
        D0["D0 button<br/>(also BOOT)"]
        D1["D1 button"]
        D2["D2 button"]
        PWR["TFT power switch"]
    end
    USB --> S3
    S3 -- "SPI: CS 42, DC 40, RST 41" --> TFT
    S3 -- "GPIO45 PWM backlight" --> TFT
    S3 -- "GPIO7 high" --> PWR --> TFT
    D0 -- "GPIO0, pulled up,<br/>low when pressed" --> S3
    D1 -- "GPIO1, pulled down,<br/>high when pressed" --> S3
    D2 -- "GPIO2, pulled down,<br/>high when pressed" --> S3
    S3 -. "Wi-Fi" .-> LB["LumaBoard"]
```

## Pins

| What | GPIO | Notes |
|---|---|---|
| D0 button | 0 | Pulled up, reads low when pressed. Also BOOT: holding it while plugging in starts the bootloader |
| D1 button | 1 | Pulled down, reads high when pressed. Hold while starting to forget Wi-Fi |
| D2 button | 2 | Pulled down, reads high when pressed |
| TFT CS / DC / RST | 42 / 40 / 41 | SPI to the ST7789 |
| TFT backlight | 45 | PWM, 0-255 |
| TFT power | 7 | Must be high for the screen (and STEMMA QT) to have power |

The pins are in `include/config.h`. If the rows come out upside down for the
way you stand it, set `SCREEN_ROTATION` to 1; if a row isn't next to its
button, change `KEY_FOR_ROW`.

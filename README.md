# LumaKeys

Three buttons that switch lights, with a small screen showing whether each one
is on. It runs on an [Adafruit ESP32-S3 Reverse TFT Feather](https://www.adafruit.com/product/5691)
and switches the lights through a [LumaBoard](https://github.com/markbac/lumaboard)
home server (which talks to Home Assistant), so the Feather holds no Home
Assistant token.

```
+----------------------------------------+
|  Hall light               ( OFF )  |  <- D0
|----------------------------------------|
|  Reading lamp                 (  ON )  |  <- D1
|----------------------------------------|
|  Desk lamp                  ( OFF )  |  <- D2
+----------------------------------------+
```

- **D0, D1, D2** each switch one light: the first three in LumaBoard's
  `lights.entities` list, in order.
- A press shows `...` until the lamp answers, then the new state. `FAIL`
  for 3 seconds if it didn't work.
- The states are read every 4 seconds, so switching the lights anywhere else
  shows here too. `--` means LumaBoard or the lamp can't be reached.
- The screen follows LumaBoard's night schedule; at night a press still works
  and lights the screen for 15 seconds.

**Full documentation, with architecture (C4), sequence and hardware diagrams,
the API it uses and the Doxygen code reference:
<https://markbac.github.io/lumakeys/>** (source in [docs/](docs/)).

## Quick start

1. In LumaBoard's settings, turn on **Lights** and list the lights, in
   button order (D0 first).
2. Copy `include/local_config.example.h` to `include/local_config.h` and set
   your LumaBoard address (optional: it can also be typed on the setup page).
3. Build and flash with [PlatformIO](https://platformio.org/):

   ```powershell
   pio run -t upload
   ```

4. On your phone, join the Wi-Fi **LumaKeys-setup**, choose your network,
   type its password and the LumaBoard address, and save. The Feather restarts
   and shows the lights.

Hold **D1** while plugging in (5 seconds) to forget Wi-Fi and set it up again.

## Docs

```powershell
pip install mkdocs-material
```

```powershell
mkdocs serve
```

```powershell
doxygen Doxyfile
```

GitHub Actions builds the firmware and publishes both on every push to `main`.

## Licence

MIT. Uses Adafruit's GFX and ST7789 libraries (BSD), ArduinoJson (MIT) and
WiFiManager (MIT).

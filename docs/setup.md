# Build, flash and Wi-Fi

## 1. LumaBoard

In LumaBoard's settings, turn on **Lights** and list up to six Home Assistant
lights (`light.` or `switch.` entities) with a label each. The first three are
D0, D1 and D2. Check with:

```powershell
curl.exe -s http://lumaboard.local:8101/api/lights
```

## 2. Build and flash

Install [PlatformIO](https://platformio.org/). Optionally copy
`include/local_config.example.h` to `include/local_config.h` and set your
LumaBoard address there (it is gitignored), then plug the Feather in and run:

```powershell
pio run -t upload
```

If the upload can't find the board, hold **D0** (BOOT), press **Reset**, let go
of D0, and run the upload again. Logs:

```powershell
pio device monitor
```

## 3. Wi-Fi

```mermaid
sequenceDiagram
    actor You
    participant F as Feather
    participant P as Phone
    participant W as Home Wi-Fi
    F->>F: no saved Wi-Fi: start "LumaKeys-setup"
    F->>F: screen: "Wi-Fi setup"
    You->>P: join LumaKeys-setup
    P->>F: setup page opens
    You->>P: choose network, type password and LumaBoard address, Save
    P->>F: details
    F->>F: save in its own flash, restart
    F->>W: connect
    F->>F: read the lights, show them
```

The password is typed only on the phone and kept in the ESP32's own flash; it
is never in the code.

To change Wi-Fi or the LumaBoard address, **hold D1 while plugging in** until
the screen says "Wi-Fi forgotten" (5 seconds), then set it up again.

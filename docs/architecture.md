# Architecture

The [C4 model](https://c4model.com/) from the outside in. Boxes use the usual C4 colours: dark blue for
people, blue for this system and its parts, grey for things outside it.

## Level 1: system context

```mermaid
flowchart TB
    you(["<span style='color:#fff'><b>You</b><br/><i>[Person]</i><br/>Press a button,<br/>glance at the screen</span>"]):::person
    keys["<span style='color:#fff'><b>LumaKeys</b><br/><i>[Software system]</i><br/>ESP32-S3 Reverse TFT Feather<br/>with three buttons</span>"]:::system
    board["<span style='color:#fff'><b>LumaBoard</b><br/><i>[Software system]</i><br/>Home server: which lights may<br/>be switched, night schedule</span>"]:::system
    ha["<span style='color:#fff'><b>Home Assistant</b><br/><i>[External]</i><br/>Light and switch entities</span>"]:::ext
    lamps["<span style='color:#fff'><b>Lights</b><br/><i>[External]</i><br/>Smart bulbs, dimmers, lamps</span>"]:::ext
    you -- "Presses" --> keys
    keys -- "JSON over HTTP<br/>(LAN)" --> board
    board -- "States, light.turn_on/off<br/>(REST + token)" --> ha
    ha -- "Cloud or local<br/>integration" --> lamps
    classDef person fill:#08427b,stroke:#052e56,color:#fff
    classDef system fill:#1168bd,stroke:#0b4884,color:#fff
    classDef ext fill:#8a8a8a,stroke:#6b6b6b,color:#fff
    classDef cont fill:#438dd5,stroke:#2e6295,color:#fff
    classDef comp fill:#85bbf0,stroke:#5d82a8,color:#000
    classDef boundary fill:none,stroke:#888,stroke-dasharray:6 4
```

The Feather only talks to LumaBoard. Home Assistant's token stays on the
server, and LumaBoard switches only the lights in its own list.

## Level 2: containers

```mermaid
flowchart LR
    you(["<span style='color:#fff'><b>You</b><br/><i>[Person]</i></span>"]):::person
    subgraph home["Home network"]
        fw["<span style='color:#fff'><b>LumaKeys firmware</b><br/><i>[Container: C++, Arduino ESP32 3.3,<br/>Adafruit GFX]</i><br/>Reads buttons, draws the rows,<br/>polls the lights</span>"]:::cont
        api["<span style='color:#fff'><b>LumaBoard server</b><br/><i>[Container: Python, Docker]</i><br/>/api/lights, /api/lights/set,<br/>/api/strip</span>"]:::cont
        cfg[("<span style='color:#fff'><b>LumaBoard config</b><br/><i>[JSON file]</i><br/>lights.entities (order = buttons),<br/>night schedule, HA token</span>")]:::cont
    end
    ha["<span style='color:#fff'><b>Home Assistant</b><br/><i>[External]</i></span>"]:::ext
    you -- "Presses<br/>D0/D1/D2" --> fw
    fw -- "GET lights every 4 s,<br/>POST on a press,<br/>GET schedule every 60 s" --> api
    api -- "Reads" --> cfg
    api -- "GET states,<br/>POST services" --> ha
    classDef person fill:#08427b,stroke:#052e56,color:#fff
    classDef system fill:#1168bd,stroke:#0b4884,color:#fff
    classDef ext fill:#8a8a8a,stroke:#6b6b6b,color:#fff
    classDef cont fill:#438dd5,stroke:#2e6295,color:#fff
    classDef comp fill:#85bbf0,stroke:#5d82a8,color:#000
    classDef boundary fill:none,stroke:#888,stroke-dasharray:6 4
    class home boundary
```

## Level 3: firmware components

```mermaid
flowchart TB
    subgraph fwb["Firmware"]
        main["<b>main.cpp</b><br/><i>[Arduino loop]</i><br/>Buttons and debounce, press handling,<br/>polling, backlight, Wi-Fi setup"]:::comp
        lb["<b>lumaboard.cpp</b><br/><i>[HTTPClient + ArduinoJson]</i><br/>GET /api/lights, POST /api/lights/set,<br/>GET /api/strip screen.on"]:::comp
        scr["<b>screen.cpp</b><br/><i>[Adafruit ST7789 + GFX canvas]</i><br/>Rows, pills, full-screen messages"]:::comp
        cfg["<b>config.h</b><br/><i>[Header]</i><br/>Pins, layout, timings"]:::comp
    end
    api["<span style='color:#fff'><b>LumaBoard server</b><br/><i>[Container]</i></span>"]:::ext
    main -- "lb_lights, lb_set,<br/>lb_screen_on" --> lb
    main -- "screen_rows, screen_message,<br/>screen_backlight" --> scr
    lb -- "HTTP JSON" --> api
    main -. "uses" .-> cfg
    scr -. "uses" .-> cfg
    classDef person fill:#08427b,stroke:#052e56,color:#fff
    classDef system fill:#1168bd,stroke:#0b4884,color:#fff
    classDef ext fill:#8a8a8a,stroke:#6b6b6b,color:#fff
    classDef cont fill:#438dd5,stroke:#2e6295,color:#fff
    classDef comp fill:#85bbf0,stroke:#5d82a8,color:#000
    classDef boundary fill:none,stroke:#888,stroke-dasharray:6 4
    class fwb boundary
```

## Choices

- **Through LumaBoard, not straight to Home Assistant.** No token on a device
  anyone can pick up, one list of allowed lights shared with LumaStrip, and
  changing which light a button switches needs no reflash.
- **Polling, not push.** A small GET every 4 seconds is enough for a light
  switch and keeps the firmware simple; Home Assistant's own state is the truth.
- **Show the press at once.** The lamps (cloud-connected ones especially, through their
  cloud) can take a second or two; the `...` pill shows the press was taken.
- **One loop, no tasks.** Everything runs in Arduino's `loop()`; a press waits
  for its POST (up to 15 s) and nothing else needs to happen meanwhile.

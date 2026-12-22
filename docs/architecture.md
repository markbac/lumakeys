# Architecture

The [C4 model](https://c4model.com/) from the outside in.

## Level 1: system context

```mermaid
C4Context
    title LumaKeys: system context
    Person(you, "You", "Press a button, glance at the screen")
    System(keys, "LumaKeys", "ESP32-S3 Reverse TFT Feather with three buttons")
    System(board, "LumaBoard", "Home server: which lights may be switched, night schedule")
    System_Ext(ha, "Home Assistant", "Light and switch entities")
    System_Ext(lamps, "Lights", "Smart bulbs, dimmers, lamps")
    Rel(you, keys, "Presses")
    Rel(keys, board, "JSON over HTTP", "LAN")
    Rel(board, ha, "States, light.turn_on/off", "REST + token")
    Rel(ha, lamps, "Cloud or local integration")
    UpdateLayoutConfig($c4ShapeInRow="3", $c4BoundaryInRow="1")
```

The Feather only talks to LumaBoard. Home Assistant's token stays on the
server, and LumaBoard switches only the lights in its own list.

## Level 2: containers

```mermaid
C4Container
    title LumaKeys: containers
    Person(you, "You")
    System_Boundary(home, "Home network") {
        Container(fw, "LumaKeys firmware", "C++, Arduino ESP32 3.3, Adafruit GFX", "Reads buttons, draws the rows, polls the lights")
        Container(api, "LumaBoard server", "Python, Docker", "/api/lights, /api/lights/set, /api/strip")
        ContainerDb(cfg, "LumaBoard config", "JSON file", "lights.entities (order = buttons), night schedule, HA token")
    }
    System_Ext(ha, "Home Assistant")
    Rel(you, fw, "Presses D0/D1/D2")
    Rel(fw, api, "GET lights every 4 s, POST on a press, GET schedule every 60 s", "HTTP JSON")
    Rel(api, cfg, "Reads")
    Rel(api, ha, "GET states, POST services")
    UpdateLayoutConfig($c4ShapeInRow="3", $c4BoundaryInRow="1")
```

## Level 3: firmware components

```mermaid
C4Component
    title LumaKeys firmware: components
    Container_Boundary(fw, "Firmware") {
        Component(main, "main.cpp", "Arduino loop", "Buttons and debounce, press handling, polling, backlight, Wi-Fi setup")
        Component(lb, "lumaboard.cpp", "HTTPClient + ArduinoJson", "GET /api/lights, POST /api/lights/set, GET /api/strip screen.on")
        Component(scr, "screen.cpp", "Adafruit ST7789 + GFX canvas", "Rows, pills, full-screen messages")
        Component(cfg, "config.h", "Header", "Pins, layout, timings")
    }
    Container_Ext(api, "LumaBoard server")
    Rel(main, lb, "lb_lights, lb_set, lb_screen_on")
    Rel(main, scr, "screen_rows, screen_message, screen_backlight")
    Rel(lb, api, "HTTP JSON")
    Rel(main, cfg, "uses")
    Rel(scr, cfg, "uses")
    UpdateLayoutConfig($c4ShapeInRow="3", $c4BoundaryInRow="1")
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

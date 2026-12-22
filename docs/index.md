# LumaKeys

Three buttons that switch lights, with a small screen showing whether each one
is on. It runs on an **Adafruit ESP32-S3 Reverse TFT Feather** and switches the
lights through a [LumaBoard](https://github.com/markbac/lumaboard) home server,
which talks to Home Assistant. The Feather holds no Home Assistant token.

```
+----------------------------------------+
|  Hall light               ( OFF )  |  <- D0
|----------------------------------------|
|  Reading lamp                 (  ON )  |  <- D1
|----------------------------------------|
|  Desk lamp                  ( OFF )  |  <- D2
+----------------------------------------+
```

## What the screen shows

Each row sits next to its button. The pill on the right shows:

| Pill | Meaning |
|---|---|
| **ON** (amber) | The light is on; its name is bright |
| **OFF** (grey) | The light is off |
| **...** (amber outline) | Pressed; waiting for the lamp to answer |
| **FAIL** (red outline) | The press didn't work (shown for 3 seconds) |
| **--** | LumaBoard or the lamp can't be reached |

```mermaid
stateDiagram-v2
    [*] --> Off
    Off --> Waiting: press
    On --> Waiting: press
    Waiting --> On: switched on
    Waiting --> Off: switched off
    Waiting --> Failed: error
    Failed --> On: after 3 s (real state)
    Failed --> Off: after 3 s (real state)
    On --> Off: switched elsewhere (seen within 4 s)
    Off --> On: switched elsewhere (seen within 4 s)
    On --> Unknown: can't reach
    Off --> Unknown: can't reach
    Unknown --> On: reached again
    Unknown --> Off: reached again
```

## Which lights

Buttons D0, D1 and D2 switch the first three lights in LumaBoard's
`lights.entities` list, in that order. Change the list (or its order) in
LumaBoard and the Feather follows within a few seconds; nothing is reflashed.
The same list drives the Lights page on
[LumaStrip](https://github.com/markbac/lumastrip).

## Screen at night

The backlight follows LumaBoard's night schedule (the same one as the wall
board and LumaStrip). At night a press still switches the light and lights the
screen dimly for 15 seconds.

```mermaid
flowchart TD
    A{"LumaBoard says<br/>screens on?"} -- yes --> D["Backlight 170/255"]
    A -- no --> B{"Pressed in the<br/>last 15 s?"}
    B -- yes --> W["Backlight 70/255"]
    B -- no --> O["Backlight off"]
```

## Where to start

- [Hardware](hardware.md): the board, its buttons and what connects to what.
- [Build, flash and Wi-Fi](setup.md): from a new Feather to working buttons.
- [Architecture](architecture.md): C4 diagrams of the whole system.
- [API](api.md): the LumaBoard calls it makes.
- [Code reference](https://markbac.github.io/lumakeys/reference/): Doxygen pages from the source comments.

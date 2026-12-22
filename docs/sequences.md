# Sequences

## Start-up

```mermaid
sequenceDiagram
    participant F as Firmware
    participant S as Screen
    participant W as Wi-Fi
    participant B as LumaBoard
    F->>S: power the TFT (GPIO7), start it, backlight on
    F->>F: D1 held? count 5 s, then forget Wi-Fi
    F->>W: WiFiManager autoConnect (setup page if none saved)
    W-->>F: connected
    F->>B: GET /api/lights
    B-->>F: up to six lights
    F->>S: rows for D0, D1, D2
    F->>B: GET /api/strip (screen.on only)
```

## A press

```mermaid
sequenceDiagram
    actor You
    participant F as Firmware
    participant S as Screen
    participant B as LumaBoard
    participant HA as Home Assistant
    participant L as Lamp
    You->>F: press D1 (debounced 30 ms)
    F->>S: backlight on (at night: dim, 15 s)
    F->>S: row 2: "..."
    F->>B: POST /api/lights/set {"entity":"light.reading_lamp","on":true}
    B->>B: trusted LAN client? entity in lights.entities?
    B->>HA: light.turn_on
    HA->>L: switch on
    HA-->>B: ok
    B-->>F: {"ok":true,"message":"On"}
    F->>S: row 2: ON
    Note over F: read again 1.5 s later
    F->>B: GET /api/lights
    B-->>F: reading lamp on
```

If the POST fails, the row shows `FAIL` for 3 seconds and then the real state
again.

## Polling

```mermaid
sequenceDiagram
    participant F as Firmware
    participant B as LumaBoard
    participant HA as Home Assistant
    loop every 4 s (10 s while LumaBoard can't be reached)
        F->>B: GET /api/lights
        B->>HA: GET /api/states/<entity> for each light
        B-->>F: names, on/off, ok
        F->>F: redraw only if something changed
    end
    loop every 60 s
        F->>B: GET /api/strip
        B-->>F: screen.on (night schedule)
    end
```

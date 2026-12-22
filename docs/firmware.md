# Firmware

## Files

```
include/
  config.h              pins, layout, timings
  local_config.h        your LumaBoard address (gitignored; copy the .example)
src/
  main.cpp              buttons, presses, polling, backlight, Wi-Fi setup
  lumaboard.h / .cpp    the three LumaBoard calls
  screen.h / .cpp       drawing: rows, pills, messages
```

## The loop

```mermaid
flowchart TD
    L(["loop(), every 5 ms"]) --> K{"Button pressed?<br/>(30 ms debounce)"}
    K -- yes --> P["press(): '...', POST /api/lights/set,<br/>ON/OFF or FAIL, poll again in 1.5 s"]
    K -- no --> T{"Time to poll?<br/>(4 s, 10 s after a failure)"}
    P --> T
    T -- yes --> G["GET /api/lights, redraw if changed"]
    T -- no --> S{"Time for the<br/>schedule? (60 s)"}
    G --> S
    S -- yes --> SC["GET /api/strip screen.on"]
    S -- no --> D["Redraw if a FAIL has expired,<br/>set the backlight"]
    SC --> D
    D --> L
```

## Buttons

D0 is pulled up and reads low when pressed (it is also BOOT); D1 and D2 are
pulled down and read high. `key_pressed()` reports a button once, when it has
been steadily down for 30 ms. Holding a button does nothing more.

## Drawing

Each redraw paints a 240 × 135 `GFXcanvas16` (64 KB) and sends it to the
ST7789 in one go, so a row never flickers. `screen_rows()` compares the new
rows with what is on screen and skips the redraw when nothing changed, so the
SPI bus is idle almost all the time. Names that don't fit before the pill are
cut with dots.

## Failure handling

| What happens | What you see |
|---|---|
| No saved Wi-Fi | "Wi-Fi setup" with the setup network's name |
| LumaBoard not reachable at start | "Can't reach LumaBoard" with the address; retries every 10 s |
| LumaBoard lost later | Names stay, pills show `--`; a press tries a fresh read first |
| A lamp unavailable in Home Assistant | That row shows `--` |
| A press fails | `FAIL` for 3 seconds, then the real state |
| No lights set up in LumaBoard | "No lights yet" and how to add them |
| Fewer than three lights listed | The extra buttons do nothing; their rows are empty |

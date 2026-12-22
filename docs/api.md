# The API LumaKeys uses

Three LumaBoard endpoints, all JSON over HTTP on the home network.

| Endpoint | Method | When | Auth |
|---|---|---|---|
| [`/api/lights`](#get-apilights) | GET | Every 4 s, and 1.5 s after a press | none |
| [`/api/lights/set`](#post-apilightsset) | POST | On a press | trusted LAN |
| [`/api/strip`](#get-apistrip) | GET | Every 60 s (only `screen.on` is read) | none |

"Trusted LAN" is LumaBoard's own check for clients allowed to change things;
others get `403`.

## GET /api/lights

```json
{"configured": true, "lights": [
  {"id": "light.hall", "name": "Hall light", "on": false, "ok": true},
  {"id": "light.reading_lamp", "name": "Reading lamp", "on": true, "ok": true},
  {"id": "light.desk_lamp", "name": "Desk lamp", "on": false, "ok": true}
]}
```

| Field | Meaning |
|---|---|
| `configured` | `false` unless LumaBoard's `lights.enabled` is on and at least one entity is listed |
| `lights[]` | Up to 6, in LumaBoard's order. The first three are D0, D1, D2 |
| `lights[].id` | Home Assistant entity, sent back when switching |
| `lights[].name` | The label set in LumaBoard (or Home Assistant's friendly name) |
| `lights[].on` | Switched on |
| `lights[].ok` | `false` if Home Assistant couldn't read it (shown as `--`) |

## POST /api/lights/set

Body:

```json
{"entity": "light.reading_lamp", "on": true}
```

Reply `{"ok": true, "message": "On"}` (or `"Off"`), or `{"ok": false,
"message": "<reason>"}`. Only entities in LumaBoard's `lights.entities` can be
switched; anything else gets `400`. LumaBoard waits for Home Assistant, so the
Feather allows 15 seconds.

## GET /api/strip

LumaStrip's weather reply; LumaKeys reads only `screen.on` (with an
ArduinoJson filter, so the rest is skipped): `true` when LumaBoard's night
schedule says screens should be lit. See
[LumaStrip's API page](https://markbac.github.io/lumastrip/api/) for the rest.

## Trying it

```powershell
curl.exe -s http://lumaboard.local:8101/api/lights
```

```powershell
curl.exe -s -X POST -H "Content-Type: application/json" -d '{\"entity\":\"light.reading_lamp\",\"on\":true}' http://lumaboard.local:8101/api/lights/set
```

/**
 * @file lumaboard.cpp
 * @brief HTTP calls to LumaBoard (see lumaboard.h and docs/api.md).
 */
#include "lumaboard.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>

static String server;  ///< LumaBoard address, no trailing slash.

void lb_set_server(const String &s) { server = s; }

/** @brief Copy a JSON string into a fixed buffer, cutting it if too long. */
static void copy(char *dst, size_t n, JsonVariantConst v) { strlcpy(dst, v | "", n); }

/**
 * @brief GET a LumaBoard path and parse it.
 * @param path   Path on LumaBoard, e.g. "/api/lights".
 * @param doc    Filled with the reply.
 * @param filter Only these keys are kept (keeps memory small); nullptr for all.
 * @return true on HTTP 200 with valid JSON.
 */
static bool get_json(const char *path, JsonDocument &doc, JsonDocument *filter = nullptr) {
  HTTPClient http;
  http.setTimeout(8000);
  if (!http.begin(server + path)) return false;
  int code = http.GET();
  bool ok = false;
  if (code == 200) {
    DeserializationError e = filter ? deserializeJson(doc, http.getStream(), DeserializationOption::Filter(*filter))
                                    : deserializeJson(doc, http.getStream());
    ok = !e;
  } else {
    Serial.printf("GET %s: %d\n", path, code);
  }
  http.end();
  return ok;
}

bool lb_lights(Lights &out) {
  out = Lights{};
  JsonDocument doc;
  if (!get_json("/api/lights", doc)) return false;
  out.reached = true;
  out.configured = doc["configured"] | false;
  for (JsonObjectConst x : doc["lights"].as<JsonArrayConst>()) {
    if (out.n >= MAX_LIGHTS) break;
    Light &l = out.light[out.n++];
    copy(l.id, sizeof l.id, x["id"]);
    copy(l.name, sizeof l.name, x["name"]);
    l.on = x["on"] | false;
    l.ok = x["ok"] | false;
  }
  return true;
}

bool lb_set(const char *entity, bool on, String &msg) {
  HTTPClient http;
  http.setTimeout(15000);  // LumaBoard waits for Home Assistant, which waits for the lamp
  if (!http.begin(server + "/api/lights/set")) {
    msg = "Bad address";
    return false;
  }
  http.addHeader("Content-Type", "application/json");
  JsonDocument body;
  body["entity"] = entity;
  body["on"] = on;
  String text;
  serializeJson(body, text);
  int code = http.POST(text);
  bool ok = false;
  if (code > 0) {
    JsonDocument reply;
    if (!deserializeJson(reply, http.getString())) {
      ok = code == 200 && (reply["ok"] | false);
      msg = (const char *)(reply["message"] | reply["error"] | "");
    }
    if (msg.isEmpty()) msg = "HTTP " + String(code);
  } else {
    msg = "Couldn't reach LumaBoard";
  }
  http.end();
  Serial.printf("set %s %s: %s\n", entity, on ? "on" : "off", msg.c_str());
  return ok;
}

bool lb_screen_on(bool &on) {
  JsonDocument filter;
  filter["screen"]["on"] = true;
  JsonDocument doc;
  if (!get_json("/api/strip", doc, &filter)) return false;
  on = doc["screen"]["on"] | true;
  return true;
}

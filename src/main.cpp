/**
 * @file main.cpp
 * @brief LumaKeys: three buttons that switch lights through LumaBoard, with a screen showing their state.
 *
 * Each of the Feather's buttons D0, D1 and D2 switches one light: the first
 * three in LumaBoard's `lights.entities` list, in order. The screen shows one
 * row per button with the light's name and whether it is on.
 *
 * - A press flips the light at once on screen ("..." while waiting), sends
 *   POST /api/lights/set, then reads the real state back.
 * - The lights are read every few seconds, so switching them anywhere else
 *   shows here too.
 * - The backlight follows LumaBoard's night schedule; at night a press also
 *   lights the screen for a few seconds.
 *
 * Wi-Fi and the LumaBoard address are set on a setup page from a phone
 * (WiFiManager). Hold D1 while starting to forget them.
 */
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiManager.h>

#include "config.h"
#include "lumaboard.h"
#include "screen.h"

static Preferences prefs;
static String server;                ///< LumaBoard address.
static Lights lights;                ///< Last reply of /api/lights.
static bool have_lights = false;     ///< @c lights holds a reply.
static RowState override_state[KEY_COUNT];  ///< Shown instead of the real state while set...
static uint32_t override_until[KEY_COUNT];  ///< ...until this time (ms).
static uint32_t next_poll_ms = 0, next_schedule_ms = 0, wake_until_ms = 0;
static bool screen_on = true;        ///< LumaBoard's schedule says screens should be lit.

// ------------------------------------------------------------------ buttons

/// Debounce state of one button.
struct Key {
  bool down;           ///< Settled state.
  bool raw;            ///< Last reading.
  uint32_t changed_ms; ///< When @c raw last changed.
};
static Key keys[KEY_COUNT];

/** @brief true while button @p i is held. */
static bool key_raw(int i) { return digitalRead(KEY_PIN[i]) == (KEY_ACTIVE_HIGH[i] ? HIGH : LOW); }

/** @brief Read the buttons. @return The button just pressed, or -1. */
static int key_pressed() {
  uint32_t now = millis();
  for (int i = 0; i < KEY_COUNT; i++) {
    bool r = key_raw(i);
    if (r != keys[i].raw) {
      keys[i].raw = r;
      keys[i].changed_ms = now;
    } else if (r != keys[i].down && now - keys[i].changed_ms >= DEBOUNCE_MS) {
      keys[i].down = r;
      if (r) return i;
    }
  }
  return -1;
}

// ------------------------------------------------------------------ screen

/** @brief The rows to show: each button's light, with any pending/failed state on top. */
static void draw() {
  if (!have_lights) return;
  if (!lights.configured) {
    screen_message("No lights yet", "Add lights in LumaBoard's\nsettings (Lights), in the\norder of the buttons.");
    return;
  }
  Row rows[KEY_COUNT] = {};
  uint32_t now = millis();
  for (int r = 0; r < KEY_COUNT; r++) {
    int k = KEY_FOR_ROW[r];
    if (k >= lights.n) continue;
    const Light &l = lights.light[k];
    strlcpy(rows[r].name, l.name, sizeof rows[r].name);
    if ((int32_t)(override_until[k] - now) > 0) rows[r].state = override_state[k];
    else if (!lights.reached || !l.ok) rows[r].state = ROW_UNKNOWN;
    else rows[r].state = l.on ? ROW_ON : ROW_OFF;
  }
  screen_rows(rows, KEY_COUNT);
}

/** @brief Backlight: on by LumaBoard's schedule, or for a while after a press. */
static void backlight() {
  static int last = -1;
  int level = screen_on ? BRIGHT_DAY : (int32_t)(wake_until_ms - millis()) > 0 ? BRIGHT_WAKE : 0;
  if (level != last) screen_backlight(level);
  last = level;
}

// ------------------------------------------------------------------ LumaBoard

/** @brief Read the lights now and redraw. */
static void poll() {
  Lights l;
  if (lb_lights(l)) {
    lights = l;
    have_lights = true;
    next_poll_ms = millis() + POLL_MS;
  } else {
    if (!have_lights) {
      String text = "Trying " + server + "\nCheck LumaBoard is running.\nHold D1 while starting to\nchange the address.";
      screen_message("Can't reach LumaBoard", text.c_str());
    } else {
      lights.reached = false;  // keep the names, show the states as unknown
    }
    next_poll_ms = millis() + POLL_FAIL_MS;
  }
  draw();
}

/** @brief Switch the light of button @p k. */
static void press(int k) {
  wake_until_ms = millis() + WAKE_MS;
  backlight();
  if (!have_lights || !lights.reached) {
    poll();
    if (!have_lights || !lights.reached) return;
  }
  if (k >= lights.n) return;  // no light for this button
  Light &l = lights.light[k];
  bool want = !l.on;
  override_state[k] = ROW_WAIT;
  override_until[k] = millis() + 20000;
  draw();
  String msg;
  if (lb_set(l.id, want, msg)) {
    l.on = want;  // show the new state until LumaBoard reads it back
    l.ok = true;
    override_until[k] = millis();
  } else {
    override_state[k] = ROW_FAILED;
    override_until[k] = millis() + 3000;
  }
  draw();
  next_poll_ms = millis() + AFTER_PRESS_MS;
}

// ------------------------------------------------------------------ Wi-Fi

/** @brief Connect to Wi-Fi, or open the setup page if none is saved (or D1 was held). */
static void setup_wifi(bool forget) {
  WiFiManager wm;
  if (forget) {
    wm.resetSettings();
    screen_message("Wi-Fi forgotten", "Let go of D1.");
    while (key_raw(1)) delay(10);
  }
  WiFiManagerParameter p_server("server", "LumaBoard address", server.c_str(), 80);
  wm.addParameter(&p_server);
  wm.setAPCallback([](WiFiManager *) {
    screen_message("Wi-Fi setup", "On your phone join the Wi-Fi\n\"" SETUP_AP "\", choose your\nnetwork and LumaBoard address.");
  });
  wm.setSaveParamsCallback([&]() {
    server = p_server.getValue();
    server.trim();
    while (server.endsWith("/")) server.remove(server.length() - 1);
    prefs.putString("server", server);
  });
  // Restart after new details are saved: the setup page doesn't always hand
  // control back cleanly.
  static bool saved = false;
  wm.setSaveConfigCallback([]() { saved = true; });
  wm.setBreakAfterConfig(true);
  wm.setConnectTimeout(30);
  screen_message("Connecting", "Joining Wi-Fi...");
  bool ok = wm.autoConnect(SETUP_AP);
  if (saved || !ok) {
    screen_message(saved ? "Saved" : "Wi-Fi failed", "Restarting...");
    delay(1500);
    ESP.restart();
  }
  server = prefs.getString("server", DEFAULT_SERVER);
}

// ------------------------------------------------------------------ Arduino

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < KEY_COUNT; i++) pinMode(KEY_PIN[i], KEY_ACTIVE_HIGH[i] ? INPUT_PULLDOWN : INPUT_PULLUP);
  screen_begin();
  prefs.begin("lumakeys", false);
  server = prefs.getString("server", DEFAULT_SERVER);

  // Hold D1 while starting to forget Wi-Fi and change the address.
  bool forget = false;
  if (key_raw(1)) {
    screen_message("Keep holding D1", "to forget Wi-Fi and set up again.");
    uint32_t t = millis();
    while (key_raw(1) && millis() - t < RESET_HOLD_MS) delay(10);
    forget = key_raw(1);
  }
  setup_wifi(forget);
  WiFi.setSleep(false);  // answer presses quickly
  lb_set_server(server);
  for (int i = 0; i < KEY_COUNT; i++) keys[i].down = keys[i].raw = key_raw(i);
  screen_message("LumaKeys", ("Reading lights from\n" + server).c_str());
  poll();
}

void loop() {
  int k = key_pressed();
  if (k >= 0) press(k);

  uint32_t now = millis();
  if ((int32_t)(now - next_poll_ms) >= 0) poll();
  if ((int32_t)(now - next_schedule_ms) >= 0) {
    next_schedule_ms = now + SCHEDULE_MS;
    lb_screen_on(screen_on);
  }
  // Clear a "FAIL" once its time is up.
  static uint32_t next_draw_ms = 0;
  if ((int32_t)(now - next_draw_ms) >= 0) {
    next_draw_ms = now + 250;
    draw();
  }
  backlight();
  delay(5);
}

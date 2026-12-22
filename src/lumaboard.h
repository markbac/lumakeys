/**
 * @file lumaboard.h
 * @brief The LumaBoard calls LumaKeys makes: read the lights, switch one, read the screen schedule.
 *
 * See docs/api.md. LumaBoard decides which lights may be switched (its
 * `lights.entities` list); the Feather holds no Home Assistant token.
 */
#pragma once
#include <Arduino.h>

#define MAX_LIGHTS 6  ///< LumaBoard sends at most six.

/// One light as LumaBoard reports it.
struct Light {
  char id[48];    ///< Home Assistant entity, e.g. "light.reading_lamp".
  char name[32];  ///< Label to show.
  bool on;        ///< Switched on.
  bool ok;        ///< false if Home Assistant couldn't read it.
};

/// Reply of GET /api/lights.
struct Lights {
  bool reached;     ///< LumaBoard answered.
  bool configured;  ///< LumaBoard has lights set up.
  int n;            ///< Lights in @c light.
  Light light[MAX_LIGHTS];
};

/** @brief Set the LumaBoard address, e.g. "http://192.168.1.20:8101". */
void lb_set_server(const String &server);

/** @brief GET /api/lights into @p out. @return true if LumaBoard answered. */
bool lb_lights(Lights &out);

/**
 * @brief POST /api/lights/set to switch one light.
 * @param entity Home Assistant entity from Light::id.
 * @param on     true to switch on.
 * @param msg    LumaBoard's message ("On", "Off" or the reason it failed).
 * @return true if it worked.
 */
bool lb_set(const char *entity, bool on, String &msg);

/**
 * @brief GET /api/strip and read `screen.on` (LumaBoard's night schedule).
 * @param on Set to the schedule's answer when LumaBoard answers.
 * @return true if LumaBoard answered.
 */
bool lb_screen_on(bool &on);

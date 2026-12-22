/**
 * @file config.h
 * @brief Pins, layout and timings for the ESP32-S3 Reverse TFT Feather.
 */
#pragma once

#if __has_include("local_config.h")
#include "local_config.h"
#endif
#ifndef DEFAULT_SERVER
#define DEFAULT_SERVER "http://lumaboard.local:8101"  ///< Used until set on the Wi-Fi setup page.
#endif

/// Wi-Fi network the Feather makes for setting it up from a phone.
#define SETUP_AP "LumaKeys-setup"

/// @name Buttons
/// D0 is pulled up and reads LOW when pressed (it is also BOOT); D1 and D2 are
/// pulled down and read HIGH when pressed.
/// @{
#define KEY_COUNT 3
static const int KEY_PIN[KEY_COUNT] = {0, 1, 2};               ///< D0, D1, D2.
static const bool KEY_ACTIVE_HIGH[KEY_COUNT] = {false, true, true};
/// @}

/// @name Screen
/// @{
#define SCREEN_W 240
#define SCREEN_H 135
#define SCREEN_ROTATION 3  ///< Landscape with the buttons on the right. Use 1 to turn it round.
/// Which button sits beside each row, top to bottom. Row @c i shows the light
/// button @c KEY_FOR_ROW[i] switches.
static const int KEY_FOR_ROW[KEY_COUNT] = {0, 1, 2};
#define BRIGHT_DAY 170    ///< Backlight PWM (0-255) when LumaBoard says screens are on.
#define BRIGHT_WAKE 70    ///< Backlight after a press while screens are off (night).
#define WAKE_MS 15000     ///< How long a press lights the screen at night.
/// @}

/// @name Timings
/// @{
#define POLL_MS 4000          ///< Read the lights this often.
#define POLL_FAIL_MS 10000    ///< ... or this often while LumaBoard can't be reached.
#define AFTER_PRESS_MS 1500   ///< Read again this soon after a press (lamps report back slowly).
#define SCHEDULE_MS 60000     ///< Read LumaBoard's screen schedule this often.
#define DEBOUNCE_MS 30
#define RESET_HOLD_MS 5000    ///< Hold D1 this long while starting to forget Wi-Fi.
/// @}

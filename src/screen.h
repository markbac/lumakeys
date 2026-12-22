/**
 * @file screen.h
 * @brief The 240x135 TFT: one row per button showing its light's name and state.
 */
#pragma once
#include "lumaboard.h"

/// What a row's state pill shows.
enum RowState : uint8_t {
  ROW_OFF,      ///< Light off.
  ROW_ON,       ///< Light on.
  ROW_WAIT,     ///< Pressed; waiting for the lamp.
  ROW_UNKNOWN,  ///< Not known (LumaBoard or the lamp can't be reached).
  ROW_FAILED,   ///< The last press didn't work.
};

/// One row of the screen.
struct Row {
  char name[32];   ///< Light's label ("" for an empty row).
  RowState state;  ///< What the pill shows.
};

/** @brief Power the TFT and start it. */
void screen_begin();

/** @brief Set the backlight (0 off to 255 full). */
void screen_backlight(uint8_t level);

/** @brief A full-screen message (setup and errors), lines split by '\\n'. */
void screen_message(const char *title, const char *text);

/** @brief Draw the rows (top to bottom, next to their buttons). Only redraws when something changed. */
void screen_rows(const Row rows[], int n);

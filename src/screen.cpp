/**
 * @file screen.cpp
 * @brief Drawing on the Reverse TFT's ST7789 (see screen.h).
 *
 * Everything is drawn into an off-screen 240x135 canvas first and then sent in
 * one go, so a row never flickers while it changes.
 */
#include "screen.h"

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <SPI.h>

#include "config.h"

static Adafruit_ST7789 tft(TFT_CS, TFT_DC, TFT_RST);
static GFXcanvas16 *canvas;  ///< Off-screen picture.
static Row shown[KEY_COUNT]; ///< What is on screen now, to skip needless redraws.
static int shown_n = -1;

/** @brief RGB to the panel's 16-bit colour. */
static constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

static constexpr uint16_t C_BG = rgb(8, 12, 16);
static constexpr uint16_t C_LINE = rgb(32, 40, 48);
static constexpr uint16_t C_TEXT = rgb(235, 238, 240);
static constexpr uint16_t C_DIM = rgb(120, 130, 140);
static constexpr uint16_t C_ON = rgb(255, 196, 64);
static constexpr uint16_t C_ON_TEXT = rgb(40, 28, 0);
static constexpr uint16_t C_OFF = rgb(44, 52, 60);
static constexpr uint16_t C_BAD = rgb(230, 90, 70);

void screen_begin() {
  pinMode(TFT_I2C_POWER, OUTPUT);  // the TFT is powered through this pin
  digitalWrite(TFT_I2C_POWER, HIGH);
  delay(10);
  tft.init(SCREEN_H, SCREEN_W);
  tft.setRotation(SCREEN_ROTATION);
  tft.fillScreen(C_BG);
  canvas = new GFXcanvas16(SCREEN_W, SCREEN_H);
  ledcAttach(TFT_BACKLITE, 5000, 8);
  screen_backlight(BRIGHT_DAY);
}

void screen_backlight(uint8_t level) { ledcWrite(TFT_BACKLITE, level); }

/** @brief Width in pixels of @p s in the canvas's current font. */
static int text_w(const char *s) {
  int16_t x, y;
  uint16_t w, h;
  canvas->getTextBounds(s, 0, 0, &x, &y, &w, &h);
  return w;
}

/** @brief Send the canvas to the panel. */
static void show() { tft.drawRGBBitmap(0, 0, canvas->getBuffer(), SCREEN_W, SCREEN_H); }

void screen_message(const char *title, const char *text) {
  canvas->fillScreen(C_BG);
  canvas->setTextColor(C_TEXT);
  canvas->setFont(&FreeSansBold9pt7b);
  canvas->setCursor(8, 22);
  canvas->print(title);
  canvas->setFont(&FreeSans9pt7b);
  canvas->setTextColor(C_DIM);
  int y = 50;
  String rest = text;
  while (rest.length() && y < SCREEN_H) {
    int nl = rest.indexOf('\n');
    String line = nl < 0 ? rest : rest.substring(0, nl);
    rest = nl < 0 ? "" : rest.substring(nl + 1);
    canvas->setCursor(8, y);
    canvas->print(line);
    y += 22;
  }
  show();
  shown_n = -1;  // the rows need drawing again afterwards
}

/** @brief Draw one row: the light's name, and a pill on the right (next to its button). */
static void draw_row(int i, const Row &r) {
  const int h = SCREEN_H / KEY_COUNT, y = i * h;
  const int pw = 66, ph = 30, px = SCREEN_W - pw - 6, py = y + (h - ph) / 2;
  if (i) canvas->drawFastHLine(6, y, SCREEN_W - 12, C_LINE);
  if (!r.name[0]) return;

  // Name, cut to fit before the pill.
  canvas->setFont(&FreeSans12pt7b);
  char name[32];
  strlcpy(name, r.name, sizeof name);
  for (int len = strlen(name); len > 1 && text_w(name) > px - 14; len--) {
    name[len - 1] = '.';
    name[len] = '\0';
  }
  canvas->setTextColor(r.state == ROW_ON ? C_TEXT : C_DIM);
  canvas->setCursor(8, y + h / 2 + 8);
  canvas->print(name);

  // Pill.
  const char *label = "OFF";
  uint16_t fill = C_OFF, edge = C_OFF, ink = C_DIM;
  switch (r.state) {
    case ROW_ON: label = "ON"; fill = edge = C_ON; ink = C_ON_TEXT; break;
    case ROW_OFF: break;
    case ROW_WAIT: label = "..."; fill = C_BG; edge = C_ON; ink = C_ON; break;
    case ROW_UNKNOWN: label = "--"; fill = C_BG; edge = C_LINE; break;
    case ROW_FAILED: label = "FAIL"; fill = C_BG; edge = ink = C_BAD; break;
  }
  canvas->fillRoundRect(px, py, pw, ph, ph / 2, fill);
  canvas->drawRoundRect(px, py, pw, ph, ph / 2, edge);
  canvas->setFont(&FreeSansBold9pt7b);
  canvas->setTextColor(ink);
  canvas->setCursor(px + (pw - text_w(label)) / 2 - 1, py + ph / 2 + 6);
  canvas->print(label);
}

void screen_rows(const Row rows[], int n) {
  if (n == shown_n && !memcmp(rows, shown, sizeof(Row) * n)) return;
  canvas->fillScreen(C_BG);
  for (int i = 0; i < n; i++) draw_row(i, rows[i]);
  show();
  memcpy(shown, rows, sizeof(Row) * n);
  shown_n = n;
}

#pragma once
#include "Screen.h"
#include <math.h>

// Pitch gauge. The robot pitches around the wheel axle (left-right across the screen),
// so the indicator is a horizontal line, parallel to the axle, that moves up and down.
//   0 (upright)        : line on the centre reference
//   leaning            : band between centre and line fills green (positive = line moves down)
//   |value| >= warnDeg : band turns red ("falling")
class GaugeScreen : public Screen {
public:
  GaugeScreen(const char *name, const char *label, float warnDeg = 30.0f, float levelDeg = 1.0f)
    : name_(name), label_(label), warnDeg_(warnDeg), levelDeg_(levelDeg), canvas_(&M5.Display) {}

  const char *name() const override { return name_; }

  // The sketch pushes the latest value in; the screen only draws it.
  void setValue(float degrees) { value_ = degrees; }

  void setInputs(float gyroRate, float gyroAngle, float accelG, float accelAngle) {
    gyroRate_ = gyroRate;
    gyroAngle_ = gyroAngle;
    accelG_ = accelG;
    accelAngle_ = accelAngle;
    hasInputs = true;
  }

  void begin() override {
    canvas_.setColorDepth(8);                          // 320 x 208 x 1 byte = 66 KB
    canvas_.createSprite(SCREEN_W, CONTENT_H);
  }

  void enter() override { lastDraw_ = 0; }             // draw on the next refresh

  void refresh(const IMUSample &, uint32_t now) override {
    if (now - lastDraw_ < DRAW_MS) return;
    lastDraw_ = now;
    draw();
    canvas_.pushSprite(0, CONTENT_Y);
  }

protected:
  static constexpr uint32_t DRAW_MS  = 66;            // ~15 fps. Each full push holds the CPU ~20 ms
  static constexpr float    FULL_DEG = 90.0f;         // the line reaches the edge at ±90°
  static constexpr int      CY       = CONTENT_H / 2; // centre reference, inside the sprite
  static constexpr int      HALF     = CY - 4;        // pixels from centre to edge
  static constexpr int      BOX_W    = 132;
  static constexpr int      BOX_H    = 54;
  static constexpr int      BOX_Y    = CONTENT_H - 58;

  const char *name_, *label_;
  float    warnDeg_, levelDeg_;
  float    value_ = 0;
  float gyroRate_ = 0, gyroAngle_ = 0, accelG_ = 0, accelAngle_ = 0;
  bool hasInputs = false;
  uint32_t lastDraw_ = 0;
  M5Canvas canvas_;

  // Degrees -> row in the sprite. Positive moves down.
  int degToY(float deg) const {
    float d = constrain(deg, -FULL_DEG, FULL_DEG);
    return CY + (int)(d / FULL_DEG * HALF);
  }

  void draw() {
    canvas_.fillSprite(TFT_BLACK);
    float mag = fabsf(value_);
    uint16_t color = (mag >= warnDeg_) ? TFT_RED : (mag >= levelDeg_) ? TFT_GREEN : TFT_WHITE;
    int lineY = degToY(value_);

    // Band between the centre reference and the line
    if (mag >= levelDeg_) {
      int top = (lineY < CY) ? lineY : CY;
      int h   = (lineY < CY) ? CY - lineY : lineY - CY;
      canvas_.fillRect(0, top, SCREEN_W, h, color);
    }

    // Dashed marks where red starts, above and below
    int wUp = degToY(-warnDeg_), wDown = degToY(warnDeg_);
    for (int x = 0; x < SCREEN_W; x += 12) {
      canvas_.drawFastHLine(x, wUp,   6, TFT_MAROON);
      canvas_.drawFastHLine(x, wDown, 6, TFT_MAROON);
    }

    // Centre reference, then the moving line (3 px thick, parallel to the axle)
    canvas_.drawFastHLine(0, CY, SCREEN_W, TFT_DARKGREY);
    canvas_.fillRect(0, lineY - 1, SCREEN_W, 3, TFT_WHITE);

    // Readout in the bottom-left corner, on a black box
    canvas_.fillRect(4, BOX_Y, BOX_W, BOX_H, TFT_BLACK);
    canvas_.setFont(&fonts::Font0);
    canvas_.setTextDatum(middle_center);
    canvas_.setTextSize(4);
    canvas_.setTextColor(color);
    char buf[12];
    snprintf(buf, sizeof(buf), "%+.1f", value_);
    canvas_.drawString(buf, 70, CONTENT_H - 40);
    canvas_.setTextSize(1);
    canvas_.setTextColor(TFT_DARKGREY);
    canvas_.drawString(label_, 70, CONTENT_H - 14);

    if (hasInputs) {
      int bx = SCREEN_W - 4 - BOX_W;
      canvas_.fillRect(bx, BOX_Y, BOX_W, BOX_H, TFT_BLACK);
      canvas_.drawFastHLine(bx + 4, BOX_Y + BOX_H / 2, BOX_W - 8, TFT_DARKGREY);
      char raw[16];
      snprintf(raw, sizeof(raw), "%+.0f d/s", gyroRate_);
      drawInputRow(bx, BOX_Y,             "gyro", raw, gyroAngle_);
      snprintf(raw, sizeof(raw), "%+.2f g", accelG_);
      drawInputRow(bx, BOX_Y + BOX_H / 2, "acc",  raw, accelAngle_);
    }
  }

  void drawInputRow(int x, int y, const char *label, const char *raw, float angle) {
    const int rowH = BOX_H / 2;
    canvas_.setFont(&fonts::Font0);
    canvas_.setTextSize(1);
    canvas_.setTextDatum(top_left);
    canvas_.setTextColor(TFT_DARKGREY);
    canvas_.drawString(label, x + 6, y + 4);
    canvas_.setTextColor(TFT_LIGHTGREY);
    canvas_.drawString(raw, x + 6, y + 15);
    char buf[12];
    snprintf(buf, sizeof(buf), "%+.1f", angle);
    canvas_.setTextSize(2);
    canvas_.setTextDatum(middle_right);
    canvas_.setTextColor(TFT_WHITE);
    canvas_.drawString(buf, x + BOX_W - 6, y + rowH / 2);
  }

};

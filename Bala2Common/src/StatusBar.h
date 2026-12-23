#pragma once
#include "Screen.h"

class StatusBar {
  public:
    void setTitle(const char *title, uint16_t color) {
      M5.Display.fillRect(0, 0, SCREEN_W, HEADER_H, TFT_BLACK);
      useDefaultFont(2);
      M5.Display.setTextDatum(top_left);
      M5.Display.setTextColor(color, TFT_BLACK);
      M5.Display.drawString(title, 6, 6);
      drawBattery();
    }

    void refresh(uint32_t now) {
      if (now - lastRefresh >= REFRESH_MS) {
        lastRefresh = now;
        drawBattery();
      }
    }

  private:
    static constexpr uint32_t REFRESH_MS  = 5000;
    static constexpr int      HEADER_H            = 28;
    uint32_t                  lastRefresh         = 0;

    void drawBattery() {
      int level = M5.Power.getBatteryLevel();
      bool charging = (M5.Power.isCharging() == m5::Power_Class::is_charging);
      char buf[12];

      if (level < 0) {
        snprintf(buf, sizeof(buf), " ---");
      } else {
        snprintf(buf, sizeof(buf), "%3d%%%s", level, charging ? "+" : " ");
      }

      useDefaultFont(1.6);
      M5.Display.setTextDatum(top_right);
      M5.Display.setTextColor((level >= 0 && level <= 25) ? TFT_RED : TFT_WHITE, TFT_BLACK);
      M5.Display.drawString(buf, SCREEN_W - 4, 6);
    }
};

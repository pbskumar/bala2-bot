#pragma once
#include "Screen.h"

class HomeScreen : public Screen {
  public:
    const char* name() const override { return "Home"; }

    void enter() override {
      M5.Display.setFont(&fonts::FreeSansBold18pt7b);
      M5.Display.setTextSize(2);
      M5.Display.setTextDatum(middle_center);
      M5.Display.setTextColor(TFT_GREEN, TFT_BLACK);
      M5.Display.drawString("BALA2", SCREEN_W / 2, CONTENT_Y + CONTENT_H / 2 - 20);

      useDefaultFont(1);
      M5.Display.setTextColor(TFT_PURPLE, TFT_BLACK);
      M5.Display.drawString("Ready!", SCREEN_W / 2, CONTENT_Y + CONTENT_H / 2 + 20);

      M5.Display.setTextDatum(bottom_center);
      M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
      M5.Display.drawString("Home", 65, SCREEN_H - 4);
      M5.Display.drawString("Table", 160, SCREEN_H - 4);
      M5.Display.drawString("Chart", 255, SCREEN_H - 4);
    }

    void refresh(const IMUSample &, uint32_t) override { }
};

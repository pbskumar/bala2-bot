#pragma once
#include <M5Unified.h>

// Screen Layout
constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 240;
constexpr int CONTENT_Y = 44;
constexpr int CONTENT_H = SCREEN_H - CONTENT_Y;

static const uint16_t AXIS_COLOR[3] = { TFT_RED, TFT_GREEN, TFT_CYAN };

struct IMUSample {
  float     acc[3]  = { 0, 0, 0 };
  float     gyro[3] = { 0, 0, 0 };
  uint32_t  seq     = 0;
};

inline void useDefaultFont(float size) {
  M5.Display.setFont(&fonts::Font0);
  M5.Display.setTextSize(size);
}

inline void clearContent() {
  M5.Display.fillRect(0, CONTENT_Y, SCREEN_W, CONTENT_H, TFT_BLACK);
}

class Screen {
  public:
    // const after the method ensures that the method is read only 
    // and does not mutate the object
    virtual const char *name() const = 0;
    virtual void begin() { }
    virtual void enter() = 0;
    virtual void refresh(const IMUSample &s, uint32_t now) = 0;
    virtual ~Screen() { }
};

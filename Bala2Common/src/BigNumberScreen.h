#pragma once
#include "Screen.h"

class BigNumberScreen : public Screen {
  public:
    uint32_t periodMs = 200;

    BigNumberScreen(const char* name, const char * label, const char *fmt = "%.1f") 
        : name_(name), label_(label), fmt_(fmt), num_(&M5.Display) { }

    const char* name() const override { return name_; }

    void begin() override {
        num_.setColorDepth(8);
        num_.createSprite(SCREEN_W, NUM_H);
    }

    void enter() override {
        clearContent();
        useDefaultFont(1.5f);
        M5.Display.setTextDatum(top_center);
        M5.Display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
        M5.Display.drawString(label_, SCREEN_W / 2, CONTENT_Y + 24);
        lastText_[0] = '\0'; 
    }

    void setValue(float v)      { value_ = v; }
    void setColor(uint16_t c)   { color_ = c; }

    void refresh(const IMUSample &, uint32_t now) override {
        if (now - lastMs_ < periodMs) return;
        lastMs_ = now;

        char text[16];
        snprintf(text, sizeof(text), fmt_, value_);
        if (strcmp(text, lastText_) == 0 && color_ == lastColor_) return;
        strcpy(lastText_, text);
        lastColor_ = color_;

        num_.fillSprite(TFT_BLACK);
        num_.setFont(&fonts::FreeSansBold24pt7b);
        num_.setTextSize(2);
        num_.setTextDatum(middle_center);
        num_.setTextColor(color_);
        num_.drawString(text, SCREEN_W / 2, NUM_H / 2);
        num_.pushSprite(0, NUM_Y);
    }

  protected:
    static constexpr int NUM_H = 90;
    static constexpr int NUM_Y = CONTENT_Y + (CONTENT_H - NUM_H) / 2 + 10;

    const char *name_, *label_, *fmt_;
    M5Canvas num_;
    float value_ = 0;
    uint16_t color_ = TFT_WHITE, lastColor_ = 0;
    char lastText_[16] = "";
    uint32_t lastMs_ = 0;
};
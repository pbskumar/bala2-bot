#pragma once
#include "Screen.h"

class ChartScreen : public Screen {
  public:
    ChartScreen() : accChart_(&M5.Display), gyroChart_(&M5.Display) { }

    const char* name() const override { return "IMU Chart"; }

    void begin() override {
      accChart_.setColorDepth(8);
      gyroChart_.setColorDepth(8);
      accChart_.createSprite(SCREEN_W, CHART_H);
      gyroChart_.createSprite(SCREEN_W, CHART_H);
    }

    void enter() override {
      accChart_.fillSprite(TFT_BLACK);
      gyroChart_.fillSprite(TFT_BLACK);

      for (int i = 0; i < 3; i++) {
        prevAcc[i]  = 0;
        prevGyro[i] = 0;
      }

      accChart_.pushSprite(0, ACC_Y);
      gyroChart_.pushSprite(0, GYRO_Y);

      drawLabel(ACC_LABEL_Y, "Acc (g)");
      drawLabel(GYRO_LABEL_Y, "Gyro (deg/s)");
      lastRefreshMs = 0;
    }

    void refresh(const IMUSample &s, uint32_t now) override {
      if (s.seq == lastSeq) return;
      lastSeq = s.seq;

      addPoint(accChart_, prevAcc, s.acc, ACC_RANGE);
      addPoint(gyroChart_, prevGyro, s.gyro, GYRO_RANGE);

      accChart_.pushSprite(0, ACC_Y);
      gyroChart_.pushSprite(0, GYRO_Y);

      if (now - lastRefreshMs >= REFRESH_MS) {
        lastRefreshMs = now;
        drawNumbers(ACC_LABEL_Y, s.acc, "%+2.2f");
        drawNumbers(GYRO_LABEL_Y, s.gyro, "%+3.0f");
      }
    }

    private:
      static constexpr int    CHART_H       = 80;
      static constexpr int    ACC_LABEL_Y   = CONTENT_Y;
      static constexpr int    ACC_Y         = CONTENT_Y + 14;
      static constexpr int    GYRO_LABEL_Y  = ACC_Y + CHART_H + 2;
      static constexpr int    GYRO_Y        = GYRO_LABEL_Y + 14;
      static constexpr float  ACC_RANGE     = 4.0f;
      static constexpr float  GYRO_RANGE    = 720.0f;
      
      static constexpr uint32_t REFRESH_MS  = 200;

      M5Canvas accChart_, gyroChart_;
      float prevAcc[3]  = { 0, 0, 0 };
      float prevGyro[3] = { 0, 0, 0 };

      uint32_t lastSeq = 0;
      uint32_t lastRefreshMs = 0;

      int valueToY(float value, float range) const {
        int mid = CHART_H / 2;
        int y = mid - (int) (value / range * mid);
        if (y < 0) y = 0;
        if (y > CHART_H - 1) y = CHART_H - 1;
        return y;
      }

      void addPoint(M5Canvas &chart, float prev[3], const float now[3], float range) {
        chart.scroll(-1, 0);
        chart.drawPixel(SCREEN_W - 1, CHART_H / 2, TFT_DARKGREY);

        for (int i = 0; i < 3; i++) {
          chart.drawLine(SCREEN_W - 2, valueToY(prev[i], range), 
                          SCREEN_W - 1, valueToY(now[i], range), AXIS_COLOR[i]);
          prev[i] = now[i];
        }
      }

      void drawLabel(int y, const char *text) {
        useDefaultFont(1);
        M5.Display.setTextDatum(top_left);
        M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
        M5.Display.drawString(text, 4, y + 3);
      }

      void drawNumbers(int y, const float v[3], const char *fmt) {
        useDefaultFont(1);
        M5.Display.setTextDatum(top_left);
        const char *label[3] = { "x:", "y:", "z:" };
        char buf[16];
        for (int i = 0; i < 3; i++) {
          snprintf(buf, sizeof(buf), fmt, v[i]);
          String s = String(label[i]) + buf + "   ";
          M5.Display.setTextColor(AXIS_COLOR[i], TFT_BLACK);
          M5.Display.drawString(s, 90 + i * 76, y + 3);
        }
      }
};

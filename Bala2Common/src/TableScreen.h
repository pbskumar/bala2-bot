#pragma once
#include "Screen.h"

class TableScreen : public Screen {
  public:
    const char* name() const override { return "IMU Table"; }

    void enter() override {
      drawGrid();
      lastRefreshMs = 0;
    }

    void refresh(const IMUSample &s, uint32_t now) override {
      if (now - lastRefreshMs < REFRESH_MS) return;

      lastRefreshMs = now;
      char buf[12];

      for (int i = 0; i < 3; i++) {
        snprintf(buf, sizeof(buf), "%+.0f", s.gyro[i]);
        drawCell(1, i + 1, buf, AXIS_COLOR[i]);
        snprintf(buf, sizeof(buf), "%+.2f", s.acc[i]);
        drawCell(2, i + 1, buf, AXIS_COLOR[i]);
      }
    }
  
  private:
    static constexpr uint32_t REFRESH_MS = 200;
    static constexpr int TABLE_X = 6, TABLE_Y = CONTENT_Y + 12;
    static constexpr int ROWS = 3, COLS = 3, ROW_H = 36;
    static constexpr int COL0_W = 84, COL_W = 74;

    uint32_t lastRefreshMs = 0;

    int colLeft(int c) const {
      return (c == 0) ? TABLE_X : TABLE_X + COL0_W + (c - 1) * COL_W;
    }

    int colWidth(int c) const {
      return (c == 0) ? COL0_W : COL_W;
    }

    void drawCell(int row, int col, const char* text, uint16_t color) {
      int x0 = colLeft(col);
      int y0 = TABLE_Y + row * ROW_H;
      int w = colWidth(col);

      M5.Display.fillRect(x0 + 1, y0 + 1, w - 1, ROW_H - 1, TFT_BLACK);
      useDefaultFont(2);
      M5.Display.setTextColor(color, TFT_BLACK);

      if (col == 0) {
        M5.Display.setTextDatum(middle_left);
        M5.Display.drawString(text, x0 + 6, y0 + ROW_H / 2);
      } else {
        M5.Display.setTextDatum(middle_right);
        M5.Display.drawString(text, x0 + w - 6, y0 + ROW_H / 2);
      }
    }

    void drawGrid() {
      int tableW = COL0_W + COLS * COL_W;
      int tableH = ROWS * ROW_H;

      for (int r = 0; r <= ROWS; r++) {
        M5.Display.drawFastHLine(TABLE_X, TABLE_Y + r * ROW_H, tableW, TFT_DARKGREY);
      }

      for (int c = 0; c <= COLS + 1; c ++) {
        M5.Display.drawFastVLine(colLeft(c), TABLE_Y, tableH, TFT_DARKGREY);
      }

      drawCell(0, 0, "sensor", TFT_WHITE);
      drawCell(0, 1, "x", AXIS_COLOR[0]);
      drawCell(0, 2, "y", AXIS_COLOR[1]);
      drawCell(0, 3, "z", AXIS_COLOR[2]);
      drawCell(1, 0, "gyro", TFT_WHITE);
      drawCell(2, 0, "acc", TFT_WHITE);

      useDefaultFont(1);
      M5.Display.setTextDatum(top_left);
      M5.Display.setTextColor(TFT_DARKGREY, TFT_BLACK);
      M5.Display.drawString("gyro in deg/s \t acc in 'g'", TABLE_X, TABLE_Y + tableH + 8);
    }
    
};

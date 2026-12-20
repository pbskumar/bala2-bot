// 02b_buttons_table — buttons, battery and an IMU table on the Fire's screen.
//
// - Press A, B or C: the header shows "Button X pressed", it beeps, and a
//   countdown bar under the header shrinks for 5 seconds. Then the header goes
//   back to the base message. Pressing another button restarts the countdown.
// - The battery level sits in the top-right corner (updated every 5 s).
// - A table shows the gyro and accelerometer x / y / z values, 5 times a second.
// - Every event is also printed to the Serial Monitor (115200 baud).
//
// Board: M5Stack > M5Fire     Library: M5Unified

#include <M5Unified.h>

// Rate constants
const uint32_t BAUD_RATE = 115200;
const uint32_t BATTERY_REFRESH_MS = 5000;

// Sound constants
const int SOUND_MUTE = 0;
const int SOUND_LOW = 64;
const int SOUND_MED = 128;
const int SOUND_HIGH = 196;

// Layout
const int W = 320;
const int HEADER_H = 28;

// Initialization
uint32_t lastBattery = 0;

void drawHeader(const char *text, uint16_t color) {
  M5.Display.fillRect(0, 0, W, HEADER_H, TFT_BLACK);
  M5.Display.setTextSize(2);
  M5.Display.setTextDatum(top_left); // Available from M5 header.
  M5.Display.setTextColor(color, TFT_BLACK);
  M5.Display.drawString(text, 6, 6);
}

void showBattery() {
  int battery_level = M5.Power.getBatteryLevel();
  bool is_charging = M5.Power.isCharging();

  char buf[12];
  if (battery_level < 0) {
    snprintf(buf, sizeof(buf), " ---");
  } else {
    snprintf(buf, sizeof(buf), "%3d%%%s", battery_level, is_charging ? "+" : " ");
  }

  M5.Display.setTextSize(2);
  M5.Display.setTextDatum(top_right);
  M5.Display.setTextColor((battery_level >= 0 && battery_level <= 25) ? TFT_RED : TFT_WHITE, TFT_BLACK);
  M5.Display.drawString(buf, W - 4, 6);
  
  Serial.printf("battery: %d%%, charging: %s\n", battery_level, is_charging ? "yes" : "no");
}

void setup() {
  auto cfg = M5.config();
  // To disable IMU
  // cfg.internal_imu = false; 
  M5.begin(cfg);
  Serial.begin(BAUD_RATE);

  M5.Speaker.setVolume(SOUND_LOW);
  M5.Display.fillScreen(TFT_BLACK);
  drawHeader("BALA2: Button & IMU", TFT_YELLOW);
  showBattery();

  if (!M5.Imu.isEnabled()) {
    drawHeader("IMU Disabled", TFT_RED);
    while (true) delay(100);
  }
  Serial.println("event: Started");
}

void loop() {
  M5.update();

  if (millis() - lastBattery >= BATTERY_REFRESH_MS) {
    lastBattery = millis();
    showBattery();
  }
}
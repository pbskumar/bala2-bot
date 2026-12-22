#include <M5Unified.h>

#include "Screen.h"
#include "StatusBar.h"
#include "HomeScreen.h"
#include "TableScreen.h"
#include "ChartScreen.h"

const uint32_t  SAMPLE_MS     = 20;
const int       ALERT_PERIOD  = 60;
const int       BAUD_RATE     = 115200;
const int       SPEAKER_VOL   = 128;

HomeScreen homeScreen;
TableScreen tableScreen;
ChartScreen chartScreen;
Screen *allScreens[] = { &homeScreen, &tableScreen, &chartScreen };
Screen *current = &homeScreen;

StatusBar statusBar;
IMUSample sample;
uint32_t lastRefreshMs = 0;

void readImu() {
  M5.Imu.getAccel(&sample.acc[0], &sample.acc[1], &sample.acc[2]);
  M5.Imu.getGyro(&sample.gyro[0], &sample.gyro[1], &sample.gyro[2]);
  sample.seq++;
}

void onButton(const char* button, Screen* next, uint16_t color, float pitchHz) {
  M5.Speaker.tone(pitchHz, ALERT_PERIOD);
  Serial.printf("event: button %s -> %s\n", button, next->name());

  if (next == current) return;
  current = next;
  statusBar.setTitle(current->name(), color);
  clearContent();
  current->enter();
}

void setup() {
  auto cfg = M5.config();
  // To disable IMU
  // cfg.internal_imu = false; 
  M5.begin(cfg);

  Serial.begin(BAUD_RATE);
  M5.Speaker.setVolume(SPEAKER_VOL);
  M5.Display.fillScreen(TFT_BLACK);

  statusBar.setTitle(current->name(), TFT_RED);

  if (!M5.Imu.isEnabled()) {
    useDefaultFont(2);
    M5.Display.setTextDatum(middle_center);
    M5.Display.setTextColor(TFT_RED, TFT_BLACK);
    M5.Display.drawString("IMU not found!", SCREEN_W / 2, SCREEN_H / 2);
    while (true) delay(100);
  }

  for (Screen* s: allScreens) s-> begin();
  current->enter();
  Serial.println("event: started");
}

void loop() {
  uint32_t now = millis();

  M5.update();
  if (M5.BtnA.wasPressed()) onButton("A", &homeScreen,  TFT_RED,   1000);
  if (M5.BtnB.wasPressed()) onButton("B", &tableScreen, TFT_GREEN, 1500);
  if (M5.BtnC.wasPressed()) onButton("C", &chartScreen, TFT_CYAN,  2000);

  if (now - lastRefreshMs >= SAMPLE_MS) {
    lastRefreshMs = now;
    readImu();
  }

  current->refresh(sample, now);
  statusBar.refresh(now);
}
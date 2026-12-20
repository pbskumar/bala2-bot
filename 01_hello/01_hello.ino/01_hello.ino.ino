#include <M5Unified.h>

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);

  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setFont(&fonts::FreeSansBold18pt7b);
  M5.Display.setTextColor(TFT_GREEN);
  M5.Display.drawString("Hello!", M5.Display.width() / 2, M5.Display.height() / 2);
  M5.Display.fillCircle(M5.Display.width() - 20 , 20, 8, TFT_RED);

  Serial.begin(115200);
  Serial.println("Hello from Fire!");

}

void loop() {
  M5.update();
  static uint32_t last = 0;
  if (millis() - last >= 1000) {
    last = millis();
    Serial.printf("alive, uptime %lu ms\n", millis());
  }
}

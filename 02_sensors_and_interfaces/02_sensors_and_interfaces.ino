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
const uint32_t BAUD_RATE          = 115200;
const uint32_t BATTERY_REFRESH_MS = 5000;
const uint32_t MESSAGE_TIMER_MS   = 3000;

// Sound constants
const int SOUND_MUTE  = 0;
const int SOUND_LOW   = 64;
const int SOUND_MED   = 128;
const int SOUND_HIGH  = 196;

// Layout
const int W         = 320;
const int HEADER_H  = 28;

// For timer bar
const int BAR_X = 7;
const int BAR_Y = 33;
const int BAR_W = 306;
const int BAR_H = 6;

const char    *BASE_MESSAGE = "BALA2: Button & IMU";
const uint16_t BASE_COLOR   = TFT_YELLOW;

// Initialization
uint32_t last_battery    = 0;
bool     message_active  = false;
uint32_t message_start   = 0;         // millis() when the message appeared
int      bar_shown       = 0;         // bar pixels currently on screen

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

void startMessage(const char *name, uint16_t color, float pitchHz) {
  char msg[32];
  snprintf(msg, sizeof(msg), "Button %s pressed", name);
  drawHeader(msg, color);

  // Initialize the count down bar
  M5.Display.drawRect(BAR_X - 1, BAR_Y - 1, BAR_W + 2, BAR_H + 2, TFT_DARKGREY);
  M5.Display.fillRect(BAR_X, BAR_Y, BAR_W, BAR_H, color);

  // Update state
  message_active = true;
  message_start  = millis();
  bar_shown = BAR_W;
  
  // Audio feedback
  M5.Speaker.tone(pitchHz, 120);

  Serial.printf("event: button %s pressed\n", name);
}

// To reset message and update countdown bar
void updateMessage() {
  // Displaying header text
  if (!message_active) return;

  uint32_t elapsed = millis() - message_start;

  // Reset to default text
  if (elapsed > MESSAGE_TIMER_MS) {
    M5.Display.fillRect(BAR_X - 1, BAR_Y - 1, BAR_W + 2, BAR_H + 2, TFT_BLACK);
    drawHeader(BASE_MESSAGE, BASE_COLOR);
    showBattery();

    message_active = false;
    bar_shown = 0;
    Serial.println("event: button message cleared");
    return;
  }

  // Message active. Update timer bar
  int width = (int) ((uint32_t) BAR_W * (MESSAGE_TIMER_MS - elapsed) / MESSAGE_TIMER_MS);
  if (width < bar_shown) {
    Serial.printf("width: %d, %d\n", width, bar_shown);
    M5.Display.fillRect(BAR_X + width, BAR_Y, bar_shown - width, BAR_H, TFT_BLACK);
    bar_shown = width;
  }
}

void setup() {
  auto cfg = M5.config();
  // To disable IMU
  // cfg.internal_imu = false; 
  M5.begin(cfg);
  Serial.begin(BAUD_RATE);

  M5.Speaker.setVolume(SOUND_LOW);
  M5.Display.fillScreen(TFT_BLACK);
  drawHeader(BASE_MESSAGE, BASE_COLOR);
  showBattery();

  if (!M5.Imu.isEnabled()) {
    drawHeader("IMU Disabled", TFT_RED);
    M5.Speaker.tone(5000, 240);
    while (true) delay(100);
  }
  Serial.println("event: Started");
}



void loop() {
  M5.update();

  // Button press listeners
  if (M5.BtnA.wasPressed()) startMessage("A", TFT_RED,   1000);
  if (M5.BtnB.wasPressed()) startMessage("B", TFT_GREEN, 1500);
  if (M5.BtnC.wasPressed()) startMessage("C", TFT_CYAN,  2000);
  updateMessage();

  if (millis() - last_battery >= BATTERY_REFRESH_MS & !message_active) {
    last_battery = millis();
    showBattery();
  }
}
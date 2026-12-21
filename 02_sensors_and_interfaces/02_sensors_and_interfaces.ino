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
const uint32_t TABLE_REFRESH_MS   = 100;
const uint32_t MESSAGE_TIMER_MS   = 3000;

// Sound constants
const int SOUND_MUTE  = 0;
const int SOUND_LOW   = 64;
const int SOUND_MED   = 128;
const int SOUND_HIGH  = 196;

// Layout
const int W         = 320;
const int HEADER_H  = 28;

// Timer bar
const int BAR_X = 7;
const int BAR_Y = 33;
const int BAR_W = 306;
const int BAR_H = 6;

// Table
const int TABLE_X = 6, TABLE_Y = 56;
const int ROWS    = 3;              // header row, gyro row, acc row
const int ROW_H   = 36;
const int COL0_W  = 84;             // "sensor" column
const int COL_W   = 74;             // x, y, z columns
const uint16_t AXIS_COLOR[3] = { TFT_RED, TFT_GREEN, TFT_CYAN };

const char    *BASE_MESSAGE = "BALA2: Button & IMU";
const uint16_t BASE_COLOR   = TFT_YELLOW;

// Initialization
uint32_t last_battery_refresh   = 0;
uint32_t last_table_refresh     = 0;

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

void drawFooter() {
  M5.Display.setTextSize(1);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextColor(TFT_PURPLE, TFT_BLACK);
  M5.Display.drawString("A", W / 2 - 95, 230);
  M5.Display.drawString("B", W / 2, 230);
  M5.Display.drawString("C", W / 2 + 95, 230);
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
  // Serial.printf("battery: %d%%, charging: %s\n", battery_level, is_charging ? "yes" : "no");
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
    M5.Display.fillRect(BAR_X + width, BAR_Y, bar_shown - width, BAR_H, TFT_BLACK);
    bar_shown = width;
  }
}

// Table methods
// Left edge of column c (0 = sensor, 1 = x, 2 = y, 3 = z, 4 = right edge of table)
int colLeft(int c) {
  return (c == 0) ? TABLE_X : TABLE_X + COL0_W + (c - 1) * COL_W;
}
int colWidth(int c) {
  return (c == 0) ? COL0_W : COL_W;
}

void drawCell(int row, int col, const char *text, uint16_t color, float size) {
  int x0 = colLeft(col);
  int y0 = TABLE_Y + row * ROW_H;
  int w  = colWidth(col);
  M5.Display.fillRect(x0 + 1, y0 + 1, w - 1, ROW_H - 1, TFT_BLACK);
  M5.Display.setTextSize(size);
  M5.Display.setTextColor(color, TFT_BLACK);
  if (col == 0) {
    M5.Display.setTextDatum(middle_left);
    M5.Display.drawString(text, x0 + 6, y0 + ROW_H / 2);
  } else {
    M5.Display.setTextDatum(middle_right);
    M5.Display.drawString(text, x0 + w - 6, y0 + ROW_H / 2);
  }
}

void drawTableGrid() {
  int tableW = COL0_W + 3 * COL_W;
  int tableH = ROWS * ROW_H;

  for (int r = 0; r <= ROWS; r++) {
    M5.Display.drawFastHLine(TABLE_X, TABLE_Y + r * ROW_H, tableW, TFT_DARKGREY);
  }
  for (int c = 0; c <= 4; c++) {
    M5.Display.drawFastVLine(colLeft(c), TABLE_Y, tableH, TFT_DARKGREY);
  }

  drawCell(0, 0, "sensor", TFT_WHITE, 2);
  drawCell(0, 1, "x", AXIS_COLOR[0], 2);
  drawCell(0, 2, "y", AXIS_COLOR[1], 2);
  drawCell(0, 3, "z", AXIS_COLOR[2], 2);
  drawCell(1, 0, "gyro", TFT_WHITE, 2);
  drawCell(2, 0, "acc",  TFT_WHITE, 2);

  M5.Display.setTextSize(1);
  M5.Display.setTextDatum(top_left);
  M5.Display.setTextColor(TFT_DARKGREY, TFT_BLACK);
  M5.Display.drawString("gyro in degrees/second   acc in g (1 g = gravity)",
                        TABLE_X, TABLE_Y + tableH + 8);

  M5.Display.setTextSize(1.5);
  M5.Display.setTextDatum(middle_center);
  M5.Display.drawString("Press A, B or C", W / 2, 210);
}

void updateTable() {
  float gyro[3], acc[3];
  M5.Imu.getGyro(&gyro[0], &gyro[1], &gyro[2]);   // unit: degrees per second
  M5.Imu.getAccel(&acc[0], &acc[1], &acc[2]);     // unit: g

  char buf[12];
  for (int i = 0; i < 3; i++) {
    snprintf(buf, sizeof(buf), "%+.1f", gyro[i]);    // e.g. "+1.34"
    drawCell(1, i + 1, buf, AXIS_COLOR[i], 1.6);
    snprintf(buf, sizeof(buf), "%+.2f", acc[i]);    // e.g. "+1.34"
    drawCell(2, i + 1, buf, AXIS_COLOR[i], 1.6);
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
  drawFooter();
  showBattery();

  if (!M5.Imu.isEnabled()) {
    drawHeader("IMU Disabled", TFT_RED);
    M5.Speaker.tone(5000, 240);
    while (true) delay(100);
  }

  drawTableGrid();
  Serial.println("event: Started");
}

void loop() {
  M5.update();

  // Button press listeners
  if (M5.BtnA.wasPressed()) startMessage("A", TFT_RED,   1000);
  if (M5.BtnB.wasPressed()) startMessage("B", TFT_GREEN, 1500);
  if (M5.BtnC.wasPressed()) startMessage("C", TFT_CYAN,  2000);
  updateMessage();

  if (millis() - last_table_refresh >= TABLE_REFRESH_MS) {
    last_table_refresh = millis();
    updateTable();
  }
  if (millis() - last_battery_refresh >= BATTERY_REFRESH_MS & !message_active) {
    last_battery_refresh = millis();
    showBattery();
  }
}
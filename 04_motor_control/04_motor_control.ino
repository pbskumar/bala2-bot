#include <M5Unified.h>
#include <Bala2Common.h>
#include "TuneServer.h"
#include "secrets.h"

const uint32_t MOTOR_PULSE_MS = 20;
const uint32_t SCREEN_REFRESH_RATE = 200;
const float MOTOR_BOUNDS = 1023.0f;

Motors motors;

// State
float leftSpeed = 200;
float rightSpeed = 200;
float runSec = 5;
bool runLeft = false, runRight = false;
uint32_t runStartMs = 0, lastSend = 0, lastScreenRefresh = 0;
int requested = -1;

// Web page
class MotorPanel : public TunePanel {
public:
  MotorPanel() {
    setTitle("BALA2 · motor test");
    addParam("left",   &leftSpeed,  -MOTOR_BOUNDS, MOTOR_BOUNDS, 1.0f);
    addParam("right",  &rightSpeed, -MOTOR_BOUNDS, MOTOR_BOUNDS, 1.0f);
    addParam("runSec", &runSec, 0.0f, 30.0f, 1.0f);
    addSeries("left cmd");
    addSeries("right cmd");
    setChart(-1100.0f, 1100.0f, "");
    addAction("Run left");
    addAction("Run right");
    addAction("Run both");
    addAction("Stop");
  }
  void onParamChanged(int) override {
    Serial.printf("param: left=%.0f right=%.0f runSec=%.0f\n", leftSpeed, rightSpeed, runSec);
  }
  void onAction(int i) override { requested = i; }
};

MotorPanel panel;
TuneServer tuner(panel);
StatusBar  statusBar;

// control
void handleAction(int i, uint32_t now) {
  runLeft  = (i == 0 || i == 2);
  runRight = (i == 1 || i == 2);
  runStartMs = now;
  const char *names[] = { "run left", "run right", "run both", "stop" };
  Serial.printf("event: %s\n", names[i]);
}

void stopAll(const char *why) {
  if (runLeft || runRight) Serial.printf("event: stop (%s)\n", why);
  runLeft = runRight = false;
  motors.stop();
}

// screen
void drawWheel(int x, const char *name, int cmd, bool on) {
  useDefaultFont(2);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextColor(TFT_DARKGREY, TFT_BLACK);
  M5.Display.drawString(name, x, 70);
  char buf[12];
  snprintf(buf, sizeof(buf), " %+5d ", cmd);                 // spaces erase old digits
  useDefaultFont(3);
  M5.Display.setTextColor(on ? TFT_GREEN : TFT_DARKGREY, TFT_BLACK);
  M5.Display.drawString(buf, x, 110);
}

void drawScreen(int cmdL, int cmdR, uint32_t now) {
  drawWheel(80,  "LEFT",  cmdL, runLeft);
  drawWheel(240, "RIGHT", cmdR, runRight);

  char buf[32];
  if (!runLeft && !runRight)  snprintf(buf, sizeof(buf), "      STOPPED       ");
  else if (runSec <= 0)       snprintf(buf, sizeof(buf), "      RUNNING       ");
  else {
    float left = runSec - (now - runStartMs) / 1000.0f;
    snprintf(buf, sizeof(buf), "  RUNNING  %4.1f s   ", left > 0 ? left : 0);
  }
  useDefaultFont(2);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextColor((runLeft || runRight) ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  M5.Display.drawString(buf, SCREEN_W / 2, 165);
  M5.Display.setTextColor(TFT_DARKGREY, TFT_BLACK);
  M5.Display.drawString("A: left  B: stop  C: right", SCREEN_W / 2, 215);
}

// Control Loop
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  motors.stop();
  Serial.begin(115200);
  M5.Display.fillScreen(TFT_BLACK);
  statusBar.setTitle("Connecting to Wi-Fi...", TFT_WHITE);

  tuner.begin(WIFI_SSID, WIFI_PASS, AP_NAME, AP_PASS, "bala2");
  String where = tuner.apMode() ? tuner.address() : String("bala2.local");
  statusBar.setTitle(where.c_str(), TFT_YELLOW);
  Serial.printf("event: open http://%s\n", tuner.address().c_str());
}

void loop() {
  uint32_t now = millis();
  M5.update();
  tuner.handle();
  statusBar.refresh(now);

  if (M5.BtnB.wasPressed()) stopAll("button B");
  if (M5.BtnA.wasPressed()) {
    runLeft = !runLeft;
    if (runLeft) runStartMs = now;
    Serial.printf("event: left %s\n", runLeft ? "on" : "off");
  }
  if (M5.BtnC.wasPressed()) {
    runRight = !runRight;
    if (runRight) runStartMs = now;
    Serial.printf("event: right %s\n", runRight ? "on" : "off");
  }

  if (requested >= 0) { handleAction(requested, now); requested = -1; }

  if ((runLeft || runRight) && runSec > 0 && now - runStartMs >= (uint32_t)(runSec * 1000)) {
    stopAll("time limit");
  }
  
  int cmdL = runLeft  ? (int)leftSpeed  : 0;
  int cmdR = runRight ? (int)rightSpeed : 0;
  if (now - lastSend >= MOTOR_PULSE_MS) {
    lastSend = now;
    bool ok = motors.setSpeed(cmdL, cmdR);
    static int lastL = 0, lastR = 0;
    if (cmdL != lastL || cmdR != lastR || !ok) {
      Serial.printf("send: L=%d R=%d %s\n", cmdL, cmdR, ok ? "ok" : "FAILED");
      lastL = cmdL; lastR = cmdR;
    }
    float row[2] = { (float)cmdL, (float)cmdR };
    tuner.push(now, row);
  }

  if (now - lastScreenRefresh >= SCREEN_REFRESH_RATE) {
    lastScreenRefresh = now;
    drawScreen(cmdL, cmdR, now);
  }
}





#include <M5Unified.h>
#include <Bala2Common.h>
#include <TuneServer.h>
#include "secrets.h"

// Axes for PITCH
const int ACC_FWD = 1;
const int ACC_UP = 2;

// learning: always include a flip sign so that it's easy to flip axis on the fly
// because you'll mostly get it wrong the first time.
const float FWD_SIGN = 1.0f;
const float UP_SIGN = 1.0f;
const int GYRO_AXIS = 0;
const float GYRO_SIGN = 1.0f;

const uint32_t SAMPLE_RATE = 10000;  // 100 HZ in micro

// State
ComplementaryFilter filter;
float gyroOnly = 0;
float accelAngle = 0;
IMUSample sample;
uint32_t lastRefresh = 0, lastSerial = 0;
String where;
float shownAlpha = -1;
bool titleDirty = false;
uint32_t titleBackAt = 0;


// Gyro calibration
const uint32_t CAL_SAMPLES = 200; // 2 s at 100 Hz
const float CAL_MAX_SD = 2.0f;
float gyroBias = 0; 
bool calibrating = false;
uint32_t calCount = 0;
double calSum = 0, calSumSq = 0, calAccSum = 0;

float accelPitch(const float a[3]) {
  return atan2f(FWD_SIGN * a[ACC_FWD], UP_SIGN * a[ACC_UP]) * RAD_TO_DEG;
}

class PitchPanel : public TunePanel {
public:
  PitchPanel() {
    setTitle("BALA2 · Pitch estimation with complementary filter");
    addParam("alpha", &filter.alpha, 0.0f, 1.0f, 0.001f);
    addSeries("gyro only");    // input 1
    addSeries("accel only");   // input 2
    addSeries("fused pitch");  // output
    setChart(-60.0f, 60.0f, "deg");
    setHighlight(2);
  }

  void onParamChanged(int) override {
    Serial.printf("param: alpha = %.3f  (time constant %.2f s at 100 Hz)\n",
                  filter.alpha, filter.timeConstant(SAMPLE_RATE * 1e-6f));
  }
};

PitchPanel panel;
TuneServer tuner(panel);
StatusBar statusBar;
GaugeScreen gauge("Pitch", "pitch, degrees", 30.0f);

void showTitle() {
  char buf[40];
  snprintf(buf, sizeof(buf), "%s = %.3f", where.c_str(), filter.alpha);
  statusBar.setTitle(buf, TFT_YELLOW);
  shownAlpha = filter.alpha;
  titleDirty = false;
}

void flashTitle(const char *msg, uint16_t color, uint32_t ms) {
  statusBar.setTitle(msg, color);
  titleBackAt = millis() + ms;
  titleDirty = true;
}

void startCalibration() {
  calibrating = true;
  calCount = 0;
  calSum = 0;
  calSumSq = 0;
  calAccSum = 0;
  flashTitle("Calibrating ...", TFT_ORANGE, 0);
  M5.Speaker.tone(1500, 120);
  Serial.println("event: calibration started");
}

void calibrateStep(float rawGyro, float accAngle) {
  calSum += rawGyro;
  calSumSq += (double) rawGyro * rawGyro;
  calAccSum += accAngle;
  if (++calCount < CAL_SAMPLES) return;

  calibrating = false;
  double mean = calSum / calCount;
  double sd = sqrt(calSumSq / calCount - mean * mean);
  if (sd > CAL_MAX_SD) {
    Serial.printf("event: calibration failed, it moved (gyro noise %.1f d/s)\n", sd);
    flashTitle("Moved! Try again", TFT_RED, 3000);
    return;
  }
  gyroBias = (float) mean;
  float angle = (float) (calAccSum / calCount);
  gyroOnly = angle;
  filter.reset(angle);
  Serial.printf("event: calibrated, gyro bias: %.3f d/s, angle: %.1f deg\n", gyroBias, angle);
  flashTitle("Calibrated", TFT_GREEN, 1500);
}

void nudgeAlpha(float delta) {
  float a = roundf((filter.alpha + delta) * 1000.0f) / 1000.0f;
  filter.alpha = constrain(a, 0.0f, 1.0f);
  M5.Speaker.tone(delta > 0 ? 2000 : 1000, 40);
  Serial.printf("button: alpha = %.3f\n", filter.alpha);
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  M5.Display.fillScreen(TFT_BLACK);
  statusBar.setTitle("Connecting to Wi-Fi...", TFT_WHITE);

  if (!M5.Imu.isEnabled()) {
    statusBar.setTitle("IMU not found!", TFT_RED);
    while (true) delay(100);
  }

  tuner.allowCrossOrigin(true);  // development: lets tune_page.html?robot=... reach the robot
  tuner.begin(WIFI_SSID, WIFI_PASS, AP_NAME, AP_PASS, "bala2");

  where = tuner.apMode() ? tuner.address() : String("bala2.local");
  showTitle();
  if (tuner.apMode()) Serial.printf("event: join Wi-Fi %s, open http://%s\n", AP_NAME, tuner.address().c_str());
  else Serial.printf("event: open http://bala2.local or http://%s\n", tuner.address().c_str());

  gauge.begin();
  clearContent();
  gauge.enter();

  // Start both estimates from the accelerometer's current answer
  float a[3];
  M5.Imu.getAccel(&a[0], &a[1], &a[2]);
  accelAngle = accelPitch(a);
  gyroOnly = accelAngle;
  filter.reset(accelAngle);
  lastRefresh = micros();
  startCalibration();
}

void loop() {
  uint32_t now = millis();
  M5.update();
  tuner.handle();
  statusBar.refresh(now);

  if (M5.BtnB.wasPressed() && !calibrating) startCalibration();

  if (M5.BtnA.wasClicked()) nudgeAlpha(-0.01f);
  if (M5.BtnC.wasClicked()) nudgeAlpha(0.01f);

  if (M5.BtnA.wasHold()) nudgeAlpha(-0.1f);
  if (M5.BtnC.wasHold()) nudgeAlpha(0.1f);

  if (!calibrating && (int32_t) (now - titleBackAt) >= 0 && (titleDirty || filter.alpha != shownAlpha)) {
    showTitle();
  }

  uint32_t nowUs = micros();
  if (nowUs - lastRefresh >= SAMPLE_RATE) {
    float dt = (nowUs - lastRefresh) * 1e-6f;
    lastRefresh = nowUs;

    float a[3], g[3];
    M5.Imu.getAccel(&a[0], &a[1], &a[2]);
    M5.Imu.getGyro(&g[0], &g[1], &g[2]);
    for (int i = 0; i < 3; i++) {
      sample.acc[i] = a[i];
      sample.gyro[i] = g[i];
    }
    sample.seq++;

    accelAngle = accelPitch(a);  // input 2
    if (calibrating) calibrateStep(g[GYRO_AXIS], accelAngle);
    // Could subtract bias from g
    float rate = GYRO_SIGN * (g[GYRO_AXIS]);
    gyroOnly += rate * dt;                              // input 1 (drifts on its own)
    float pitch = filter.update(rate, accelAngle, dt);  // output

    float row[3] = { gyroOnly, accelAngle, pitch };
    tuner.push(now, row);
    gauge.setValue(pitch);  // the screen just displays it
    gauge.setInputs(rate, gyroOnly, FWD_SIGN * a[ACC_FWD], accelAngle);

    if (now - lastSerial >= 50) {  // Serial Plotter too, at 20 Hz
      lastSerial = now;
      // Serial.printf("gyro_only:%.2f,accel:%.2f,pitch:%.2f\n", gyroOnly, accelAngle, pitch);
    }
  }

  gauge.refresh(sample, now);  // redraws ~15x a second
}
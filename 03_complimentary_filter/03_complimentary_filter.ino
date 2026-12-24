#include <M5Unified.h>
#include <Bala2Common.h>
#include <TuneServer.h>
#include "secrets.h"

// learning: always include a flip sign so that it's easy to flip axis on the fly
// because you'll mostly get it wrong the first time.
const PitchAxes AXES = {
  /*accFwd*/    1,
  /*accUp*/     2,
  /*fwdSign*/   1.0f,
  /*upSign*/    1.0f,
  /*gyroAxis*/  0,
  /*gyroSign*/  1.0f
};


const uint32_t SAMPLE_RATE = 10000;  // 100 HZ in micro

// State
PitchEstimator est(AXES);
IMUSample sample;
uint32_t lastRefresh = 0, lastSerial = 0;
String where;
float shownAlpha = -1;
bool titleDirty = false;
uint32_t titleBackAt = 0;

class PitchPanel : public TunePanel {
public:
  PitchPanel() {
    setTitle("BALA2 · Pitch estimation with complementary filter");
    addParam("alpha", &est.filter.alpha, 0.0f, 1.0f, 0.001f);
    addSeries("gyro only");    // input 1
    addSeries("accel only");   // input 2
    addSeries("fused pitch");  // output
    setChart(-60.0f, 60.0f, "deg");
    setHighlight(2);
  }

  void onParamChanged(int) override {
    Serial.printf("param: alpha = %.3f  (time constant %.2f s at 100 Hz)\n",
                  est.filter.alpha, est.filter.timeConstant(SAMPLE_RATE * 1e-6f));
  }
};

PitchPanel panel;
TuneServer tuner(panel);
StatusBar statusBar;
GaugeScreen gauge("Pitch", "pitch, degrees", 30.0f);

void showTitle() {
  char buf[40];
  snprintf(buf, sizeof(buf), "%s = %.3f", where.c_str(), est.filter.alpha);
  statusBar.setTitle(buf, TFT_YELLOW);
  shownAlpha = est.filter.alpha;
  titleDirty = false;
}

void flashTitle(const char *msg, uint16_t color, uint32_t ms) {
  statusBar.setTitle(msg, color);
  titleBackAt = millis() + ms;
  titleDirty = true;
}

void reportCalibration() {
  switch (est.calResult()) {
    case PitchEstimator::CAL_OK:
      Serial.printf("event: calibrated, gyro bias: %.3f d/s, gyroOnly: %.1f, angle: %.1f deg\n", est.gyroBias(), est.gyroOnly(), est.pitch());
      flashTitle("Calibrated", TFT_GREEN, 1500);
      break;
    case PitchEstimator::CAL_MOVED:
      Serial.println("event: calibration failed. bot not steady");
      flashTitle("Moved! Try again", TFT_RED, 3000);
      break;
    case PitchEstimator::CAL_NOT_FLAT:
      Serial.println("event: calibration refused. bot not lying flat");
      flashTitle("Lay bot flat first", TFT_RED, 3000);
      break;
    default:
      break;
  }
}

void startCalibration() {
  if (est.startCalibration()) {
    flashTitle("Calibrating ...", TFT_ORANGE, 0);
    M5.Speaker.tone(1500, 120);
    Serial.println("event: calibration started");
  } else {
    reportCalibration();
  }
}

void nudgeAlpha(float delta) {
  float a = roundf((est.filter.alpha + delta) * 1000.0f) / 1000.0f;
  est.filter.alpha = constrain(a, 0.0f, 1.0f);
  M5.Speaker.tone(delta > 0 ? 2000 : 1000, 40);
  Serial.printf("button: alpha = %.3f\n", est.filter.alpha);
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

  est.subtractBias = false;
  // Start both estimates from the accelerometer's current answer
  float a[3];
  M5.Imu.getAccel(&a[0], &a[1], &a[2]);
  est.begin(a);
  lastRefresh = micros();
  startCalibration();
}

void loop() {
  uint32_t now = millis();
  M5.update();
  tuner.handle();
  statusBar.refresh(now);

  if (M5.BtnB.wasPressed() && !est.calibrating()) startCalibration();

  if (M5.BtnA.wasClicked()) nudgeAlpha(-0.01f);
  if (M5.BtnC.wasClicked()) nudgeAlpha(0.01f);

  if (M5.BtnA.wasHold()) nudgeAlpha(-0.1f);
  if (M5.BtnC.wasHold()) nudgeAlpha(0.1f);

  reportCalibration();
  if (!est.calibrating() && (int32_t) (now - titleBackAt) >= 0 && (titleDirty || est.filter.alpha != shownAlpha)) {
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

    float pitch = est.update(a, g, dt);  

    float row[3] = { est.gyroOnly(), est.accAngle(), pitch };
    tuner.push(now, row);
    gauge.setValue(pitch);  // the screen just displays it
    gauge.setInputs(est.rate(), est.gyroOnly(), est.accForward(a), est.accAngle());

    if (now - lastSerial >= 50) { 
      lastSerial = now;
      // Serial.printf("gyro_only:%.2f,accel:%.2f,pitch:%.2f\n", est.gyroOnly(), est.accAngle(), pitch);
    }
  }

  gauge.refresh(sample, now);  // redraws ~15x a second
}

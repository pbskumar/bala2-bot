/**
A PID based control loop to impart self-balancing.
Comes with a webpage to control:
  * alpha: Complimentary filter proportion
  * kp, ki, kd: PID gains
  * target: target angle at which we want to balance the bot
  * cutoff: Pitch over which the motors shutdown

The page additionally allows to recalibrate the pitch estimation.

Button B can be used to recalibrate (bot lying flat). 
Buttons A, C are unused.
*/

#include <M5Unified.h>
#include <Bala2Common.h>
#include <TuneServer.h>
#include <PidController.h>
#include <secrets.h>


const PitchAxes AXES = {
  /*accFwd*/ 1,
  /*accUp*/ 2,
  /*fwdSign*/ 1.0f,
  /*upSign*/ 1.0f,
  /*gyroAxis*/ 0,
  /*gyroSign*/ 1.0f
};
const uint32_t SAMPLE_US = 5000;  // 100 Hz control loop in micro seconds
const uint32_t SCREEN_MS = 200;    // redraw the numbers 5x a second
const float DRIVE_SIGN = -1.0f;    // leaning forward must drive forward; flip if it's backwards
const float ARM_WINDOW = 10.0f;  // Start only when within this many degrees of the target

// state
PitchEstimator est(AXES);
PidController pid;
Motors motors;
IMUSample sample;

float target = 0;   // Target balance angle
float cutoff = 40;  // deg: |pitch| beyond this = fallen -> motors off
float deadband = 0; // motor command below which wheels don't turn
bool running = false;
float pitch = 0;
uint32_t lastUs = 0, lastSerial = 0;

String where;
bool titleDirty = false;
uint32_t titleBackAt = 0;
bool shownRunning = true;  // forces the first title draw

bool calRequested = false;

class BalancePanel : public TunePanel {
public:
  BalancePanel() {
    setTitle("BALA2 · PID balancing");
    addParam("alpha", &est.filter.alpha, 0.0f, 1.0f, 0.001f);
    addParam("kp", &pid.kp, 0.0f, 100.0f, 0.5f);
    addParam("ki", &pid.ki, 0.0f, 50.0f, 0.1f);
    addParam("kd", &pid.kd, 0.0f, 3.0f, 0.01f);
    addParam("target", &target, -10.0f, 10.0f, 0.1f);
    addParam("cutoff", &cutoff, 10.0f, 90.0f, 1.0f);
    addParam("deadband", &deadband, 0.0f, 400.0f, 5.0f);
    addSeries("target");
    addSeries("pitch");
    addSeries("drive/20");  // motor command scaled down to share the chart
    addSeries("P/20");
    addSeries("I/20");
    addSeries("D/20");
    setChart(-100.0f, 100.0f, "");
    setHighlight(1);
    addAction("Recalibrate");
  }
  void onParamChanged(int) override {
    Serial.printf("param: alpha=%.3f kp=%.1f ki=%.1f kd=%.2f target=%.1f cutoff=%.0f\n",
                  est.filter.alpha, pid.kp, pid.ki, pid.kd, target, cutoff);
  }
  void onAction(int i) override {
    if (i == 0) calRequested = true;
  }
};

BalancePanel panel;
TuneServer tuner(panel);
StatusBar statusBar;
BigNumberScreen screen("Pitch", "pitch, degrees");

// status bar
void showTitle() {
  char buf[40];
  snprintf(buf, sizeof(buf), "%s %s", where.c_str(), running ? "ON" : "OFF");
  statusBar.setTitle(buf, running ? TFT_GREEN : TFT_YELLOW);
  shownRunning = running;
  titleDirty = false;
}

void flashTitle(const char *msg, uint16_t color, uint32_t ms) {
  statusBar.setTitle(msg, color);
  titleBackAt = millis() + ms;
  titleDirty = true;
}

// motor
void stopMotors(const char *why) {
  motors.stop();
  if (running) Serial.printf("event: motors off (%s)\n", why);
  running = false;
  pid.reset();
}

// Calibration
void reportCalibration() {
  switch (est.calResult()) {
    case PitchEstimator::CAL_OK:
      Serial.printf("event: calibrated, gyro bias %.3f d/s\n", est.gyroBias());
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
  if (running) {
    flashTitle("Stop motors first", TFT_RED, 2500);
    return;
  }
  if (est.startCalibration()) {
    flashTitle("Calibrating ...", TFT_ORANGE, 0);
    M5.Speaker.tone(1500, 120);
    Serial.println("event: calibration started");
  } else {
    reportCalibration();
  }
}

// Control Loop
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  motors.stop();  // first thing: whatever was running before, stop it
  Serial.begin(115200);
  M5.Display.fillScreen(TFT_BLACK);
  statusBar.setTitle("Connecting to Wi-Fi...", TFT_WHITE);

  if (!M5.Imu.isEnabled()) {
    statusBar.setTitle("IMU not found!", TFT_RED);
    while (true) delay(100);
  }

  tuner.allowCrossOrigin(true);
  tuner.begin(WIFI_SSID, WIFI_PASS, AP_NAME, AP_PASS, "bala2");
  where = tuner.apMode() ? tuner.address() : String("bala2.local");
  showTitle();

  screen.begin();
  screen.enter();

  pid.outLimit = 1023;  // motor range
  pid.iLimit = 300;
  est.subtractBias = true;    // balancing wants the cleanest gyro
  est.flatToleranceDeg = 10;  // calibrate only when lying flat (90 ± 10 deg)

  float a[3];
  M5.Imu.getAccel(&a[0], &a[1], &a[2]);
  est.begin(a);
  pitch = est.pitch();
  lastUs = micros();

  if (est.startCalibration()) {
    flashTitle("Calibrating ...", TFT_ORANGE, 0);
  } else {
    est.calResult();  // not flat at power-on: skip quietly, press B later. But not required always.
  }

  // Some defaults to start the PID controller
  est.filter.alpha = 0.993f;
  pid.kp = 77;
  pid.ki = 0;
  pid.kd = 0.65f;
}

void loop() {
  uint32_t now = millis();
  M5.update();
  tuner.handle();
  statusBar.refresh(now);

  if (M5.BtnB.wasPressed()) calRequested = true;
  if (calRequested) {
    calRequested = false;
    if (!est.calibrating()) startCalibration();
  }

  reportCalibration();
  if (!est.calibrating() && (int32_t)(now - titleBackAt) >= 0 && (titleDirty || running != shownRunning)) {
    showTitle();
  }

  uint32_t nowUs = micros();
  if (nowUs - lastUs >= SAMPLE_US) {
    float dt = (nowUs - lastUs) * 1e-6f;
    lastUs = nowUs;

    float a[3], g[3];
    M5.Imu.getAccel(&a[0], &a[1], &a[2]);
    M5.Imu.getGyro(&g[0], &g[1], &g[2]);

    for (int i = 0; i < 3; i++) {
      sample.acc[i] = a[i];
      sample.gyro[i] = g[i];
    }
    sample.seq++;

    pitch = est.update(a, g, dt);

    if (!running && !est.calibrating() && fabsf(pitch - target) < ARM_WINDOW) {
      pid.reset();
      running = true;
      Serial.println("event: armed");
    }

    float drive = 0;
    if (running) {
      if (fabsf(pitch) > cutoff || est.calibrating()) {
        stopMotors("fell");
        flashTitle("Fell! Motors off!", TFT_RED, 3000);
      } else {
        float error = target - pitch;
        // float u = pid.update(error, dt);
        // directly use estimated rate 
        float u = pid.update(error, dt, - est.rate());

        drive = DRIVE_SIGN * u;
        if (fabsf(drive) > 1.0f) drive += copysignf(deadband, drive);  // jump past the dead zone
        drive = clampf(drive, -1023, 1023);
        motors.setSpeed(drive, drive);
      }
    }

    float row[6] = {
      target,
      pitch,
      drive / 20,
      pid.pTerm / 20,
      pid.iTerm / 20,
      pid.dTerm / 20
    };
    tuner.push(now, row);
    screen.setValue(pitch);

    if (now - lastSerial >= 500) {
      lastSerial = now;
      Serial.printf("pitch:%.2f,target:%.2f,drive:%.0f\n", pitch, target, drive);
    }
  }

  screen.setColor(running ? TFT_GREEN : TFT_WHITE);
  screen.refresh(sample, now);
}

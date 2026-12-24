#pragma once
#include <math.h>
#include <stdint.h>
#include "ComplementaryFilter.h"
#include "MathUtil.h"

struct PitchAxes {
  int   accFwd;    // accel axis that changes when tilting forward/back
  int   accUp;     // accel axis that reads ~1 g when upright
  float fwdSign;   // -1 flips it
  float upSign;
  int   gyroAxis;  // gyro axis around the wheel axle
  float gyroSign;
};

class PitchEstimator {
  public:
    enum CalResult {
        CAN_NONE,
        CAL_OK,
        CAL_MOVED,
        CAL_NOT_FLAT
    };

    ComplementaryFilter filter;
    bool subtractBias = true;
    float flatToleranceDeg = 5.0f;
    float calMaxSd = 2.0f;
    uint32_t calSamples = 200;

    explicit PitchEstimator(const PitchAxes &axes) : ax_(axes) { }

    void begin(const float a[3]) {
        accAngle_ = accPitch(a);
        gyroOnly_ = pitch_ = accAngle_;
        filter.reset(accAngle_);
    }

    float update(const float a[3], const float g[3], float dt) {
        accAngle_ = accPitch(a);
        float raw = g[ax_.gyroAxis];
        if (calibrating_) calibrateStep(raw);
        rate_ = ax_.gyroSign * (subtractBias ? raw - gyroBias_ : raw);
        gyroOnly_ += rate_ * dt;
        pitch_ = filter.update(rate_, accAngle_, dt);
        return pitch_;
    }

    bool startCalibration() {
        if (flatToleranceDeg > 0 && !isFlat(accAngle_)) {
            result_ = CAL_NOT_FLAT;
            return false;
        }
        calibrating_ = true;
        count_ = 0;
        sum_ = sumSq_ = accSum_ = 0;
        return true;
    }

    bool calibrating() const { return calibrating_; }

    CalResult calResult() {
        CalResult r = result_;
        result_ = CAN_NONE;
        return r;
    }

    float pitch()       const { return pitch_; }
    float accAngle()    const { return accAngle_; }
    float gyroOnly()    const { return gyroOnly_; }
    float rate()        const { return rate_; }
    float gyroBias()    const { return gyroBias_; }
    
    float accForward(const float a[3]) const {
        return ax_.fwdSign * a[ax_.accFwd];
    }

  private:
    PitchAxes ax_;
    float accAngle_ = 0, gyroOnly_ = 0, pitch_ = 0, rate_ = 0, gyroBias_ = 0;
    bool calibrating_ = false;
    CalResult result_ = CAN_NONE;
    uint32_t count_ = 0;
    double sum_ = 0, sumSq_ = 0, accSum_ = 0;

    float accPitch(const float a[3]) const {
      return atan2f(ax_.fwdSign * a[ax_.accFwd], ax_.upSign * a[ax_.accUp]) * RAD_TO_DEG;
    }

    bool isFlat(float angle) const {
      return fabsf(fabsf(angle) - 90.0f) <= flatToleranceDeg;
    }

    void calibrateStep(float raw) {
        // Throw error if not in calibration mode. Or do nothing?
        // What is the error handling strategy in robotics?
        sum_ += raw;
        sumSq_ += (double) raw * raw;
        accSum_ += accAngle_;

        if (++count_ < calSamples) return;

        calibrating_ = false;
        double mean = sum_ / count_;
        double sd = sqrt(fmax(0.0, sumSq_ / count_ - mean * mean));
        float angle = (float) (accSum_ / count_);

        if (sd > calMaxSd) {
            result_ = CAL_MOVED;
            return;
        }

        if (flatToleranceDeg > 0 && !isFlat(angle)) {
            result_ = CAL_NOT_FLAT;
            return;
        }

        gyroBias_ = (float) mean;
        gyroOnly_ = angle;
        filter.reset(angle);
        result_ = CAL_OK;
    }
};
#pragma once
#include <math.h>

class ComplementaryFilter {
  public:
    // 1.0 -> gyro only
    // 0.0 -> accel only
    float alpha = 0.98f;

    void reset(float angle) { angle_ = angle; }

    float update(float gyroRate, float accAngle, float dt) {
      angle_ = alpha * (angle_ + gyroRate * dt) + (1.0f - alpha) * accAngle;
      return angle_;
    }

    float angle() const { return angle_; }

    // time to pull back 63% of gyro error
    float timeConstant(float dt) const {
      return (alpha >= 1.0f ) ? INFINITY : alpha * dt / (1.0f - alpha);
    }

  private:
    float angle_ = 0.0f;
};
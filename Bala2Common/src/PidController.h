#pragma once
#include "Mathutil.h"

class PidController {
  public:
    float kp = 0, ki = 0, kd = 0;
    float outLimit = 1023;
    float iLimit = 1023;
    float pTerm = 0, iTerm = 0, dTerm = 0, output = 0;

    float update(float error, float dt) {
        float rate = 0;
        if (!first_ && dt > 0) rate = (error - prevErr) / dt;
        return update(error, dt, rate);
    }

    float update(float error, float dt, float errorRate) {
      prevErr = error;
      first_ = false;
      return compute(error, dt, errorRate);
    }

    void reset() {
        prevErr = 0;
        first_ = true;
        pTerm = 0;
        iTerm = 0;
        dTerm = 0;
        output = 0;
    }

  private:
    bool first_ = false;
    float prevErr = 0;

    float compute(float error, float dt, float rate) {
        pTerm = kp * error;
        iTerm = ki * error * dt;
        iTerm = constrain(iTerm, -iLimit, iLimit);
        dTerm = kd * rate;
        output = constrain(pTerm + iTerm + dTerm, -outLimit, outLimit);
        return output;
    }
};
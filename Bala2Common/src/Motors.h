#pragma once
#include <M5Unified.h>
#include "MathUtil.h"

class Motors {
  public:
    float leftSign = 1.0f, rightSign = 1.0f;   // flip so that + = forward on each wheel

  // Returns false if the I2C write failed (base not answering).
    bool setSpeed(float left, float right) {
      int16_t l = toCmd(leftSign * left);
      int16_t r = toCmd(rightSign * right);
      uint8_t buf[4] = {
        (uint8_t)(l >> 8), (uint8_t)(l & 0xFF),   // big-endian: high byte first
        (uint8_t)(r >> 8), (uint8_t)(r & 0xFF),
      };
      return M5.In_I2C.writeRegister(ADDR, REG_SPEED, buf, sizeof(buf), FREQ);
    }

    bool stop() { return setSpeed(0, 0); }

  private:
    static constexpr uint8_t  ADDR      = 0x3A;
    static constexpr uint8_t  REG_SPEED = 0x00;
    static constexpr uint32_t FREQ      = 100000;

    static int16_t toCmd(float v) {
        return (int16_t)lroundf(clampf(v, -1023.0f, 1023.0f));
    }
};
#pragma once
#include <math.h> 

static inline float clampf(float v, float lo, float hi) { 
  return fminf(fmaxf(v, lo), hi); 
}
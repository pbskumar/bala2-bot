#pragma once
#include <math.h> 

#ifndef RAD_TO_DEG
#define RAD_TO_DEG 57.295779513082320876798154814105
#endif

static inline float clampf(float v, float lo, float hi) { 
  return fminf(fmaxf(v, lo), hi); 
}
#ifndef VECTOR_H
#define VECTOR_H

#include "types.h"

typedef union {
  struct {
    f32 x;
    f32 y;
  };
  f32 e[2];
} Vec2;

#endif

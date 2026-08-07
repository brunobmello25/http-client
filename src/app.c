
#include "app.h"

void app_update_and_render(AppBackbuffer *backbuffer) {
  for (i32 y = 0; y < backbuffer->height; y++) {
    for (i32 x = 0; x < backbuffer->width; x++) {
      u32 *pixel = (u32 *)backbuffer->pixels + y * backbuffer->width + x;
      *pixel = 0xFF000000 | ((x * 255 / backbuffer->width) << 16) |
               ((y * 255 / backbuffer->height) << 8);
    }
  }
}

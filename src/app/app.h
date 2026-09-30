#ifndef APP_H
#define APP_H

#include "../base/base_core.h"
#include "clay.h"

typedef struct {
} AppState;

Clay_RenderCommandArray app_update_and_render(AppState *app_state, f32 dt,
											  i32 width, i32 height);

#endif

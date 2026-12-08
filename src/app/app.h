#ifndef APP_H
#define APP_H

#include "base/base_math.h"
#include "base/base_arena.h"

#define FONT_ID_BODY_REGULAR 0
typedef enum {
	FontID_BodyRegular,
} FontID;

typedef enum {
	RC_Rectangle,
	RC_Text
} RenderCommandType;

typedef struct {
	RenderCommandType type;
	Vec2 pos;
	Vec2 size;
	u16 font_id;
	Color32 color;
	char *cstr;
} RenderCommand;

typedef struct RenderBlock RenderBlock;
struct RenderBlock {
	RenderCommand commands[256];
	i32 command_count;
	RenderBlock* next_block;
};

typedef struct {
	RenderBlock* first_render_block;
} RenderState;

typedef struct {
	b32 is_initialized;

	Arena* render_arena;

	RenderState render_state;
} AppState;

#define APP_LOOP(name) \
	void name(AppState* state)
typedef APP_LOOP(app_loop_fn);
extern APP_LOOP(app_loop);

#endif

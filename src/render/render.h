#ifndef RENDER_H
#define RENDER_H

#include "base/base_math.h"
#include "base/base_arena.h"
#include "base/base_string.h"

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
	String text;
} RenderCommand;

typedef struct RenderBlock RenderBlock;
struct RenderBlock {
	RenderCommand commands[256];
	i32 command_count;
	RenderBlock* next_block;
};

typedef struct {
	RenderBlock* first_render_block;
	Arena* arena;
} RenderState;

void render_push(RenderState* render_state, RenderCommand command);

#endif

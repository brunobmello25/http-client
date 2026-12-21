#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_string.h"
#include "app/app.h"
#include "input/input.h"

#include <raylib.h>
#include <dlfcn.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>

#define LIBPATH "./app.so"

Font font_body_regular = {0};

typedef struct {
	struct timespec last_modtime;
	app_loop_fn* app_loop;
	void* gamelib;
} AppLib;

struct timespec get_file_timestamp(const char* path) {
	struct timespec result = {0};

	struct stat filestat;
	if(stat(path, &filestat) == 0) {
		result = filestat.st_mtim;
	}

	return result;
}

b32 timespec_eq(struct timespec a, struct timespec b) {
	return a.tv_sec == b.tv_sec && a.tv_nsec == b.tv_nsec;
}

void load_app(AppLib* lib) {
	if(lib->gamelib) {
		dlclose(lib->gamelib);
		lib->app_loop = NULL;
	}

	lib->gamelib = dlopen(LIBPATH, RTLD_NOW | RTLD_LOCAL);
	if(!lib->gamelib) {
		fprintf(stderr, "DLOPEN ERR: %s\n", dlerror());
	}
	Assert(lib->gamelib);
	*(void**)(&lib->app_loop) = dlsym(lib->gamelib, "app_loop");
	Assert(lib->app_loop);
}

void reload_app(AppLib* lib, AppState* state) {
	if(!timespec_eq(get_file_timestamp(LIBPATH), lib->last_modtime)) {
		load_app(lib);
	}
}

Color to_raylib_color(Color32 c) {
	return (Color){c.r, c.g, c.b, c.a};
}

Font get_font(FontID id) {
	Font result = {0};
	switch(id) {
		case FontID_BodyRegular: { result = font_body_regular; } break;
		default: Assert(!"UNREACHABLE"); break;
	}
	return result;
}

static const int key_map[Key_COUNT] = {
	[Key_Backspace] = KEY_BACKSPACE,
	[Key_Delete]    = KEY_DELETE,
	[Key_Enter]     = KEY_ENTER,
	[Key_Tab]       = KEY_TAB,
	[Key_Escape]    = KEY_ESCAPE,
	[Key_Left]      = KEY_LEFT,
	[Key_Right]     = KEY_RIGHT,
	[Key_Up]        = KEY_UP,
	[Key_Down]      = KEY_DOWN,
	[Key_Home]      = KEY_HOME,
	[Key_End]       = KEY_END,
	[Key_A]         = KEY_A,
};

void gather_input(AppInput* input) {
	Vector2 mousepos = GetMousePosition();
	Vector2 mousewheel = GetMouseWheelMoveV();

	input->mouse_pos = (Vec2){mousepos.x, mousepos.y};
	input->scroll = (Vec2){mousewheel.x, mousewheel.y};
	input->mouse[MouseBtn_Left].down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
	input->mouse[MouseBtn_Left].pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
	input->mouse[MouseBtn_Left].released = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
	input->mouse[MouseBtn_Left].repeated = false;
	input->mouse[MouseBtn_Right].down = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
	input->mouse[MouseBtn_Right].pressed = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
	input->mouse[MouseBtn_Right].released = IsMouseButtonReleased(MOUSE_BUTTON_RIGHT);
	input->mouse[MouseBtn_Right].repeated = false;

	for(i32 k = 0; k < Key_COUNT; k++) {
		ButtonState* b = input->keys + k;
		b->down     = IsKeyDown(key_map[k]);
		b->pressed  = IsKeyPressed(key_map[k]);
		b->released = IsKeyReleased(key_map[k]);
		b->repeated = IsKeyPressedRepeat(key_map[k]);
	}

	{
		// NOTE: this is a fix for something that i've only
		// noticed on my qmk keyboard, where pressing backspace
		// (which also happens to be the layer modifier hold key)
		// too fast makes it not register sometimes
		int k;
		while((k = GetKeyPressed()) != 0) {
			for(i32 i = 0; i < Key_COUNT; i++) {
				if(key_map[i] != k) continue;

				ButtonState* b = input->keys + i;
				b->pressed = true;
				if(!b->down) b->released = true;
			}
		}
	}

	// mod keys
	{
		input->mods.shift = IsKeyDown(KEY_LEFT_SHIFT);
		input->mods.Alt = IsKeyDown(KEY_LEFT_ALT);
		input->mods.Ctrl = IsKeyDown(KEY_LEFT_CONTROL);
	}

	input->text_count = 0;
	int c;
	while(input->text_count < INPUT_TEXT_MAX && (c = GetCharPressed()) != 0) {
		input->text[input->text_count++] = (u32)c;
	}
}

PLATFORM_MEASURE_TEXT(platform_raylib_measure_text) {
	Temp temp = TempBegin(arena);

	Font font = get_font(fontid);
	char* cstr = string_to_cstr(arena, text);
	Vector2 measurement = MeasureTextEx(font, cstr, font_size, 0);

	Vec2 result = {
		.x = measurement.x,
		.y = measurement.y,
	};

	TempEnd(temp);

	return result;
}

int main(void) {
	SetConfigFlags(FLAG_WINDOW_RESIZABLE);
	InitWindow(900, 600, "HTTP Client");

	AppLib applib = {0};
	load_app(&applib);

	Arena *permanent_arena = ArenaAlloc(MB(8));
	Arena *render_arena = ArenaAlloc(MB(8));
	AppState* appstate = PushStruct(permanent_arena, AppState);
	appstate->render_arena = render_arena;
	appstate->permanent_arena = permanent_arena;
	appstate->platform.measure_text = platform_raylib_measure_text;

	AppInput appinput = {0};

	// TODO: maybe work on an asset system with hot reload and binary embeding for production
	font_body_regular = LoadFont("assets/Quicksand-Semibold.ttf");

	while (!WindowShouldClose()) {
		reload_app(&applib, appstate);

		gather_input(&appinput);
		appstate->window_width = GetScreenWidth();
		appstate->window_height = GetScreenHeight();
		appstate->input = appinput;
		applib.app_loop(appstate);

		BeginDrawing();
		ClearBackground(MAGENTA);

		for(RenderBlock* block = appstate->render->first_render_block; block; block = block->next_block) {
			for(i32 i = 0; i < block->command_count; i++) {
				RenderCommand* cmd = block->commands + i;

				switch (cmd->type) {
				case RC_Rectangle: {
					DrawRectangle(cmd->pos.x, cmd->pos.y, cmd->size.x, cmd->size.y, to_raylib_color(cmd->color));
				} break;
				case RC_Text: {
					char* cstr = string_to_cstr(appstate->render_arena, cmd->text);
					DrawTextPro(get_font(cmd->font_id), cstr, (Vector2){cmd->pos.x, cmd->pos.y}, (Vector2){0,0}, 0, cmd->size.x, 0, to_raylib_color(cmd->color));
				} break;
				}
				}
		}
		EndDrawing();

		{ // TODO: pensar em alguma forma de não precisar fazer esse 0 além de zerar a arena
			appstate->render->first_render_block = 0;
			ArenaClear(appstate->render_arena);
		}
	}

	return 0;
}

#include "base/base_arena.c"
#include "base/base_utf8.c"
#include "base/base_string.c"
#include "base/base_math.c"
#include "os/os_core_linux.c"

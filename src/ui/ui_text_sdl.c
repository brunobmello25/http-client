
#include "ui_text.h"

#include <SDL3_ttf/SDL_ttf.h>

struct UI_TextLayout {
	TTF_Text *text;
	f32 wrap_width;
	f32 font_size;
};

UI_TextLayout *create(Arena *arena, String text, i32 font_size, f32 wrap_width) {
	UI_TextLayout *layout = PushStruct(arena, UI_TextLayout);
	layout->wrap_width = wrap_width;
	layout->font_size = font_size;
}

#include "app.h"
#include "clay.h"

#include "../base/base_core.h"
#include "../ui/ui_components.h"

#define UI_FONT 0

static const Clay_Color UI_BG_PRIMARY = { 255, 255, 255, 255 };
static const Clay_Color UI_BG_SECONDARY = { 245, 246, 248, 255 };
static const Clay_Color UI_BG_ACTIVE = { 238, 238, 255, 255 };
static const Clay_Color UI_BG_ACTIVE_HOVERED = { 220, 220, 245, 255 };
static const Clay_Color UI_BG_ACTIVE_SELECTED = { 200, 200, 230, 255 };
static const Clay_Color UI_BORDER = { 221, 225, 231, 255 };
static const Clay_Color UI_TEXT_PRIMARY = { 23, 26, 33, 255 };
static const i32 UI_BORDER_WIDTH = 2;

typedef struct {
	i32 clicked, hovered;
} UI_Comm;
UI_Comm comm(Clay_ElementId id) {
	UI_Comm result = { 0 };
	result.hovered = Clay_PointerOver(id);
	result.clicked =
	result.hovered && Clay_GetPointerState().state == CLAY_POINTER_DATA_PRESSED_THIS_FRAME;
	return result;
}

void NavbarButton(AppState *s, Clay_String name, UI_Tab tab) {

	Clay_ElementId id = CLAY_SID(name);
	UI_Comm c = comm(id);

	Clay_Color bg = UI_BG_ACTIVE;
	if (s->active_tab == tab)
		bg = UI_BG_ACTIVE_SELECTED;
	else if (c.hovered)
		bg = UI_BG_ACTIVE_HOVERED;

	if (c.clicked) {
		if (s->active_tab != tab)
			s->active_tab = tab;
		else
			s->active_tab = UI_TAB_NONE;
	}

	CLAY(id, { .backgroundColor = bg, .layout = { .padding = CLAY_PADDING_ALL(10) } }) {
		CLAY_TEXT(name, { .textColor = UI_TEXT_PRIMARY, .fontSize = 10 });
	}
}

Clay_RenderCommandArray app_update_and_render(AppState *s, f32 dt, i32 width, i32 height) {
	Clay_Sizing sizing_expand = {
		.width = CLAY_SIZING_GROW(),
		.height = CLAY_SIZING_GROW(),
	};

	Clay_BeginLayout();

	CLAY(CLAY_ID("AppContainer"),
	{
		.backgroundColor = UI_BG_PRIMARY,
		.layout = { .sizing = sizing_expand, .layoutDirection = CLAY_TOP_TO_BOTTOM },
	}) {
		CLAY(CLAY_ID("TopBar"), { 
				.layout = { 
					.sizing = { .width = CLAY_SIZING_GROW(), .height = CLAY_SIZING_FIT(), }, 
					.padding=CLAY_PADDING_ALL(8),
				}, 
				.border = { .color = UI_BORDER, .width = {.bottom = 2} }
			}) {
			CLAY_TEXT(CLAY_STRING("HTTP Client"),
			{
				.fontSize = 16,
				.textColor = UI_TEXT_PRIMARY,
			});
		}

		CLAY(CLAY_ID("MainContainer"),
		{
			.layout = { .sizing = sizing_expand },
			.backgroundColor = UI_BG_SECONDARY,
		}) {
			CLAY(CLAY_ID("NavBar"),
			{
				.backgroundColor = UI_BG_SECONDARY,
				.layout = {
					.childGap = 8,
					.sizing = { .width = CLAY_SIZING_FIT(), .height = CLAY_SIZING_GROW() },
					.layoutDirection = CLAY_TOP_TO_BOTTOM,
					.padding = CLAY_PADDING_ALL(8),
					.childAlignment = {
						.x = CLAY_ALIGN_X_CENTER,
					},
				},
				.border = {
				.color=UI_BORDER,
				.width={ .right = UI_BORDER_WIDTH },
				},
			}) {
				NavbarButton(s, CLAY_STRING("Requests"), UI_TAB_REQUESTS);

				NavbarButton(s, CLAY_STRING("Environments"), UI_TAB_ENVIRONMENTS);
			}

			CLAY(CLAY_ID("MainContent"),
			{
				.layout = { .sizing = sizing_expand, },
				.backgroundColor = UI_BG_SECONDARY,
			}) {
				switch (s->active_tab) {
				case UI_TAB_REQUESTS: {
					CLAY_TEXT(
					CLAY_STRING("requests"), { .fontSize = 16, .textColor = UI_TEXT_PRIMARY });
					TextInput({});
				} break;
				case UI_TAB_ENVIRONMENTS: {
					CLAY_TEXT(
					CLAY_STRING("environments"), { .fontSize = 16, .textColor = UI_TEXT_PRIMARY });
				} break;
				default:
					break;
				}
			}
		}
	}

	Clay_RenderCommandArray render_commands = Clay_EndLayout(dt);
	return render_commands;
}

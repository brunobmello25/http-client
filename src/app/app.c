#include "app.h"
#include "../base/base_core.h"
#include "clay.h"

#define UI_FONT 0

static const Clay_Color UI_BG = {24, 23, 28, 255};
static const Clay_Color UI_PANEL = {32, 31, 37, 255};
static const Clay_Color UI_PANEL_ALT = {40, 39, 47, 255};
static const Clay_Color UI_ELEVATED = {47, 46, 55, 255};
static const Clay_Color UI_BORDER = {56, 55, 65, 255};
static const Clay_Color UI_BORDER_SOFT = {44, 43, 52, 255};
static const Clay_Color UI_TEXT = {233, 231, 238, 255};
static const Clay_Color UI_TEXT_DIM = {158, 155, 168, 255};
static const Clay_Color UI_TEXT_MUTED = {108, 105, 119, 255};
static const Clay_Color UI_ACCENT = {242, 145, 64, 255};
static const Clay_Color UI_GREEN = {86, 190, 128, 255};
static const Clay_Color UI_BLUE = {96, 156, 236, 255};
static const Clay_Color UI_YELLOW = {224, 178, 74, 255};
static const Clay_Color UI_RED = {224, 92, 92, 255};
static const Clay_Color UI_PURPLE = {168, 130, 240, 255};
static const Clay_Color UI_TRANSPARENT = {0, 0, 0, 0};
static const Clay_Color UI_GREEN_BG = {26, 52, 38, 255};
static const Clay_Color UI_GREEN_BORDER = {52, 110, 78, 255};

static Clay_TextElementConfig ui_text(u16 size, Clay_Color color) {
	return (Clay_TextElementConfig){
		.textColor = color, .fontId = UI_FONT, .fontSize = size};
}

static void ui_dot(Clay_Color color, f32 size) {
	CLAY_AUTO_ID({.backgroundColor = color,
				  .cornerRadius = CLAY_CORNER_RADIUS(size / 2.0f),
				  .layout = {.sizing = {.width = CLAY_SIZING_FIXED(size),
										.height = CLAY_SIZING_FIXED(size)}}}) {}
}

static void ui_folder(Clay_String name, Clay_Color color, bool expanded) {
	CLAY_AUTO_ID({.layout = {.sizing = {.width = CLAY_SIZING_GROW(),
										.height = CLAY_SIZING_FIXED(30)},
							 .padding = {8, 6, 0, 0},
							 .childGap = 8,
							 .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}}}) {
		CLAY_AUTO_ID({.layout = {.sizing = {.width = CLAY_SIZING_FIXED(10)}}}) {
			CLAY_TEXT(expanded ? CLAY_STRING("v") : CLAY_STRING(">"),
					  ui_text(10, UI_TEXT_MUTED));
		}
		CLAY_AUTO_ID(
			{.backgroundColor = color,
			 .cornerRadius = CLAY_CORNER_RADIUS(4),
			 .layout = {.sizing = {.width = CLAY_SIZING_FIXED(14),
								   .height = CLAY_SIZING_FIXED(14)}}}) {}
		CLAY_TEXT(name, ui_text(13, UI_TEXT));
	}
}

static void ui_request_item(Clay_String name, Clay_Color method_color,
							bool active) {
	CLAY_AUTO_ID({.backgroundColor = active ? UI_PANEL_ALT : UI_TRANSPARENT,
				  .cornerRadius = CLAY_CORNER_RADIUS(6),
				  .border = {.color = active ? UI_ACCENT : UI_TRANSPARENT,
							 .width = {.left = 2}},
				  .layout = {.sizing = {.width = CLAY_SIZING_GROW(),
										.height = CLAY_SIZING_FIXED(30)},
							 .padding = {10, 8, 0, 0},
							 .childGap = 9,
							 .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}}}) {
		ui_dot(method_color, 6);
		CLAY_AUTO_ID({.layout = {.sizing = {.width = CLAY_SIZING_GROW()}}}) {
			CLAY_TEXT(name, ui_text(13, active ? UI_TEXT : UI_TEXT_DIM));
		}
	}
}

static void ui_tab(Clay_String label, bool active) {
	CLAY_AUTO_ID({.layout = {.sizing = {.height = CLAY_SIZING_GROW()},
							 .layoutDirection = CLAY_TOP_TO_BOTTOM,
							 .childGap = 8,
							 .childAlignment = {.y = CLAY_ALIGN_Y_BOTTOM}}}) {
		CLAY_TEXT(label, ui_text(13, active ? UI_TEXT : UI_TEXT_DIM));
		CLAY_AUTO_ID({.backgroundColor = active ? UI_ACCENT : UI_TRANSPARENT,
					  .layout = {.sizing = {.width = CLAY_SIZING_GROW(),
											.height = CLAY_SIZING_FIXED(2)}}}) {
		}
	}
}

static void ui_param_row(Clay_String key, Clay_String value, bool enabled) {
	CLAY_AUTO_ID({.border = {.color = UI_BORDER_SOFT, .width = {.bottom = 1}},
				  .layout = {.sizing = {.width = CLAY_SIZING_GROW(),
										.height = CLAY_SIZING_FIXED(36)},
							 .padding = {6, 6, 0, 0},
							 .childGap = 12,
							 .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}}}) {
		CLAY_AUTO_ID(
			{.backgroundColor = enabled ? UI_ACCENT : UI_PANEL_ALT,
			 .cornerRadius = CLAY_CORNER_RADIUS(4),
			 .border = {.color = enabled ? UI_ACCENT : UI_BORDER,
						.width = {1, 1, 1, 1}},
			 .layout = {.sizing = {.width = CLAY_SIZING_FIXED(16),
								   .height = CLAY_SIZING_FIXED(16)}}}) {}
		CLAY_AUTO_ID(
			{.layout = {.sizing = {.width = CLAY_SIZING_PERCENT(0.32f)}}}) {
			CLAY_TEXT(key, ui_text(13, UI_TEXT));
		}
		CLAY_AUTO_ID({.layout = {.sizing = {.width = CLAY_SIZING_GROW()}}}) {
			CLAY_TEXT(value,
					  ui_text(13, enabled ? UI_TEXT_DIM : UI_TEXT_MUTED));
		}
		CLAY_AUTO_ID(
			{.layout = {.sizing = {.width = CLAY_SIZING_FIXED(18)},
						.childAlignment = {.x = CLAY_ALIGN_X_CENTER}}}) {
			CLAY_TEXT(CLAY_STRING("x"), ui_text(12, UI_TEXT_MUTED));
		}
	}
}

typedef struct {
	Clay_String text;
	Clay_Color color;
} UiSpan;

#define UI_SPAN(text, color) ((UiSpan){CLAY_STRING(text), color})

static void ui_code_gutter(Clay_String number) {
	CLAY_AUTO_ID({.layout = {.sizing = {.width = CLAY_SIZING_FIXED(26)}}}) {
		CLAY_TEXT(number, ui_text(12, UI_TEXT_MUTED));
	}
}

static void ui_code_line(Clay_String number, UiSpan *spans, int count) {
	CLAY_AUTO_ID(
		{.layout = {.sizing = {.width = CLAY_SIZING_GROW()}, .childGap = 12}}) {
		ui_code_gutter(number);
		CLAY_AUTO_ID({.layout = {.sizing = {.width = CLAY_SIZING_GROW()},
								 .childGap = 0}}) {
			for (int i = 0; i < count; i++) {
				CLAY_TEXT(spans[i].text, ui_text(12, spans[i].color));
			}
		}
	}
}

Clay_RenderCommandArray app_update_and_render(AppState *app_state, f32 dt,
											  i32 width, i32 height) {
	Clay_Sizing layout_expand = {
		.width = CLAY_SIZING_GROW(),
		.height = CLAY_SIZING_GROW(),
	};

	Clay_BeginLayout();
	CLAY(CLAY_ID("OuterContainer"),
		 {.backgroundColor = UI_BG,
		  .layout = {.sizing = layout_expand,
					 .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {

		CLAY(CLAY_ID("TitleBar"),
			 {.backgroundColor = UI_PANEL,
			  .border = {.color = UI_BORDER, .width = {.bottom = 1}},
			  .layout = {.sizing = {.width = CLAY_SIZING_GROW(),
									.height = CLAY_SIZING_FIXED(46)},
						 .padding = {14, 14, 0, 0},
						 .childGap = 10,
						 .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}}}) {
			CLAY(CLAY_ID("Logo"),
				 {.backgroundColor = UI_ACCENT,
				  .cornerRadius = CLAY_CORNER_RADIUS(6),
				  .layout = {.sizing = {.width = CLAY_SIZING_FIXED(22),
										.height = CLAY_SIZING_FIXED(22)},
							 .childAlignment = {CLAY_ALIGN_X_CENTER,
												CLAY_ALIGN_Y_CENTER}}}) {
				CLAY_TEXT(CLAY_STRING("H"), ui_text(13, UI_BG));
			}
			CLAY_TEXT(CLAY_STRING("HTTP Client"), ui_text(14, UI_TEXT));
			CLAY_TEXT(CLAY_STRING("/"), ui_text(14, UI_TEXT_MUTED));
			CLAY_TEXT(CLAY_STRING("My Workspace"), ui_text(13, UI_TEXT_DIM));

			CLAY(CLAY_ID("TitleSpacer"),
				 {.layout = {.sizing = {.width = CLAY_SIZING_GROW()}}}) {}

			CLAY(CLAY_ID("EnvPill"),
				 {.backgroundColor = UI_PANEL_ALT,
				  .cornerRadius = CLAY_CORNER_RADIUS(6),
				  .border = {.color = UI_BORDER, .width = {1, 1, 1, 1}},
				  .layout = {.sizing = {.height = CLAY_SIZING_FIXED(28)},
							 .padding = {10, 10, 0, 0},
							 .childGap = 8,
							 .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}}}) {
				ui_dot(UI_YELLOW, 6);
				CLAY_TEXT(CLAY_STRING("No Environment"),
						  ui_text(12, UI_TEXT_DIM));
				CLAY_TEXT(CLAY_STRING("v"), ui_text(10, UI_TEXT_MUTED));
			}

			CLAY(CLAY_ID("SettingsBtn"),
				 {.backgroundColor = UI_PANEL_ALT,
				  .cornerRadius = CLAY_CORNER_RADIUS(6),
				  .border = {.color = UI_BORDER, .width = {1, 1, 1, 1}},
				  .layout = {.sizing = {.width = CLAY_SIZING_FIXED(28),
										.height = CLAY_SIZING_FIXED(28)},
							 .childAlignment = {CLAY_ALIGN_X_CENTER,
												CLAY_ALIGN_Y_CENTER}}}) {
				CLAY_TEXT(CLAY_STRING("*"), ui_text(13, UI_TEXT_DIM));
			}
		}

		CLAY(CLAY_ID("Body"), {.layout = {.sizing = layout_expand,
										  .layoutDirection = CLAY_LEFT_TO_RIGHT,
										  .childGap = 0}}) {

			CLAY(CLAY_ID("Sidebar"),
				 {.backgroundColor = UI_PANEL,
				  .border = {.color = UI_BORDER, .width = {.right = 1}},
				  .layout = {.sizing = {.width = CLAY_SIZING_FIXED(252),
										.height = CLAY_SIZING_GROW()},
							 .padding = {12, 12, 14, 12},
							 .childGap = 6,
							 .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {

				CLAY(CLAY_ID("CollectionHeader"),
					 {.layout = {
						  .sizing = {.width = CLAY_SIZING_GROW()},
						  .padding = {2, 2, 0, 10},
						  .childGap = 8,
						  .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}}}) {
					CLAY_TEXT(CLAY_STRING("COLLECTION"),
							  {.textColor = UI_TEXT_MUTED,
							   .fontId = UI_FONT,
							   .fontSize = 11,
							   .letterSpacing = 1});
					CLAY(
						CLAY_ID("CollectionSpacer"),
						{.layout = {.sizing = {.width = CLAY_SIZING_GROW()}}}) {
					}
					CLAY_TEXT(CLAY_STRING("+"), ui_text(15, UI_ACCENT));
				}

				CLAY(
					CLAY_ID("SearchBox"),
					{.backgroundColor = UI_PANEL_ALT,
					 .cornerRadius = CLAY_CORNER_RADIUS(6),
					 .border = {.color = UI_BORDER_SOFT, .width = {1, 1, 1, 1}},
					 .layout = {
						 .sizing = {.width = CLAY_SIZING_GROW(),
									.height = CLAY_SIZING_FIXED(30)},
						 .padding = {10, 10, 0, 0},
						 .childGap = 8,
						 .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}}}) {
					ui_dot(UI_TEXT_MUTED, 7);
					CLAY_TEXT(CLAY_STRING("Search requests"),
							  ui_text(12, UI_TEXT_MUTED));
				}

				CLAY(CLAY_ID("Tree"),
					 {.layout = {.sizing = {.width = CLAY_SIZING_GROW(),
											.height = CLAY_SIZING_GROW()},
								 .padding = {0, 0, 6, 0},
								 .childGap = 2,
								 .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {

					ui_folder(CLAY_STRING("Auth"), UI_BLUE, true);
					CLAY(CLAY_ID("AuthChildren"),
						 {.layout = {.sizing = {.width = CLAY_SIZING_GROW()},
									 .padding = {14, 0, 0, 0},
									 .childGap = 2,
									 .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {
						ui_request_item(CLAY_STRING("Login"), UI_GREEN, false);
						ui_request_item(CLAY_STRING("Refresh Token"), UI_YELLOW,
										false);
					}

					ui_folder(CLAY_STRING("Users"), UI_PURPLE, true);
					CLAY(CLAY_ID("UsersChildren"),
						 {.layout = {.sizing = {.width = CLAY_SIZING_GROW()},
									 .padding = {14, 0, 0, 0},
									 .childGap = 2,
									 .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {
						ui_request_item(CLAY_STRING("Get All Users"), UI_GREEN,
										true);
						ui_request_item(CLAY_STRING("Create User"), UI_YELLOW,
										false);
						ui_request_item(CLAY_STRING("Delete User"), UI_RED,
										false);
					}

					ui_folder(CLAY_STRING("Health"), UI_GREEN, false);
				}

				CLAY(CLAY_ID("NewRequestBtn"),
					 {.backgroundColor = UI_ACCENT,
					  .cornerRadius = CLAY_CORNER_RADIUS(7),
					  .layout = {.sizing = {.width = CLAY_SIZING_GROW(),
											.height = CLAY_SIZING_FIXED(34)},
								 .childAlignment = {CLAY_ALIGN_X_CENTER,
													CLAY_ALIGN_Y_CENTER}}}) {
					CLAY_TEXT(CLAY_STRING("New Request"), ui_text(13, UI_BG));
				}
			}

			CLAY(CLAY_ID("MainContent"),
				 {.layout = {.sizing = layout_expand,
							 .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {

				CLAY(CLAY_ID("RequestBar"),
					 {.border = {.color = UI_BORDER, .width = {.bottom = 1}},
					  .layout = {
						  .sizing = {.width = CLAY_SIZING_GROW(),
									 .height = CLAY_SIZING_FIXED(58)},
						  .padding = {14, 14, 0, 0},
						  .childGap = 10,
						  .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}}}) {

					CLAY(
						CLAY_ID("MethodChip"),
						{.backgroundColor = UI_PANEL_ALT,
						 .cornerRadius = CLAY_CORNER_RADIUS(6),
						 .border = {.color = UI_BORDER, .width = {1, 1, 1, 1}},
						 .layout = {.sizing = {.width = CLAY_SIZING_FIXED(78),
											   .height = CLAY_SIZING_FIXED(36)},
									.childGap = 6,
									.childAlignment = {CLAY_ALIGN_X_CENTER,
													   CLAY_ALIGN_Y_CENTER}}}) {
						CLAY_TEXT(CLAY_STRING("GET"), ui_text(12, UI_GREEN));
						CLAY_TEXT(CLAY_STRING("v"), ui_text(9, UI_TEXT_MUTED));
					}

					CLAY(CLAY_ID("UrlField"),
						 {.backgroundColor = UI_PANEL_ALT,
						  .cornerRadius = CLAY_CORNER_RADIUS(6),
						  .border = {.color = UI_BORDER, .width = {1, 1, 1, 1}},
						  .layout = {
							  .sizing = {.width = CLAY_SIZING_GROW(),
										 .height = CLAY_SIZING_FIXED(36)},
							  .padding = {12, 12, 0, 0},
							  .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}}}) {
						CLAY_TEXT(
							CLAY_STRING("https://api.example.com/v1/users"),
							ui_text(13, UI_TEXT));
					}

					CLAY(
						CLAY_ID("SendBtn"),
						{.backgroundColor = UI_ACCENT,
						 .cornerRadius = CLAY_CORNER_RADIUS(6),
						 .layout = {.sizing = {.width = CLAY_SIZING_FIXED(86),
											   .height = CLAY_SIZING_FIXED(36)},
									.childAlignment = {CLAY_ALIGN_X_CENTER,
													   CLAY_ALIGN_Y_CENTER}}}) {
						CLAY_TEXT(CLAY_STRING("Send"), ui_text(13, UI_BG));
					}

					CLAY(
						CLAY_ID("SaveBtn"),
						{.backgroundColor = UI_TRANSPARENT,
						 .cornerRadius = CLAY_CORNER_RADIUS(6),
						 .border = {.color = UI_BORDER, .width = {1, 1, 1, 1}},
						 .layout = {.sizing = {.width = CLAY_SIZING_FIXED(64),
											   .height = CLAY_SIZING_FIXED(36)},
									.childAlignment = {CLAY_ALIGN_X_CENTER,
													   CLAY_ALIGN_Y_CENTER}}}) {
						CLAY_TEXT(CLAY_STRING("Save"),
								  ui_text(13, UI_TEXT_DIM));
					}
				}

				CLAY(CLAY_ID("Tabs"),
					 {.border = {.color = UI_BORDER, .width = {.bottom = 1}},
					  .layout = {
						  .sizing = {.width = CLAY_SIZING_GROW(),
									 .height = CLAY_SIZING_FIXED(44)},
						  .padding = {18, 18, 0, 0},
						  .childGap = 24,
						  .layoutDirection = CLAY_LEFT_TO_RIGHT,
						  .childAlignment = {.y = CLAY_ALIGN_Y_BOTTOM}}}) {
					ui_tab(CLAY_STRING("Params"), true);
					ui_tab(CLAY_STRING("Headers"), false);
					ui_tab(CLAY_STRING("Body"), false);
					ui_tab(CLAY_STRING("Auth"), false);
					ui_tab(CLAY_STRING("Script"), false);
				}

				CLAY(CLAY_ID("Content"),
					 {.layout = {.sizing = layout_expand,
								 .padding = {16, 16, 16, 16},
								 .childGap = 14,
								 .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {

					CLAY(CLAY_ID("RequestEditor"),
						 {.backgroundColor = UI_PANEL,
						  .cornerRadius = CLAY_CORNER_RADIUS(8),
						  .border = {.color = UI_BORDER, .width = {1, 1, 1, 1}},
						  .layout = {
							  .sizing = {.width = CLAY_SIZING_GROW(),
										 .height = CLAY_SIZING_GROW(160, 0)},
							  .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {

						CLAY(CLAY_ID("EditorHeader"),
							 {.border = {.color = UI_BORDER_SOFT,
										 .width = {.bottom = 1}},
							  .layout = {
								  .sizing = {.width = CLAY_SIZING_GROW(),
											 .height = CLAY_SIZING_FIXED(42)},
								  .padding = {14, 14, 0, 0},
								  .childGap = 8,
								  .childAlignment = {
									  .y = CLAY_ALIGN_Y_CENTER}}}) {
							CLAY_TEXT(CLAY_STRING("Query Params"),
									  ui_text(13, UI_TEXT));
							CLAY(CLAY_ID("ParamsCount"),
								 {.backgroundColor = UI_ELEVATED,
								  .cornerRadius = CLAY_CORNER_RADIUS(4),
								  .layout = {
									  .sizing = {.height =
													 CLAY_SIZING_FIXED(18)},
									  .padding = {7, 7, 0, 0},
									  .childAlignment = {
										  .y = CLAY_ALIGN_Y_CENTER}}}) {
								CLAY_TEXT(CLAY_STRING("3"),
										  ui_text(11, UI_TEXT_DIM));
							}
							CLAY(CLAY_ID("EditorHeaderSpacer"),
								 {.layout = {
									  .sizing = {.width =
													 CLAY_SIZING_GROW()}}}) {}
							CLAY_TEXT(CLAY_STRING("Bulk Edit"),
									  ui_text(12, UI_TEXT_DIM));
						}

						CLAY(CLAY_ID("ParamsColumnHeader"),
							 {.layout = {
								  .sizing = {.width = CLAY_SIZING_GROW(),
											 .height = CLAY_SIZING_FIXED(28)},
								  .padding = {6, 6, 0, 0},
								  .childGap = 12,
								  .childAlignment = {
									  .y = CLAY_ALIGN_Y_CENTER}}}) {
							CLAY_AUTO_ID(
								{.layout = {
									 .sizing = {.width =
													CLAY_SIZING_FIXED(16)}}}) {}
							CLAY_AUTO_ID(
								{.layout = {
									 .sizing = {.width = CLAY_SIZING_PERCENT(
													0.32f)}}}) {
								CLAY_TEXT(CLAY_STRING("KEY"),
										  {.textColor = UI_TEXT_MUTED,
										   .fontId = UI_FONT,
										   .fontSize = 10,
										   .letterSpacing = 1});
							}
							CLAY_AUTO_ID(
								{.layout = {
									 .sizing = {.width =
													CLAY_SIZING_GROW()}}}) {
								CLAY_TEXT(CLAY_STRING("VALUE"),
										  {.textColor = UI_TEXT_MUTED,
										   .fontId = UI_FONT,
										   .fontSize = 10,
										   .letterSpacing = 1});
							}
							CLAY_AUTO_ID(
								{.layout = {
									 .sizing = {.width =
													CLAY_SIZING_FIXED(18)}}}) {}
						}

						ui_param_row(CLAY_STRING("page"), CLAY_STRING("1"),
									 true);
						ui_param_row(CLAY_STRING("limit"), CLAY_STRING("20"),
									 true);
						ui_param_row(CLAY_STRING("sort"),
									 CLAY_STRING("created_at"), true);
						ui_param_row(CLAY_STRING("include"),
									 CLAY_STRING("profile"), false);
					}

					CLAY(CLAY_ID("Response"),
						 {.backgroundColor = UI_PANEL,
						  .cornerRadius = CLAY_CORNER_RADIUS(8),
						  .border = {.color = UI_BORDER, .width = {1, 1, 1, 1}},
						  .layout = {
							  .sizing = {.width = CLAY_SIZING_GROW(),
										 .height = CLAY_SIZING_GROW(200, 0)},
							  .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {

						CLAY(CLAY_ID("ResponseHeader"),
							 {.border = {.color = UI_BORDER_SOFT,
										 .width = {.bottom = 1}},
							  .layout = {
								  .sizing = {.width = CLAY_SIZING_GROW(),
											 .height = CLAY_SIZING_FIXED(42)},
								  .padding = {14, 14, 0, 0},
								  .childGap = 10,
								  .childAlignment = {
									  .y = CLAY_ALIGN_Y_CENTER}}}) {
							CLAY_TEXT(CLAY_STRING("Response"),
									  ui_text(13, UI_TEXT));
							CLAY(CLAY_ID("StatusChip"),
								 {.backgroundColor = UI_GREEN_BG,
								  .cornerRadius = CLAY_CORNER_RADIUS(5),
								  .border = {.color = UI_GREEN_BORDER,
											 .width = {1, 1, 1, 1}},
								  .layout = {
									  .sizing = {.height =
													 CLAY_SIZING_FIXED(22)},
									  .padding = {8, 8, 0, 0},
									  .childAlignment = {
										  .y = CLAY_ALIGN_Y_CENTER}}}) {
								CLAY_TEXT(CLAY_STRING("200 OK"),
										  ui_text(11, UI_GREEN));
							}
							CLAY(CLAY_ID("ResponseHeaderSpacer"),
								 {.layout = {
									  .sizing = {.width =
													 CLAY_SIZING_GROW()}}}) {}
							CLAY_TEXT(CLAY_STRING("142 ms"),
									  ui_text(12, UI_TEXT_MUTED));
							ui_dot(UI_BORDER, 4);
							CLAY_TEXT(CLAY_STRING("3.1 KB"),
									  ui_text(12, UI_TEXT_MUTED));
						}

						CLAY(CLAY_ID("ResponseBody"),
							 {.layout = {.sizing = {.width = CLAY_SIZING_GROW(),
													.height =
														CLAY_SIZING_GROW()},
										 .padding = {16, 16, 14, 14},
										 .childGap = 3,
										 .layoutDirection = CLAY_TOP_TO_BOTTOM},
							  .clip = {.vertical = true, .horizontal = true}}) {

							{
								UiSpan spans[] = {UI_SPAN("{", UI_TEXT_MUTED)};
								ui_code_line(CLAY_STRING("1"), spans, 1);
							}
							{
								UiSpan spans[] = {
									UI_SPAN("\"data\"", UI_BLUE),
									UI_SPAN(": {", UI_TEXT_MUTED),
								};
								ui_code_line(CLAY_STRING("2"), spans, 2);
							}
							{
								UiSpan spans[] = {
									UI_SPAN("    \"id\"", UI_BLUE),
									UI_SPAN(": ", UI_TEXT_MUTED),
									UI_SPAN("1", UI_YELLOW),
									UI_SPAN(",", UI_TEXT_MUTED),
								};
								ui_code_line(CLAY_STRING("3"), spans, 4);
							}
							{
								UiSpan spans[] = {
									UI_SPAN("    \"name\"", UI_BLUE),
									UI_SPAN(": ", UI_TEXT_MUTED),
									UI_SPAN("\"Ada Lovelace\"", UI_GREEN),
									UI_SPAN(",", UI_TEXT_MUTED),
								};
								ui_code_line(CLAY_STRING("4"), spans, 4);
							}
							{
								UiSpan spans[] = {
									UI_SPAN("    \"email\"", UI_BLUE),
									UI_SPAN(": ", UI_TEXT_MUTED),
									UI_SPAN("\"ada@example.com\"", UI_GREEN),
									UI_SPAN(",", UI_TEXT_MUTED),
								};
								ui_code_line(CLAY_STRING("5"), spans, 4);
							}
							{
								UiSpan spans[] = {
									UI_SPAN("    \"role\"", UI_BLUE),
									UI_SPAN(": ", UI_TEXT_MUTED),
									UI_SPAN("\"admin\"", UI_GREEN),
									UI_SPAN(",", UI_TEXT_MUTED),
								};
								ui_code_line(CLAY_STRING("6"), spans, 4);
							}
							{
								UiSpan spans[] = {
									UI_SPAN("    \"active\"", UI_BLUE),
									UI_SPAN(": ", UI_TEXT_MUTED),
									UI_SPAN("true", UI_YELLOW),
								};
								ui_code_line(CLAY_STRING("7"), spans, 3);
							}
							{
								UiSpan spans[] = {
									UI_SPAN("  },", UI_TEXT_MUTED)};
								ui_code_line(CLAY_STRING("8"), spans, 1);
							}
							{
								UiSpan spans[] = {
									UI_SPAN("\"meta\"", UI_BLUE),
									UI_SPAN(": {", UI_TEXT_MUTED),
								};
								ui_code_line(CLAY_STRING("9"), spans, 2);
							}
							{
								UiSpan spans[] = {
									UI_SPAN("    \"requestId\"", UI_BLUE),
									UI_SPAN(": ", UI_TEXT_MUTED),
									UI_SPAN("\"req_8f2a91\"", UI_GREEN),
									UI_SPAN(",", UI_TEXT_MUTED),
								};
								ui_code_line(CLAY_STRING("10"), spans, 4);
							}
							{
								UiSpan spans[] = {
									UI_SPAN("    \"cached\"", UI_BLUE),
									UI_SPAN(": ", UI_TEXT_MUTED),
									UI_SPAN("false", UI_YELLOW),
								};
								ui_code_line(CLAY_STRING("11"), spans, 3);
							}
							{
								UiSpan spans[] = {
									UI_SPAN("  },", UI_TEXT_MUTED)};
								ui_code_line(CLAY_STRING("12"), spans, 1);
							}
							{
								UiSpan spans[] = {
									UI_SPAN("\"total\"", UI_BLUE),
									UI_SPAN(": ", UI_TEXT_MUTED),
									UI_SPAN("1", UI_YELLOW),
								};
								ui_code_line(CLAY_STRING("13"), spans, 3);
							}
							{
								UiSpan spans[] = {UI_SPAN("}", UI_TEXT_MUTED)};
								ui_code_line(CLAY_STRING("14"), spans, 1);
							}
						}
					}
				}
			}
		}
	}
	Clay_RenderCommandArray render_commands = Clay_EndLayout(dt);
	return render_commands;
}

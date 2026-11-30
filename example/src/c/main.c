/* SPDX-FileCopyrightText: 2026 Tom Bolger */
/* SPDX-License-Identifier: Apache-2.0 */

// Press Select to type a message in a keyboard window. What was sent shows in the window. Back from
// the keyboard leaves the text as it was.
//
// Press Down to type in a keyboard over a list of messages instead: the list stays on the screen
// above the keys, drag it to scroll it, and what is sent is added to its end. Back leaves.

#include <pebble-keyboard/pebble-keyboard.h>
#include <pebble.h>

#define SENT_LEN 200

static Window *s_window;
static TextLayer *s_hint_layer;
static TextLayer *s_text_layer;
static char s_sent[SENT_LEN];

#define LIST_LINES  30
#define LIST_LINE_H 22
#define LIST_TOP    PBL_IF_ROUND_ELSE(28, 4)

static Window *s_list_window;
static Layer *s_list_layer;
static KeyboardLayer *s_keyboard;
static char s_lines[LIST_LINES][32];
static int s_line_count;
static int s_scroll;

static bool prv_submit(const char *text, void *context) {
  snprintf(s_sent, sizeof(s_sent), "%s", text);
  text_layer_set_text(s_text_layer, s_sent);
  return true; // take it, and close the keyboard
}

static void prv_cancel(void *context) {
  text_layer_set_text(s_text_layer, "Cancelled");
}

static void prv_select(ClickRecognizerRef recognizer, void *context) {
  KeyboardConfig config = {
    .title = "Say something",
    .placeholder = "Type here...",
    .initial_text = s_sent,
    .accent = GColorCobaltBlue,
    .on_submit = prv_submit,
    .on_cancel = prv_cancel,
  };
  if (!keyboard_window_push(&config)) {
    text_layer_set_text(s_text_layer, "Needs a touch screen");
  }
}

// The list, over the whole window; it ends where the keyboard begins

static int prv_list_scroll_max(void) {
  int height = LIST_TOP + s_line_count * LIST_LINE_H - layer_get_bounds(s_list_layer).size.h;
  return height > 0 ? height : 0;
}

static void prv_list_scroll_to(int scroll) {
  int max = prv_list_scroll_max();
  s_scroll = scroll < 0 ? 0 : scroll > max ? max : scroll;
  layer_mark_dirty(s_list_layer);
}

static void prv_list_draw(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  int inset = PBL_IF_ROUND_ELSE(30, 6);
  graphics_context_set_text_color(ctx, GColorBlack);
  for (int i = 0; i < s_line_count; i++) {
    int y = LIST_TOP + i * LIST_LINE_H - s_scroll;
    if (y + LIST_LINE_H > 0 && y < bounds.size.h) {
      graphics_draw_text(ctx, s_lines[i], fonts_get_system_font(FONT_KEY_GOTHIC_18),
                         GRect(inset, y, bounds.size.w - 2 * inset, LIST_LINE_H),
                         GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
    }
  }
}

static void prv_add_line(const char *text) {
  if (s_line_count == LIST_LINES) {
    memmove(s_lines[0], s_lines[1], sizeof(s_lines) - sizeof(s_lines[0]));
    s_line_count--;
  }
  snprintf(s_lines[s_line_count++], sizeof(s_lines[0]), "%s", text);
}

// The keyboard's top moved: the list ends there, and keeps its last line in view
static void prv_resize(int16_t top, void *context) {
  GRect bounds = layer_get_bounds(window_get_root_layer(s_list_window));
  bool at_end = s_scroll >= prv_list_scroll_max();
  layer_set_frame(s_list_layer, GRect(0, 0, bounds.size.w, top));
  prv_list_scroll_to(at_end ? prv_list_scroll_max() : s_scroll);
}

static bool prv_list_submit(const char *text, void *context) {
  prv_add_line(text);
  prv_list_scroll_to(prv_list_scroll_max());
  keyboard_layer_set_text(s_keyboard, ""); // and it stays, for the next message
  return true;
}

#if defined(PBL_PLATFORM_EMERY) || defined(PBL_PLATFORM_GABBRO)

static int s_drag_y;

// What the keyboard does not take is the list's: a drag scrolls it
static void prv_list_touch(const TouchEvent *event, void *context) {
  if (keyboard_layer_handle_touch(s_keyboard, event)) {
    return;
  }
  if (event->type == TouchEvent_PositionUpdate) {
    prv_list_scroll_to(s_scroll + s_drag_y - event->y);
  }
  s_drag_y = event->y;
}

// The window owns touch, and its taps on the keys must not be button presses too
static void prv_list_appear(Window *window) {
  window_set_touch_bridge_disabled(window, true);
  touch_service_subscribe(prv_list_touch, NULL);
}

static void prv_list_disappear(Window *window) {
  keyboard_layer_cancel_touch(s_keyboard);
  touch_service_unsubscribe();
}

#else

static void prv_list_appear(Window *window) {
}

static void prv_list_disappear(Window *window) {
}

#endif

static void prv_list_click_config(void *context) {
  keyboard_layer_click_config(s_keyboard);
}

static void prv_list_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);
  KeyboardConfig config = {
    .placeholder = "Message...",
    .accent = GColorCobaltBlue,
    .on_submit = prv_list_submit,
    .on_resize = prv_resize,
  };
  s_keyboard = keyboard_layer_create(bounds, KeyboardLayerStyleOverlay, &config);
  bounds.size.h = s_keyboard ? keyboard_layer_get_top(s_keyboard) : bounds.size.h;
  s_list_layer = layer_create(bounds);
  layer_set_update_proc(s_list_layer, prv_list_draw);
  layer_add_child(root, s_list_layer);
  if (s_keyboard) {
    layer_add_child(root, keyboard_layer_get_layer(s_keyboard)); // on top
  }
  s_line_count = 0;
  for (int i = 1; i <= 12; i++) {
    char text[32];
    snprintf(text, sizeof(text), "Message %d", i);
    prv_add_line(text);
  }
  prv_list_scroll_to(prv_list_scroll_max());
}

static void prv_list_unload(Window *window) {
  keyboard_layer_destroy(s_keyboard);
  s_keyboard = NULL;
  layer_destroy(s_list_layer);
}

static void prv_down(ClickRecognizerRef recognizer, void *context) {
  if (!s_list_window) {
    s_list_window = window_create();
    window_set_click_config_provider(s_list_window, prv_list_click_config);
    window_set_window_handlers(s_list_window, (WindowHandlers){
                                                .load = prv_list_load,
                                                .appear = prv_list_appear,
                                                .disappear = prv_list_disappear,
                                                .unload = prv_list_unload,
                                              });
  }
  window_stack_push(s_list_window, true);
}

static void prv_click_config(void *context) {
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select);
  window_single_click_subscribe(BUTTON_ID_DOWN, prv_down);
}

static void prv_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);
  int inset = PBL_IF_ROUND_ELSE(24, 8);
  s_hint_layer =
      text_layer_create(GRect(inset, bounds.size.h / 2 - 70, bounds.size.w - 2 * inset, 40));
  text_layer_set_text(s_hint_layer, "Select: window\nDown: over a list");
  text_layer_set_font(s_hint_layer, fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD));
  text_layer_set_text_alignment(s_hint_layer, GTextAlignmentCenter);
  layer_add_child(root, text_layer_get_layer(s_hint_layer));
  s_text_layer =
      text_layer_create(GRect(inset, bounds.size.h / 2 - 30, bounds.size.w - 2 * inset, 100));
  text_layer_set_font(s_text_layer, fonts_get_system_font(FONT_KEY_GOTHIC_24));
  text_layer_set_text_alignment(s_text_layer, GTextAlignmentCenter);
  layer_add_child(root, text_layer_get_layer(s_text_layer));
}

static void prv_window_unload(Window *window) {
  text_layer_destroy(s_hint_layer);
  text_layer_destroy(s_text_layer);
}

static void prv_init(void) {
  s_window = window_create();
  window_set_click_config_provider(s_window, prv_click_config);
  window_set_window_handlers(s_window, (WindowHandlers){
                                         .load = prv_window_load,
                                         .unload = prv_window_unload,
                                       });
  window_stack_push(s_window, true);
}

static void prv_deinit(void) {
  window_destroy(s_window);
  window_destroy(s_list_window);
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}

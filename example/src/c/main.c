/* SPDX-FileCopyrightText: 2026 Tom Bolger */
/* SPDX-License-Identifier: Apache-2.0 */

// Press Select to type a message. What was sent shows in the window. Back from the keyboard
// leaves the text as it was.

#include <pebble-keyboard/pebble-keyboard.h>
#include <pebble.h>

#define SENT_LEN 200

static Window *s_window;
static TextLayer *s_hint_layer;
static TextLayer *s_text_layer;
static char s_sent[SENT_LEN];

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

static void prv_click_config(void *context) {
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select);
}

static void prv_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);
  int inset = PBL_IF_ROUND_ELSE(24, 8);
  s_hint_layer =
      text_layer_create(GRect(inset, bounds.size.h / 2 - 70, bounds.size.w - 2 * inset, 40));
  text_layer_set_text(s_hint_layer, "Select to type");
  text_layer_set_font(s_hint_layer, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD));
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
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}

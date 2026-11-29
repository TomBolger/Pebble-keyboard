/* SPDX-FileCopyrightText: 2026 Tom Bolger */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

//! @file pebble-keyboard.h
//! An on-screen touch keyboard in a window of its own, with a text field above the keys.
//!
//! Qwerty letters, shift and caps lock, number and symbol pages, a suggestion strip, autocorrect
//! and swipe typing, from an English word list of about 22,000 words kept in a resource. Keys
//! commit on lift-off, so sliding the finger corrects a miss. A drag along the space bar, or in
//! the text, moves the cursor.
//!
//! Round watches get a layout that follows the circle: each row is as wide as the screen is at
//! its height, shift sits with 123, comma, period and send, and the space bar is a half moon at
//! the bottom. Rectangular touch watches get the rows of a phone keyboard.
//!
//! It works on gabbro and emery, the platforms with a touch screen. Elsewhere there is nothing to
//! type on, keyboard_is_supported() is false and keyboard_window_push() returns NULL.
//!
//! While the window is on screen it owns the touch service: it subscribes when the window
//! appears and unsubscribes when it goes, so an app that uses touch_service_subscribe() for
//! itself subscribes again from its own window's appear handler.

#ifdef KEYBOARD_FIRMWARE
#include "kb_firmware.h"
#else
#include <pebble.h>
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

//! The longest text, in bytes, when KeyboardConfig.max_length is 0
#define KEYBOARD_MAX_LENGTH_DEFAULT 400
//! The most KeyboardConfig.max_length can ask for
#define KEYBOARD_MAX_LENGTH_LIMIT 1000

//! Called when the send key is tapped with some text typed. The text is only valid during the
//! call. Return true to take it: the keyboard then closes, after the call, so a window the call
//! pushed stays on top. Return false, for example while the app is busy, to keep the keyboard
//! and the text.
typedef bool (*KeyboardSubmitCallback)(const char *text, void *context);

//! Called when the keyboard closes without the text being taken: Back, or the window removed
//! from under it. Not called after a submit that returned true.
typedef void (*KeyboardCancelCallback)(void *context);

//! Called whenever the text changes, for drafts. The text is only valid during the call.
typedef void (*KeyboardChangeCallback)(const char *text, void *context);

typedef struct KeyboardConfig {
  //! The text to start with, with the cursor after it; NULL for none
  const char *initial_text;
  //! Shown in the field while it is empty; NULL for "Message..."
  const char *placeholder;
  //! A line above the field, such as "Reply"; NULL for none
  const char *title;
  //! The label of the send key, 4 letters at most; NULL for "send"
  const char *send_label;
  //! The most bytes of text, 0 for KEYBOARD_MAX_LENGTH_DEFAULT
  uint16_t max_length;
  //! The colour of the cursor, the field's outline, send and the key under the finger; Clear for
  //! GColorCobaltBlue
  GColor accent;
  //! Do not capitalise the first letter of the text and of each sentence, as when editing
  bool no_auto_shift;
  KeyboardSubmitCallback on_submit;
  KeyboardCancelCallback on_cancel;
  KeyboardChangeCallback on_change;
  void *context;
} KeyboardConfig;

//! True on the platforms with a touch screen the keyboard has a layout for
bool keyboard_is_supported(void);

//! Pushes the keyboard on the window stack. The config and its strings are copied. Returns the
//! window, or NULL where the keyboard is not supported or the memory is not there.
Window *keyboard_window_push(const KeyboardConfig *config);

//! Replaces the text, for example with a draft that arrived from the phone, and puts the cursor
//! at its end. The text is cut to the keyboard's maximum.
void keyboard_window_set_text(Window *window, const char *text);

//! Copies the text into buffer, always with its NUL, and returns its length. Once the keyboard has
//! closed, from on_cancel on, the text is empty.
size_t keyboard_window_get_text(Window *window, char *buffer, size_t size);

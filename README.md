# pebble-keyboard

An on-screen touch keyboard for Pebble apps, with a text field above the keys: in a window
of its own, or as a layer in your own window, full screen or over the lower part of it.
Qwerty letters, shift and caps lock, number and symbol pages, a suggestion strip,
autocorrect and swipe typing, from an English word list of about 22,000 words. It is the keyboard of Pebblegram, as a package, with a layout that follows
the circle on Round 2.

![Typing on Gabbro](docs/gabbro-typing.png)

It also runs inside PebbleOS: the firmware builds these same source files, as its
"Keyboard" reply for notifications. See [One source, three builds](#one-source-three-builds).

## Platforms

| Platform | Shape | What you get |
| --- | --- | --- |
| gabbro (Pebble Round 2) | round | the keyboard, laid out for the circle |
| emery (Pebble Time 2) | rectangular | the keyboard, as a phone keyboard |
| aplite, basalt, chalk, diorite, flint | | nothing to type on: `keyboard_is_supported()` is false, and `keyboard_window_push()` and `keyboard_layer_create()` return `NULL`. A few bytes of code. |

The word list is a 100 KB resource that is in the app on gabbro and emery only. The code
adds about 15 KB on those two.

## Install

Add the package to your app's `package.json`:

```json
"dependencies": {
  "pebble-keyboard": "github:TomBolger/pebble-keyboard"
}
```

Pin a tag or commit for reproducible builds, e.g.
`"github:TomBolger/pebble-keyboard#v1.0.0"`. Then include it:

```c
#include <pebble-keyboard/pebble-keyboard.h>
```

It builds with SDK 4.33 or later and `sdkVersion` `"3"`. The repository carries the built
`dist.zip` the SDK links against, so nothing more is needed. Add `gabbro` and `emery` to
your `targetPlatforms`; the other platforms build, with the keyboard stubbed out.

## Use

```c
static bool prv_submit(const char *text, void *context) {
  send_to_phone(text);
  return true;  // take it, and close the keyboard
}

static void prv_cancel(void *context) {
  // Back was pressed
}

static void prv_compose(void) {
  KeyboardConfig config = {
    .title = "Reply",
    .placeholder = "Message...",
    .accent = GColorCobaltBlue,
    .on_submit = prv_submit,
    .on_cancel = prv_cancel,
  };
  if (!keyboard_window_push(&config)) {
    // No touch screen: offer dictation, or the buttons
  }
}
```

[`example/`](example) is a complete app. Build it with `pebble build` in that directory.

### API

```c
bool keyboard_is_supported(void);
Window *keyboard_window_push(const KeyboardConfig *config);
void keyboard_window_set_text(Window *window, const char *text);
size_t keyboard_window_get_text(Window *window, char *buffer, size_t size);
```

| `KeyboardConfig` | |
| --- | --- |
| `initial_text` | The text to start with, the cursor after it. |
| `placeholder` | Shown in the field while it is empty. `"Message..."` if `NULL`. |
| `title` | A line above the field. None if `NULL`; an overlay has none. |
| `send_label` | The send key's label, 4 letters at most. `"send"` if `NULL`. |
| `max_length` | The most bytes of text. 0 is 400; the limit is 1000. |
| `accent` | The cursor, the field's outline, send and the pressed key. `GColorCobaltBlue` if clear. |
| `no_auto_shift` | Do not capitalise the first letter of the text and of each sentence, as when editing. |
| `on_submit` | `bool (*)(const char *text, void *context)`, when send is tapped with text typed. Return `true` to take it, and the keyboard window closes after the call, so a window the call pushed stays on top. Return `false`, say while the app is busy, to keep the keyboard open with its text. A keyboard layer is yours to close or clear, and the value returned is not used. The text has no trailing spaces and is only valid during the call. |
| `on_cancel` | `void (*)(void *context)`, when the keyboard closes without the text being taken: Back, or the window removed from under it. Not called after a submit that returned `true`. |
| `on_change` | `void (*)(const char *text, void *context)`, whenever the text changes, for drafts. |
| `on_resize` | `void (*)(int16_t top, void *context)`, when the top of an [overlay](#in-your-own-window) moves because the text field grew or shrank. |
| `context` | Passed to the callbacks. |

The config and its strings are copied. `keyboard_window_set_text()` replaces the text, such
as with a draft from the phone; call it only while the window is on the stack, which is
from `keyboard_window_push()` until `on_submit` returns `true` or `on_cancel` runs.

While the keyboard window is on screen it owns the touch service: it subscribes when its
window appears and unsubscribes when it goes. An app that uses `touch_service_subscribe()`
for its own window subscribes again from that window's appear handler.

### In your own window

The keyboard can be a layer of a window of yours instead, so that the window, its stack and
its Back button are yours. It comes in two styles:

- `KeyboardLayerStyleFull` fills the window as the keyboard window does, title included:
  for a full-screen keyboard in a window of your own making. PebbleOS hosts its Keyboard
  reply this way, in a modal window or on the app's stack.
- `KeyboardLayerStyleOverlay` is drawn over the lower part of the window: the field above
  the keys, growing a line at a time, and your content, still visible and touchable, above
  that. The layer is as big as the window so that the key under the finger and a swipe can
  reach above the keys, but it draws nothing above `keyboard_layer_get_top()`.

```c
KeyboardLayer *keyboard_layer_create(GRect window_bounds, KeyboardLayerStyle style,
                                     const KeyboardConfig *config);
void keyboard_layer_destroy(KeyboardLayer *keyboard);
Layer *keyboard_layer_get_layer(KeyboardLayer *keyboard);
int16_t keyboard_layer_get_top(KeyboardLayer *keyboard);
bool keyboard_layer_handle_touch(KeyboardLayer *keyboard, const TouchEvent *event);
void keyboard_layer_cancel_touch(KeyboardLayer *keyboard);
void keyboard_layer_click_config(KeyboardLayer *keyboard);
void keyboard_layer_set_text(KeyboardLayer *keyboard, const char *text);
size_t keyboard_layer_get_text(KeyboardLayer *keyboard, char *buffer, size_t size);
```

- Create it with the window's bounds and add `keyboard_layer_get_layer()` to the window's
  root layer, above your own layers. The config is copied, as for the window.
- An overlay's top is `keyboard_layer_get_top()`, where your content ends. When the text
  field grows or shrinks, `on_resize` is called with the new top: lay your content out again
  there. It is not called while the layer is being created; ask for the top then. A full
  keyboard's top is 0 and does not move.
- The layer never subscribes to touch: you own the touch service, and forward every event to
  `keyboard_layer_handle_touch()`. It returns `true` for the events of a touch that landed on
  the keyboard, wherever it goes, a swipe up into your content included, and for those of a
  touch that only woke the screen, which nothing should act on; `false` for the rest, which
  are yours to scroll with. Turn the window's touch bridge off with
  `window_set_touch_bridge_disabled(window, true)`, so that a tap on a key is not a button
  press as well. When your window disappears, call `keyboard_layer_cancel_touch()`: the rest
  of the touch under way goes elsewhere, and a delete held down would go on deleting.
- Call `keyboard_layer_click_config()` from your click config provider to give Up and Down to
  the keyboard, for moving the cursor. Back and Select stay yours.
- There is no window for the keyboard to close: `on_submit` takes the text, and you close the
  window, destroy the layer, or clear it with `keyboard_layer_set_text(keyboard, "")` for the
  next message, from the callback if you like. `on_cancel` is never called: closing is yours.
  The keyboard is not used after `keyboard_layer_destroy()`, so you may call it, or close a
  window whose unload calls it, from any of the keyboard's callbacks.

```c
static void prv_resize(int16_t top, void *context) {
  layer_set_frame(s_chat_layer, GRect(0, 0, bounds.size.w, top));
}

static void prv_touch(const TouchEvent *event, void *context) {
  if (!keyboard_layer_handle_touch(s_keyboard, event)) {
    // scroll the chat
  }
}

// In the window's load handler
s_keyboard = keyboard_layer_create(bounds, KeyboardLayerStyleOverlay,
                                   &(KeyboardConfig){.on_resize = prv_resize, ...});
layer_add_child(root, keyboard_layer_get_layer(s_keyboard));
```

In an overlay the rows are shorter than in the window, and on a round watch they sit lower,
so that the app keeps the top of the screen: on Round 2 the field's top is 84 px down with one
line of text and 64 with two, on Time 2 it is 86 and 66, with three lines at most.
[`example/`](example) shows both: Down opens a keyboard over a list of messages.

## How it types

- Keys commit on lift-off, so sliding the finger to the right key corrects a miss.
- A tap on the field puts the cursor there; dragging along the field moves it, and
  dragging up and down scrolls it when the text is longer than the field.
- A drag along the space bar moves the cursor a character at a time.
- Up and Down move the cursor back and forward a character at a time. Held, they move it a
  word at a time: back to the start of a word, forward to its end.
- Delete fires at once and repeats while held, taking words after a second and a half.
- A drag across two or more other letters is a swipe: the word is typed with a space after
  it, and the best alternatives are in the strip.
- The strip completes the word being typed. After an autocorrect its first slot holds the
  word you typed; tap it, or press delete, to put it back.
- Shift capitalises the next letter; tapping it twice quickly is caps lock. The first letter
  of the text and of each sentence is capitalised for you. Double space types a full stop.
- The number page and the symbol page behind it: `123` and `#+=`.

| Letters | Caps lock |
| --- | --- |
| ![Letters](docs/gabbro-letters.png) | ![Caps lock](docs/gabbro-caps.png) |

| Numbers | Symbols |
| --- | --- |
| ![Numbers](docs/gabbro-symbols.png) | ![Symbols](docs/gabbro-symbols2.png) |

| Long text | Swiping |
| --- | --- |
| ![Two lines of text, with the rest scrolled](docs/gabbro-text.png) | ![A swipe](docs/gabbro-swipe.png) |

Emery has the keys of a phone keyboard, the same on every page:

![Emery](docs/emery-empty.png)

## The round layout

Pebblegram laid the same 20-unit grid on every row of the circle, so each row was as
wide as the screen is at its bottom edge, the letters of `zxcvbnm` were narrower than the
rest, and the bottom row left margins either side of a wide space bar.

| Before (Pebblegram 3.8) | After |
| --- | --- |
| ![The old round layout](docs/gabbro-before.png) | ![The new round layout](docs/gabbro-empty.png) |

- Each row fills the circle's width at its height, with the narrow, lower edge of the row
  deciding the width. The rows start at the middle of the screen, where the circle is
  widest, and are 28 px tall at 260 px.
- Letters are the same size on every row, `zxcvbnm` too. Delete takes what is left of its
  row, about one and a half letters.
- Shift is on the bottom row with `123`, comma, period and send. Comma and period are
  letters in size, and shift, `123` and send share the rest of the row.
- The space bar is the cap of the circle below the keys: as wide as the row above it, its
  edge a key gap inside the display's own, drawn antialiased. A drag along it moves the
  cursor.
- The text field is a pill of up to two lines, the suggestions are above the keys, and the
  title is above the field.
- The overlay's rows are 24 px, and the space bar a cap 28 px deep, so the keys are the
  bottom 125 px of the circle.

The numbers and symbols pages have the same keys in the same places. Rectangular watches
have the grid of Pebblegram's keyboard: shift on the left of the `zxcvbnm` row, delete on
the right, and the space bar between `123`, comma, period and send.

The geometry is in `src/c/kb_layout.c`, with no dependency on the SDK, and is tested on a
host (see [Tests](#tests)).

## The word list

The word list, its autocorrect and the swipe shapes are in `src/resources/data/kb_words.bin`,
a resource of the package: 22,000 words with frequencies, in a format that is streamed
from flash. Nothing is held in RAM while it is not being asked: a completion allocates
630 bytes while it runs, a correction 300 and a swipe 1.6 KB, and the keyboard's own state
is 1.4 KB plus the text, from the heap while the window is up. Building the list into the code instead would put 100 KB in
the app's RAM on every launch.

`tools/build-kb-words.py` builds it, from the `wordfreq` package. The list is CC BY-SA 4.0
data (Robyn Speer et al., [wordfreq](https://github.com/rspeer/wordfreq)), apart from the
profanity filter, which is ours; the code is Apache-2.0. An app that ships the package
ships the list, so credit it as that licence asks.

## One source, three builds

The keyboard is the same files in three places, with `src/c/kb_platform.h` the only thing
that knows which:

- as this package, against the SDK;
- inside PebbleOS, where `third_party/pebble_keyboard` is this repository as a submodule,
  `KEYBOARD_FIRMWARE` set, with a small glue file that gives it applib's headers, its heap
  and its resource. The firmware hosts a full keyboard layer in windows of its own, so the
  glue sets `KB_WINDOW` to 0 and the keyboard window is left out;
- on a host, with `KEYBOARD_HOST`, for the tests.

The layout and the text editing are plain C; the window, the drawing and the touch handling
use only the calls the SDK and applib have in common.

## Migrating Pebblegram

Pebblegram 3.8 has this keyboard in `Pebblegram.c` (`TOUCH_KEYBOARD_AVAILABLE`, from
`open_touch_keyboard()` to `kb_handle_touch()`) and `kb_words.c`. It does not use the
package yet. To move it over:

1. Add the dependency and delete what the package replaces: `kb_words.c`, `kb_words.h`,
   `resources/data/kb_words.bin` and its `KB_WORDS` entry in `package.json`, `tools/build-kb-words.py`,
   and the whole `#if TOUCH_KEYBOARD_AVAILABLE` block with its `s_kb_*` state. The package
   brings its own `KB_WORDS`.
2. Keep Pebblegram's own part, which is the conversation: the draft, the pending message and
   what the phone says back. `open_touch_keyboard()` becomes a call that creates the keyboard layer:

   | Pebblegram | pebble-keyboard |
   | --- | --- |
   | `open_touch_keyboard(mode, target, initial)` | `keyboard_layer_create(bounds, KeyboardLayerStyleOverlay, &config)` |
   | `initial_text` | `.initial_text` |
   | `kb_placeholder()`: `Reply...`, `Edit message...`, `Message...` | `.placeholder` |
   | `kb_send_label()`: `save` while editing | `.send_label = "save"` |
   | no auto shift while editing | `.no_auto_shift = true` |
   | `TOUCH_KEYBOARD_MAX_TEXT` | `.max_length` |
   | `APP_COLOR` | `.accent` |
   | `kb_send()` | `.on_submit`: send the command, and once it is sent clear the field with `keyboard_layer_set_text(keyboard, "")`; leave it if the outbox is busy |
   | `kb_save_draft()` after each change | `.on_change`, with the same retry timer |
   | `touch_keyboard_draft_received()` | `keyboard_layer_set_text()` while the layer exists |
   | closing with Back, keeping the draft | Back calls `keyboard_layer_destroy()`; the draft is already saved from `.on_change` |

3. Keep the conversation visible, as before, by using the overlay and not the window:
   `open_touch_keyboard()` creates a `KeyboardLayer` for the chat window's bounds with
   `keyboard_layer_create()`, in the overlay style, and adds its layer on top of the
   chat's. Pebblegram keeps its touch subscription, and passes each event to `keyboard_layer_handle_touch()` first,
   in the place where it called `kb_handle_touch()`: when that returns `false` the chat
   scrolls and taps as it does with no keyboard. A tap on the chat puts the keyboard away,
   as it did. Up and Down move the cursor if `main_click_config` calls
   `keyboard_layer_click_config()` while the keyboard is open; Back calls
   `keyboard_layer_destroy()`, and Select stays Pebblegram's.
4. Replace `touch_keyboard_viewport_height()` with `keyboard_layer_get_top()`, and the
   re-layout of the chat when the field changed height with `.on_resize`. Take out what
   the library draws: `s_kb_redraw_only`, the key preview, the field and the keys.
   `.on_submit` sends and clears the field; add the "pending" bubble there, and close the
   keyboard there too if Pebblegram does not keep it open.
5. Use `keyboard_is_supported()` where `touch_keyboard_supported()` was.

If you would rather use the window, `keyboard_window_push()` takes the whole screen and
subscribes to touch itself, so `main_window_appear` subscribes again when the keyboard goes
(`touch_service_subscribe(touch_handler, NULL)` and
`window_set_touch_bridge_disabled(s_main_window, true)`), and the conversation is not
visible above it.

What changes for the user is that Round 2 gets the new layout. The conversation stays
visible above the keys as it was.

## Tests

The layout, the text editing and the word engine are tested on a host:

```
make -C tests
```

The package builds with `pebble build` in this directory, which also produces `dist.zip`
for every platform. `tests/layout_dump.c` prints the key centres of a layout, which is how
the emulator is driven in the screenshots.

## License

Apache-2.0, apart from `src/resources/data/kb_words.bin`: see [The word list](#the-word-list).

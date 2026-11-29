# pebble-keyboard

An on-screen touch keyboard for Pebble apps, in a window of its own with a text field
above the keys. Qwerty letters, shift and caps lock, number and symbol pages, a
suggestion strip, autocorrect and swipe typing, from an English word list of about
22,000 words. It is the keyboard of Pebblegram, as a package, with a layout that follows
the circle on Round 2.

![Typing on Gabbro](docs/gabbro-typing.png)

It also runs inside PebbleOS: the firmware builds these same source files, as its
"Keyboard" reply for notifications. See [One source, three builds](#one-source-three-builds).

## Platforms

| Platform | Shape | What you get |
| --- | --- | --- |
| gabbro (Pebble Round 2) | round | the keyboard, laid out for the circle |
| emery (Pebble Time 2) | rectangular | the keyboard, as a phone keyboard |
| aplite, basalt, chalk, diorite, flint | | nothing to type on: `keyboard_is_supported()` is false and `keyboard_window_push()` returns `NULL`. A few bytes of code. |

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
| `title` | A line above the field. None if `NULL`. |
| `send_label` | The send key's label, 4 letters at most. `"send"` if `NULL`. |
| `max_length` | The most bytes of text. 0 is 400; the limit is 1000. |
| `accent` | The cursor, the field's outline, send and the pressed key. `GColorCobaltBlue` if clear. |
| `no_auto_shift` | Do not capitalise the first letter of the text and of each sentence, as when editing. |
| `on_submit` | `bool (*)(const char *text, void *context)`, when send is tapped with text typed. Return `true` to take it, and the keyboard closes after the call, so a window the call pushed stays on top. Return `false`, say while the app is busy, to keep the keyboard open with its text. The text has no trailing spaces and is only valid during the call. |
| `on_cancel` | `void (*)(void *context)`, when the keyboard closes without the text being taken: Back, or the window removed from under it. Not called after a submit that returned `true`. |
| `on_change` | `void (*)(const char *text, void *context)`, whenever the text changes, for drafts. |
| `context` | Passed to the three callbacks. |

The config and its strings are copied. `keyboard_window_set_text()` replaces the text, such
as with a draft from the phone; call it only while the window is on the stack, which is
from `keyboard_window_push()` until `on_submit` returns `true` or `on_cancel` runs.

While the keyboard is on screen it owns the touch service: it subscribes when its window
appears and unsubscribes when it goes. An app that uses `touch_service_subscribe()` for its
own window subscribes again from that window's appear handler.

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
  and its resource;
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
   what the phone says back. `open_touch_keyboard()` becomes a call that pushes the window:

   | Pebblegram | pebble-keyboard |
   | --- | --- |
   | `open_touch_keyboard(mode, target, initial)` | `keyboard_window_push(&config)` |
   | `initial_text` | `.initial_text` |
   | `kb_placeholder()`: `Reply...`, `Edit message...`, `Message...` | `.placeholder` |
   | `kb_send_label()`: `save` while editing | `.send_label = "save"` |
   | no auto shift while editing | `.no_auto_shift = true` |
   | `TOUCH_KEYBOARD_MAX_TEXT` | `.max_length` |
   | `APP_COLOR` | `.accent` |
   | `kb_send()` | `.on_submit`: send the command, return `false` if the outbox is busy, `true` once it is sent |
   | `kb_save_draft()` after each change | `.on_change`, with the same retry timer |
   | `touch_keyboard_draft_received()` | `keyboard_window_set_text()` while the window is up |
   | closing with Back, keeping the draft | `.on_cancel`; the draft is already saved from `.on_change` |

3. Subscribe to touch again when the chat window appears. The keyboard unsubscribes when it
   goes, so `main_window_appear` calls `touch_service_subscribe(touch_handler, NULL)` and
   `window_set_touch_bridge_disabled(s_main_window, true)` again.
4. Take out what only the overlay needed: `touch_keyboard_viewport_height()` and the
   resizing of the chat above the keys, `s_kb_redraw_only`, and the key preview and field
   drawing. The keyboard is a window now, so the chat is not visible above it. The chat
   scrolls to the newest message as soon as the keyboard closes, which is where the
   "pending" bubble is added: do that in `on_submit`, after the send succeeds.
5. Use `keyboard_is_supported()` where `touch_keyboard_supported()` was.

What changes for the user is that the keyboard fills the screen instead of leaving the
conversation visible above it, and that Round 2 gets the new layout.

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

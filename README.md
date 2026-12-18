# Joseph Fourier

A custom UI framework in C, in immediate mode. Every frame, the app draws itself with CoreGraphics and CoreText and marks the rectangles you can click. The framework turns presses and releases into clicks.

The core is plain C, in the root folder. Each platform gets a thin shell of its own folder: `macos/` today, with Linux planned.

## A first app

```c
#include "fourier.h"

static int count, is_bold;

void fo_on_draw(void) {
    fo_text(24, 48, is_bold ? FO_TITLE : FO_TEXT, "Clicked %d times", count);
    if (fo_button(fo_rect(24, 84, 60, 24), "+1")) count++;
    fo_toggle(fo_rect(96, 86, 70, 20), "Bold", &is_bold);
    if (fo_arrow_right(fo_rect(180, 84, 24, 24))) fo_window_close();
}
```

```bash
F="../Joseph Fourier"
clang -O2 -I"$F" counter.c "$F"/*.c "$F"/macos/*.m -fobjc-arc -framework Cocoa -framework CoreText -framework Metal -o counter
```

A widget returns 1 on the frame it is clicked, and there are no callbacks or widget objects. Clicking **+1** twice and then **Bold** gives:

`Clicked 2 times` in the title font, with the Bold pill switched on.

## Two levels

| Header | What it gives |
|---|---|
| `fourier.h` | The simple layer. You write `fo_on_start` and `fo_on_draw`, then use `fo_text`, `fo_fill`, `fo_button`, `fo_toggle`, `fo_arrow_left/right/up/down`, `fo_width`, `fo_height` and `fo_canvas`. |
| `fo_app.h` | The full app contract: `fo_app_init`, `fo_app_draw`, `fo_app_mouse`, `fo_app_scroll`, `fo_app_key_command`, `fo_app_typed`, `fo_app_menu`, `fo_app_headless` and more. Each one has a weak default in `fo_simple.c`, so an app defines only the ones it needs. |
| `fo_core.h` | Drawing, hot zones, fonts, icons, every widget and the platform calls. |

A larger app puts `FO_STATE_FIELDS` into its own state struct and points `fo_state` at it. Its code can then read and write the framework's state directly.

## Files

| File | What it holds |
|---|---|
| `fo_common.h` | `FO_MIN/MAX/CLAMP/COUNT_OF`, checked allocation, `fo_now_ms`, `fo_app_support_dir` |
| `fo_json.c/.h` | A small JSON reader, a growing buffer, base64 |
| `fo_draw.c` | Colours, rounded rects, text, icons, buttons, hot zones, scroll bars |
| `fo_widgets.c` | List rows, tabs, the ✕ close button (always on the left), drag to reorder, text field, text area, pills, badge, checkbox, stat tile, line chart, side panes, the status bar panel, the reader (tabs in the main window, split by right-click) |
| `fo_columns.c` | Table columns: drag an edge to resize (double-click fits), drag a title to move, right-click resets |
| `fo_dock.c` | Docked sections: drag a title onto another to move it, drag the lines between them to resize |
| `fo_text.c` | CoreText line wrapping, markdown (headings, lists, quotes, tables, code blocks with colours and a Copy button) |
| `fo_edit.c` | A UTF-8 text being edited: caret, selection, AppKit-style commands |
| `fo_highlight.c` | Code colours by language tag |
| `fo_simple.c` | The simple layer and the weak defaults |
| `fo_platform.c` | Calls through to the platform shell |
| `macos/fo_mac.m` | `main()`, the window, keys, the input method, the app menu |
| `macos/fo_menu.m` | Popup menus |

## Menus

`fo_popup_menu(items, n, x, y)` takes plain strings:

| Item | Meaning |
|---|---|
| `-` | a separator |
| `!label` | greyed out |
| `>Title` … `<` | a submenu |
| `~label`, `~✓ label` | an option that ticks and unticks while the menu stays open |

The call returns the index of the action picked, or -1. After it returns, `fo_menu_toggled(i)` tells you which options changed.

## The platform shell

A shell fills in an `FoPlatform` struct (redraw, title, clipboard, panels, alerts, menus, trash, folder watching) and calls `fo_platform_bind`. To port the framework, you write one shell. The C core stays as it is.

## Rules the code keeps

- Every function fits in 60 lines (NASA Power of 10, rule 4).
- The code has no comments. This README is the documentation.

## Known limits

- The code colours come from keyword lists, not a real lexer.
- Markdown draws one font per line, so inline **bold** and `code` show as plain text.
- Pressing Return on a highlighted menu option does nothing. A click or VoiceOver ticks it.

## Used by

- [Rosetta Stoned](https://github.com/signorepesce/Rosetta-Stoned), a C IDE
- Hofmann Champollion Council, a chat app for local models

It needs macOS and clang (the Xcode Command Line Tools).

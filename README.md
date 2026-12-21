# nessc

Every framework command, one line each.

## Build

Compile every `.c` file of this folder with the shell of the system. Here the framework is in `nessc/` next to your `app.c`, and `APP_NAME` is the window's name.

- Mac: `clang -fobjc-arc -O2 -Inessc -DAPP_NAME='"My App"' app.c nessc/*.c nessc/macos/*.c nessc/macos/*.m -framework Cocoa -framework CoreServices -framework ImageIO -framework Metal -o app`
- Linux: `cc -std=c11 -O2 -Inessc -DAPP_NAME='"My App"' app.c nessc/*.c nessc/linux/*.c -lm -lpthread -o app`. It needs an X server (or XWayland) and the DejaVu fonts, no libraries.
- `tests/run` — the tests, without a screen on the Mac. On Linux it also opens windows in Xvfb and clicks them.
- `podman build -t nessc-test tests` — once, and `tests/run` on the Mac runs the Linux tests too.

## nessc.h — the simple layer

- `nessc_on_start()` — yours, optional: runs once before the first frame.
- `nessc_on_draw()` — yours: draws the whole window, every frame.
- `nessc_text(x, y, style, fmt, ...)` — printf-style text with its top at y. Style is `NESSC_TEXT`, `NESSC_BOLD`, `NESSC_SMALL` or `NESSC_TITLE`.
- `nessc_fill(r, 0xRRGGBB)` — fills a rectangle.
- `nessc_button(r, label)` — a button. Returns 1 on the frame it is clicked.
- `nessc_toggle(r, label, &on)` — a pill that flips `on`. Returns 1 when clicked.
- `nessc_slider(r, &v)` — a slider, v from 0 to 1. Returns 1 when it moves.
- `nessc_arrow_left(r)`, `nessc_arrow_right(r)`, `nessc_arrow_up(r)`, `nessc_arrow_down(r)` — blue arrows. Each returns 1 when clicked.
- `nessc_width()`, `nessc_height()` — the window's size.
- `nessc_canvas()` — this frame's drawing context.

## nessc_app.h — the full app (every one has a default)

- `nessc_app_init()` — once, at start.
- `nessc_app_draw(c, w, h)` — draws a frame.
- `nessc_app_mouse(type, x, y, clicks, mods)` — a press, drag, release or right-click (`NESSC_MOUSE_*`, `NESSC_KEY_*`).
- `nessc_app_mouse_moved(x, y)` — the mouse moved with no button down.
- `nessc_app_scroll(x, y, dx, dy)` — the wheel or the trackpad.
- `nessc_app_key_command(sel)` — an AppKit selector: `insertNewline:`, `deleteBackward:`, `moveLeft:`…
- `nessc_app_typed(utf8)` — typed text.
- `nessc_app_composing(utf8)` — the input method's text that is not yet committed.
- `nessc_app_caret(&x, &y, &h)` — where the caret is, for the input method.
- `nessc_app_cursor(x, y)` — which cursor to show (`NESSC_CURSOR_*`).
- `nessc_app_menu(tag)` — a menu bar item was picked (the items come from `NESSC_APP_MENUS`).
- `nessc_app_menu_checked(tag)` — 1 if the item shows a tick.
- `nessc_app_can_quit()` — 1 if the app may quit now.
- `nessc_app_wakeup()` — on the main thread, after `nessc_wakeup_from_thread()`.
- `nessc_app_file_dropped(path)` — a file was dropped on the window. Mac only.
- `nessc_app_files_changed()` — something was made, renamed or deleted under `nessc_watch_folder`.
- `NESSC_APP_SIZE[2]` — the window's first width and height. 1280 × 820 if the app does not set it.
- `nessc_app_headless(argc, argv)` — 0 or more runs without a window and exits with that code. -1 opens the window.
- `nessc_wakeup_from_thread()` — from any thread: calls `nessc_app_wakeup` on the main thread.
- `nessc_gpu_memory()` — how much memory the GPU may use.

## Canvas

- `NesscCanvas c` — where everything is drawn. The window hands one to `nessc_app_draw` every frame.
- `nessc_canvas_new(w, h, scale)`, `nessc_canvas_free(c)` — an off-screen canvas, w × h points at scale pixels per point.
- `nessc_canvas_resize(c, w, h, scale)` — the same canvas if the size is unchanged (its pixels kept), else a new one. The window keeps one this way.
- `nessc_canvas_pixels(c, &stride, &pw, &ph)` — its RGBA pixels. `nessc_canvas_image(c)` — a copy as an image.
- `nessc_save(c)`, `nessc_restore(c)` — keep and bring back colours, clip, shadow and moves.
- `nessc_clip(c, r)`, `nessc_clip_path(c)`, `nessc_clip_bounds(c)` — draw only inside r or the path. The area left.
- `nessc_translate(c, dx, dy)`, `nessc_scale(c, sx, sy)`, `nessc_alpha(c, a)` — move, scale, fade what follows.
- `nessc_fill_color(c, hex, a)`, `nessc_stroke_color(c, hex, a)`, `nessc_line_width(c, w)` — colours and line width.
- `nessc_round_caps(c)`, `nessc_round_joins(c)`, `nessc_line_dash(c, phase, lengths, n)` — line ends, corners, dashes.
- `nessc_shadow(c, dx, dy, blur, hex, a)` — a shadow under what follows. a 0 turns it off.
- `nessc_move_to`, `nessc_line_to`, `nessc_curve_to`, `nessc_arc`, `nessc_arc_to`, `nessc_close_path` — build a path.
- `nessc_add_rect(c, r)`, `nessc_add_ellipse(c, r)`, `nessc_add_rounded_rect(c, r, radius)` — add a shape to the path.
- `nessc_fill_path(c)`, `nessc_stroke_path(c)`, `nessc_fill_stroke_path(c)` — paint the path.
- `nessc_fill_ellipse(c, r)`, `nessc_stroke_ellipse(c, r)`, `nessc_stroke_rect(c, r)` — one shape at once.
- `nessc_gradient_rect(c, r, NESSC_GRADIENT2(top, bottom))`, `nessc_gradient_fill(c, r, …)` — a top-to-bottom gradient in r, or in the path.
- `nessc_image_load(path, max_px)` — a picture from a file (PNG, icns and JPEG on every system, other formats on the Mac). max_px 0 keeps its full size.
- `nessc_image_width`, `nessc_image_height`, `nessc_image_crop(im, r)`, `nessc_image_free(im)`.
- `nessc_image_save_png(im, path)` — writes a PNG, in C.
- `nessc_draw_image(c, im, r)` — draws a picture into r.

## Drawing

- `nessc_rect(x, y, w, h)` — a rectangle, from the top left. `nessc_rect_contains(r, x, y)` tests a point. `nessc_rect_inset(r, dx, dy)` shrinks it.
- `nessc_fonts_init(size)` — loads the fonts. `nessc_font_ascent(NESSC_FONT_*)` — how far a font reaches above the baseline.
- `nessc_fill_rect(c, r, hex, a)` — a filled rectangle.
- `nessc_horizontal_line(c, x0, x1, y, hex, a)`, `nessc_vertical_line(c, x, y0, y1, hex, a)` — 1 px lines.
- `nessc_icon(c, NESSC_ICON_*, cx, cy, size, hex, a)` — play, pause, stop, bug, sidebar, console, step over/into/out, search, map.
- `nessc_marker(c, r, top, bottom, border)` — a flag-shaped marker.
- `nessc_bulb(c, r)` — a light bulb.
- `nessc_severity_icon(c, sev, x, y)` — a red error or yellow warning dot.
- `nessc_disclosure_triangle(c, x, y, open)` — ▸ or ▾.
- `nessc_ease(&off, &t0, ms)` — an offset that eases to 0 over ms.

## Text

- `nessc_text_width(font, s)` — the width of s.
- `nessc_draw_text(c, font, s, x, baseline, hex, a)` — one line of text. Returns its width.
- `nessc_draw_text_cut(c, font, s, x, baseline, maxw, hex, a)` — cut with … past maxw. Hovering shows all of it.
- `nessc_cut_text_mute(on)`, `nessc_cut_text_keep(redo)`, `nessc_cut_text_full(i)` — the cut texts of this frame.
- `nessc_draw_text_embossed(c, font, s, x, baseline, maxw, hex, shadow, alpha, dy)` — text with a light shadow.
- `nessc_draw_text_wrapped(c, font, s, x, y, w, line_h, hex)` — wrapped text. Returns its height.
- `nessc_draw_mono(c, font, x, baseline, s, n, cls, solid, col0, ncols, cw)` — monospaced text coloured by token class.
- `nessc_draw_mono_gaps(…, gb, gw, ng)` — the same, with gaps (inlay hints).
- `nessc_draw_mono_cut(c, x, baseline, s, hex, maxw)` — monospaced, cut with ….
- `nessc_wrap(font, s, n, w)` — line breaks into `nessc_line_starts` and `nessc_line_ends`. Returns the line count.
- `nessc_wrap_lines(font, s, n, w, brk, maxb, &nb)` — the same into your own array. Returns the height.
- `nessc_text_line(c, font, s, a, b, x, baseline, hex)` — draws bytes a to b of s.
- `nessc_paragraph(c, font, s, x, y, w, hex, clip)` — a wrapped paragraph. c NULL only measures. Returns the y under it.
- `nessc_markdown(c, s, x, y, w, hex, clip, &owner)` — markdown: headings, lists, quotes, tables, inline **bold** and `code`, code blocks with colours and Copy.
- `nessc_markdown_code(i, &s, &n)` — the text of code block i, for Copy.
- `nessc_markdown_plain(s, out, cap)` — one line with the marks dropped and `$\to$` turned into →.
- `nessc_frame_begin()` — call before each frame: forgets the last frame's code blocks.

## Code colours

- `nessc_highlight_line(tag, s, n, cls, &state)` — colours one line of a ``` block by its tag (c, cpp, go, sql, shell, markdown…).
- `nessc_lex_line(lang, s, n, cls, state)` — the same by language id. Returns the state for the next line.
- `nessc_lang_count()`, `nessc_lang_get(id)`, `nessc_lang_label(id)` — the languages.
- `nessc_lang_by_id("c")`, `nessc_lang_from_name("a.c")`, `nessc_lang_detect(name, head, n)` — find a language.
- `nessc_lang_keyword_class(L, s, n)`, `nessc_lang_is_header(L, name)`, `nessc_lang_snippet(L, trigger, n)`, `nessc_lang_shebang_command(head, n, out, cap)`.
- New languages: put a `.lang` file in `languages/`, or in the app's support folder under `languages/`. A compiler without `#embed` reads them from `languages/` when the app runs.

## Clicks

- `nessc_click_zone(r, id, arg, enabled)` — makes r clickable this frame.
- `nessc_click_zone_at(x, y)` — the zone under a point, or -1.
- `nessc_is_pressed(id, arg)` — 1 while that zone is held down.
- `nessc_handle_click(id, arg)` — passes on a click on a framework widget (`NESSC_ZONE_*`). Returns 1 if it was one.
- `nessc_selection_begin/move/clear/hit/active/contains/find/text/draw` — selecting the text of the page with the mouse.
- `nessc_tooltip(c)` — draws the hover tooltip.
- `nessc_access_name(x, y, NESSC_ACCESS_BUTTON, "Play")` — what VoiceOver says for the zone at x, y, if it has no text of its own. Mac only.

## Buttons and controls

- `nessc_push_button(c, x, y, h, icon, label, NESSC_BUTTON_*, enabled, id, arg)` — a toolbar button. `nessc_push_button_width` gives its width.
- `nessc_small_button(c, r, label, id, arg)` — a small grey button.
- `nessc_close_button(c, r, show, id, arg)` — the round ✕, always on the left of what it closes.
- `nessc_segmented_tabs(c, x, y, h, labels, ids, n, sel, hot, maxw)` — tabs joined in one bar.
- `nessc_segmented_buttons(c, &x, y, labels, args, n, sel, hot)` — a segmented choice.
- `nessc_pill(c, x, y, label, on, id, arg, maxw)` — a rounded toggle.
- `nessc_pills(c, pills, n, x, y, w)`, `nessc_pills_rows(pills, n, w)` — pills in rows that wrap.
- `nessc_checkbox(c, x, y, on)` — a 13 px checkbox.
- `nessc_badge(c, s, x, y, maxw, bg, fg, border, bold)` — a coloured label. Returns its width.
- `nessc_counts(c, right, y, errors, warnings, ok, id, arg)` — error and warning counters.
- `nessc_hint(c, r, label)` — an inlay hint box, like the editor's parameter names.
- `nessc_progress_bar(c, r, frac)` — a bar filled to frac.
- `nessc_stat_tile(c, r, label, value, note)` — a stat tile.
- `nessc_line_chart(c, r, title, value, peak, data, cap, n, head, maxv, hex)` — a line chart of a ring of samples.
- `nessc_format_bytes(out, cap, bytes)` — "1.2 GB".

## Lists and headers

- `nessc_list_row(c, r, sel, NESSC_ROW_PLAIN/SIDEBAR/RULED)` — a row's background.
- `nessc_list_heading(c, x, y, w, title)` — a grey caps heading.
- `nessc_list_item(c, r, title, sel, id, arg)` — a side panel's row.
- `nessc_section_header(c, r, title)` — a section's header bar.
- `nessc_header_arrow(c, header, at_right, "◀", id, arg)` — the blue fold arrow in a header.

## Scroll bars

- `nessc_scrollbar(c, view, content_h, &sy)` — a vertical scroll bar for view.
- `nessc_scrollbar_at(c, view, track, frac, &v, vmax, inv, horizontal)` — one at a track you choose.
- `nessc_scrollbar_thumb(c, r, on)` — just the thumb.
- `nessc_scrollbar_hit/press/drag/wheel(x, y, …)` — pass the mouse to the scroll bars.

## Text editing

- `NesscTextEdit` — UTF-8 text with caret and anchor.
- `nessc_edit_set(e, a, b, s, n)` — replaces bytes a to b.
- `nessc_edit_insert(e, s)` — types over the selection.
- `nessc_edit_command(e, sel)` — moveLeft:, deleteWordBackward:, selectAll:… Returns 1 if it was one.
- `nessc_edit_click(e, at, clicks, shift)` — places the caret, selects a word (2 clicks) or the line (3).
- `nessc_edit_drag(e, at)` — extends the selection.
- `nessc_edit_selected(e, &n)` — the selected text.
- `nessc_text_field(c, r, e, placeholder, focused, id)` — a one-line field. Returns the caret's x.
- `nessc_text_field_index(r, e, x)` — the byte under x.
- `nessc_text_area(c, r, e, marked, placeholder, focused, maxl, id, caret)` — a wrapped text area.
- `nessc_text_area_lines(e, marked, w)`, `nessc_text_area_index(r, e, maxl, x, y)` — its line count, and the byte under a point.

## Tabs and the reader

- `nessc_tabs(c, r, bg, n, cur, other, keep, name, hot_tab, hot_close)` — a tab strip.
- `nessc_reader_keep(doc)` — one document that stays as the first tab, with no ✕.
- `nessc_reader_show(doc, right)` — opens doc as a tab, or in the right half.
- `nessc_reader_close_tab(i)`, `nessc_reader_close_others(keep, right_only)` — close tabs.
- `nessc_reader_split(i)` — tab i in the right half. -1 makes it one half again.
- `nessc_reader_focus_at(x, y)`, `nessc_reader_menu(i, x, y)` — focus a half. The right-click menu of a tab.
- `nessc_reader_draw(c, r, doc_text, page_draw)` — draws the tabs and the pages.

## Drag to reorder

- `NesscOrder` — your strips: which item a zone is, where it is now, and how to move it.
- `nessc_reorder_press(zone, x, &order)`, `nessc_reorder_drag(x, &order)`, `nessc_reorder_release()`, `nessc_reorder_mark(c, &order)` — press, follow the mouse, drop, shade.
- `nessc_order_reset(o, n)`, `nessc_order_position(o, n, id)`, `nessc_order_move(o, n, id, to)` — an order array.

## Table columns

- `nessc_columns_layout(&k, table, x0, x1, widths, n, movable)` — lays out the columns.
- `nessc_columns_header(c, &k, bar, labels, zoom)`, `nessc_columns_edges(c, &k, y0, y1, line)` — draw them.
- `nessc_column_width(&k, i)`, `nessc_column_fit(&k, i, right)` — a column's width, and its content's edge for a double-click fit.
- `nessc_columns_press/drag/target/order/move(…)` — resize by an edge, move by a title.
- `nessc_columns_reset(table)` — back to the default order and widths. `nessc_columns_state` holds them for saving.
- `nessc_split_edge(table, x, y0, y1)` — a two-pane split that drags like a column edge.

## Docked sections

- `nessc_dock_define(k, n, &layout, &narrow, narrow_w)` — dock k's sections and default layout.
- `nessc_dock_draw(c, r, k, sections, ctx)` — draws them.
- `nessc_dock_press/drag/release(…)` — move a section by its title, resize by the lines between.
- `nessc_dock_get(k)`, `nessc_dock_reset(k)`, `nessc_dock_save(&buf)`, `nessc_dock_load(json)` — the layout.

## Side panes and the status bar

- `nessc_panes_layout(panes, n, area, min_center, out)` — lays out side panes. Returns the center.
- `nessc_panes_draw(c, header)`, `nessc_pane_header(c, header, title, i)`, `nessc_panes_inset(right)` — draw them.
- `nessc_panes_press/drag/release/cursor(…)` — drag a divider; dragging it far in closes the pane.
- `nessc_status_bar(c, r)` — the status bar.
- `nessc_status_arrow(c, arrow, bar, open, right, id, arg)` — its ▲ that opens a panel.
- `nessc_panel_header(c, header)`, `nessc_panel_fold_button(c, r, right, id, arg)` — the panel's header and its ▼.

## The window and the system

- `nessc_platform_bind(&platform, w)` — the shell's functions.
- `nessc_redraw()`, `nessc_redraw_rect(x, y, w, h)` — draw again soon.
- `nessc_window_title(t)`, `nessc_window_close()`. `nessc_window_new()` starts the app once more.
- `nessc_popup_menu(items, n, x, y)` — a menu: `-` separator, `!x` greyed out, `>Title` … `<` submenu, `~x` / `~✓ x` an option that stays open. Returns the action picked, or -1.
- `nessc_menu_toggled(i)` — 1 if option i was ticked or unticked.
- `nessc_alert(msg, info, b1, b2, b3)` — an alert. Returns the button pressed.
- `nessc_prompt(msg, default)` — asks for a line of text.
- `nessc_open_panel()`, `nessc_save_panel(name)` — a folder browser to choose a file or folder, or where to save.
- `nessc_clipboard_set(s, n)`, `nessc_clipboard_get(&n)`, `nessc_clipboard_image(png_out)`, `nessc_clipboard_set_image(path)`.
- `nessc_open_file(path)`, `nessc_reveal_in_finder(path)`, `nessc_move_to_trash(path)`, `nessc_watch_folder(root)`.
- `nessc_resource(name, out, cap)` — the path of a file in the app bundle, or in `share` next to the program on Linux.
- `nessc_set_shortcut(tag, key, mods)` — a menu item's key.

## JSON and helpers

- `nessc_json_parse(&arena, s, n)`, `nessc_json_free(&arena)` — parse JSON, then free it all.
- `nessc_json_get(o, key)`, `nessc_json_at(a, i)`, `nessc_json_length(v)` — walk it.
- `nessc_json_string(o, key, def)`, `nessc_json_number(o, key, def)`, `nessc_json_bool(o, key, def)` — read values.
- `nessc_buffer_add(b, s)`, `nessc_buffer_add_n`, `nessc_buffer_add_json_string`, `nessc_buffer_add_number`, `nessc_buffer_add_int`, `nessc_buffer_free` — build text.
- `nessc_base64_decode(s, out, cap)`.
- `nessc_malloc`, `nessc_calloc`, `nessc_realloc`, `nessc_strdup` — allocation that stops the app if memory runs out.
- `nessc_now_ms()`, `nessc_app_support_dir(out, cap)`, `NESSC_MIN`, `NESSC_MAX`, `NESSC_CLAMP`, `NESSC_COUNT_OF`, `NESSC_GROW`.

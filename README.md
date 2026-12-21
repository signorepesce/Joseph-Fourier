# NessC

Every framework command, one line each.

## Build

Compile every `.c` file of this folder with the shell of the system. Here the framework is in `nessc/` next to your `app.c`, and `APP_NAME` is the window's name.

- Mac: `clang -fobjc-arc -O2 -Inessc -DAPP_NAME='"My App"' app.c nessc/*.c nessc/macos/*.c nessc/macos/*.m -framework Cocoa -framework CoreServices -framework ImageIO -framework Metal -o app`
- Linux: `cc -std=c11 -O2 -Inessc -DAPP_NAME='"My App"' app.c nessc/*.c nessc/linux/*.c -lm -lpthread -o app`. It needs an X server (or XWayland) and the DejaVu fonts, no libraries.
- `tests/run` — the tests, without a screen on the Mac. On Linux it also opens windows in Xvfb and clicks them.
- `podman build -t nessc-test tests` — once, and `tests/run` on the Mac runs the Linux tests too.

## nessc.h — the simple layer

- `ness_on_start()` — yours, optional: runs once before the first frame.
- `ness_on_draw()` — yours: draws the whole window, every frame.
- `ness_text(x, y, style, fmt, ...)` — printf-style text with its top at y. Style is `NESS_TEXT`, `NESS_BOLD`, `NESS_SMALL` or `NESS_TITLE`.
- `ness_fill(r, 0xRRGGBB)` — fills a rectangle.
- `ness_button(r, label)` — a button. Returns 1 on the frame it is clicked.
- `ness_toggle(r, label, &on)` — a pill that flips `on`. Returns 1 when clicked.
- `ness_slider(r, &v)` — a slider, v from 0 to 1. Returns 1 when it moves.
- `ness_arrow_left(r)`, `ness_arrow_right(r)`, `ness_arrow_up(r)`, `ness_arrow_down(r)` — blue arrows. Each returns 1 when clicked.
- `ness_width()`, `ness_height()` — the window's size.
- `ness_canvas()` — this frame's drawing context.

## ness_app.h — the full app (every one has a default)

- `ness_app_init()` — once, at start.
- `ness_app_draw(c, w, h)` — draws a frame.
- `ness_app_mouse(type, x, y, clicks, mods)` — a press, drag, release or right-click (`NESS_MOUSE_*`, `NESS_KEY_*`).
- `ness_app_mouse_moved(x, y)` — the mouse moved with no button down.
- `ness_app_scroll(x, y, dx, dy)` — the wheel or the trackpad.
- `ness_app_key_command(sel)` — an AppKit selector: `insertNewline:`, `deleteBackward:`, `moveLeft:`…
- `ness_app_typed(utf8)` — typed text.
- `ness_app_composing(utf8)` — the input method's text that is not yet committed.
- `ness_app_caret(&x, &y, &h)` — where the caret is, for the input method.
- `ness_app_cursor(x, y)` — which cursor to show (`NESS_CURSOR_*`).
- `ness_app_menu(tag)` — a menu bar item was picked (the items come from `NESS_APP_MENUS`).
- `ness_app_menu_checked(tag)` — 1 if the item shows a tick.
- `ness_app_can_quit()` — 1 if the app may quit now.
- `ness_app_wakeup()` — on the main thread, after `ness_wakeup_from_thread()`.
- `ness_app_file_dropped(path)` — a file was dropped on the window. Mac only.
- `ness_app_files_changed()` — something was made, renamed or deleted under `ness_watch_folder`.
- `NESS_APP_SIZE[2]` — the window's first width and height. 1280 × 820 if the app does not set it.
- `ness_app_headless(argc, argv)` — 0 or more runs without a window and exits with that code. -1 opens the window.
- `ness_wakeup_from_thread()` — from any thread: calls `ness_app_wakeup` on the main thread.
- `ness_gpu_memory()` — how much memory the GPU may use.

## Canvas

- `NessCanvas c` — where everything is drawn. The window hands one to `ness_app_draw` every frame.
- `ness_canvas_new(w, h, scale)`, `ness_canvas_free(c)` — an off-screen canvas, w × h points at scale pixels per point.
- `ness_canvas_resize(c, w, h, scale)` — the same canvas if the size is unchanged (its pixels kept), else a new one. The window keeps one this way.
- `ness_canvas_pixels(c, &stride, &pw, &ph)` — its RGBA pixels. `ness_canvas_image(c)` — a copy as an image.
- `ness_save(c)`, `ness_restore(c)` — keep and bring back colours, clip, shadow and moves.
- `ness_clip(c, r)`, `ness_clip_path(c)`, `ness_clip_bounds(c)` — draw only inside r or the path. The area left.
- `ness_translate(c, dx, dy)`, `ness_scale(c, sx, sy)`, `ness_alpha(c, a)` — move, scale, fade what follows.
- `ness_fill_color(c, hex, a)`, `ness_stroke_color(c, hex, a)`, `ness_line_width(c, w)` — colours and line width.
- `ness_round_caps(c)`, `ness_round_joins(c)`, `ness_line_dash(c, phase, lengths, n)` — line ends, corners, dashes.
- `ness_shadow(c, dx, dy, blur, hex, a)` — a shadow under what follows. a 0 turns it off.
- `ness_move_to`, `ness_line_to`, `ness_curve_to`, `ness_arc`, `ness_arc_to`, `ness_close_path` — build a path.
- `ness_add_rect(c, r)`, `ness_add_ellipse(c, r)`, `ness_add_rounded_rect(c, r, radius)` — add a shape to the path.
- `ness_fill_path(c)`, `ness_stroke_path(c)`, `ness_fill_stroke_path(c)` — paint the path.
- `ness_fill_ellipse(c, r)`, `ness_stroke_ellipse(c, r)`, `ness_stroke_rect(c, r)` — one shape at once.
- `ness_gradient_rect(c, r, NESS_GRADIENT2(top, bottom))`, `ness_gradient_fill(c, r, …)` — a top-to-bottom gradient in r, or in the path.
- `ness_image_load(path, max_px)` — a picture from a file (PNG, icns and JPEG on every system, other formats on the Mac). max_px 0 keeps its full size.
- `ness_image_width`, `ness_image_height`, `ness_image_crop(im, r)`, `ness_image_free(im)`.
- `ness_image_save_png(im, path)` — writes a PNG, in C.
- `ness_draw_image(c, im, r)` — draws a picture into r.

## Drawing

- `ness_rect(x, y, w, h)` — a rectangle, from the top left. `ness_rect_contains(r, x, y)` tests a point. `ness_rect_inset(r, dx, dy)` shrinks it.
- `ness_fonts_init(size)` — loads the fonts. `ness_font_ascent(NESS_FONT_*)` — how far a font reaches above the baseline.
- `ness_fill_rect(c, r, hex, a)` — a filled rectangle.
- `ness_horizontal_line(c, x0, x1, y, hex, a)`, `ness_vertical_line(c, x, y0, y1, hex, a)` — 1 px lines.
- `ness_icon(c, NESS_ICON_*, cx, cy, size, hex, a)` — play, pause, stop, bug, sidebar, console, step over/into/out, search, map.
- `ness_marker(c, r, top, bottom, border)` — a flag-shaped marker.
- `ness_bulb(c, r)` — a light bulb.
- `ness_severity_icon(c, sev, x, y)` — a red error or yellow warning dot.
- `ness_disclosure_triangle(c, x, y, open)` — ▸ or ▾.
- `ness_ease(&off, &t0, ms)` — an offset that eases to 0 over ms.

## Text

- `ness_text_width(font, s)` — the width of s.
- `ness_draw_text(c, font, s, x, baseline, hex, a)` — one line of text. Returns its width.
- `ness_draw_text_cut(c, font, s, x, baseline, maxw, hex, a)` — cut with … past maxw. Hovering shows all of it.
- `ness_cut_text_mute(on)`, `ness_cut_text_keep(redo)`, `ness_cut_text_full(i)` — the cut texts of this frame.
- `ness_draw_text_embossed(c, font, s, x, baseline, maxw, hex, shadow, alpha, dy)` — text with a light shadow.
- `ness_draw_text_wrapped(c, font, s, x, y, w, line_h, hex)` — wrapped text. Returns its height.
- `ness_draw_mono(c, font, x, baseline, s, n, cls, solid, col0, ncols, cw)` — monospaced text coloured by token class.
- `ness_draw_mono_gaps(…, gb, gw, ng)` — the same, with gaps (inlay hints).
- `ness_draw_mono_cut(c, x, baseline, s, hex, maxw)` — monospaced, cut with ….
- `ness_wrap(font, s, n, w)` — line breaks into `ness_line_starts` and `ness_line_ends`. Returns the line count.
- `ness_wrap_lines(font, s, n, w, brk, maxb, &nb)` — the same into your own array. Returns the height.
- `ness_text_line(c, font, s, a, b, x, baseline, hex)` — draws bytes a to b of s.
- `ness_paragraph(c, font, s, x, y, w, hex, clip)` — a wrapped paragraph. c NULL only measures. Returns the y under it.
- `ness_markdown(c, s, x, y, w, hex, clip, &owner)` — markdown: headings, lists, quotes, tables, inline **bold** and `code`, code blocks with colours and Copy.
- `ness_markdown_code(i, &s, &n)` — the text of code block i, for Copy.
- `ness_markdown_plain(s, out, cap)` — one line with the marks dropped and `$\to$` turned into →.
- `ness_frame_begin()` — call before each frame: forgets the last frame's code blocks.

## Code colours

- `ness_highlight_line(tag, s, n, cls, &state)` — colours one line of a ``` block by its tag (c, cpp, go, sql, shell, markdown…).
- `ness_lex_line(lang, s, n, cls, state)` — the same by language id. Returns the state for the next line.
- `ness_lang_count()`, `ness_lang_get(id)`, `ness_lang_label(id)` — the languages.
- `ness_lang_by_id("c")`, `ness_lang_from_name("a.c")`, `ness_lang_detect(name, head, n)` — find a language.
- `ness_lang_keyword_class(L, s, n)`, `ness_lang_is_header(L, name)`, `ness_lang_snippet(L, trigger, n)`, `ness_lang_shebang_command(head, n, out, cap)`.
- New languages: put a `.lang` file in `languages/`, or in the app's support folder under `languages/`. A compiler without `#embed` reads them from `languages/` when the app runs.

## Clicks

- `ness_click_zone(r, id, arg, enabled)` — makes r clickable this frame.
- `ness_click_zone_at(x, y)` — the zone under a point, or -1.
- `ness_is_pressed(id, arg)` — 1 while that zone is held down.
- `ness_handle_click(id, arg)` — passes on a click on a framework widget (`NESS_ZONE_*`). Returns 1 if it was one.
- `ness_selection_begin/move/clear/hit/active/contains/find/text/draw` — selecting the text of the page with the mouse.
- `ness_tooltip(c)` — draws the hover tooltip.
- `ness_access_name(x, y, NESS_ACCESS_BUTTON, "Play")` — what VoiceOver says for the zone at x, y, if it has no text of its own. Mac only.

## Buttons and controls

- `ness_push_button(c, x, y, h, icon, label, NESS_BUTTON_*, enabled, id, arg)` — a toolbar button. `ness_push_button_width` gives its width.
- `ness_small_button(c, r, label, id, arg)` — a small grey button.
- `ness_close_button(c, r, show, id, arg)` — the round ✕, always on the left of what it closes.
- `ness_segmented_tabs(c, x, y, h, labels, ids, n, sel, hot, maxw)` — tabs joined in one bar.
- `ness_segmented_buttons(c, &x, y, labels, args, n, sel, hot)` — a segmented choice.
- `ness_pill(c, x, y, label, on, id, arg, maxw)` — a rounded toggle.
- `ness_pills(c, pills, n, x, y, w)`, `ness_pills_rows(pills, n, w)` — pills in rows that wrap.
- `ness_checkbox(c, x, y, on)` — a 13 px checkbox.
- `ness_badge(c, s, x, y, maxw, bg, fg, border, bold)` — a coloured label. Returns its width.
- `ness_counts(c, right, y, errors, warnings, ok, id, arg)` — error and warning counters.
- `ness_hint(c, r, label)` — an inlay hint box, like the editor's parameter names.
- `ness_progress_bar(c, r, frac)` — a bar filled to frac.
- `ness_stat_tile(c, r, label, value, note)` — a stat tile.
- `ness_line_chart(c, r, title, value, peak, data, cap, n, head, maxv, hex)` — a line chart of a ring of samples.
- `ness_format_bytes(out, cap, bytes)` — "1.2 GB".

## Lists and headers

- `ness_list_row(c, r, sel, NESS_ROW_PLAIN/SIDEBAR/RULED)` — a row's background.
- `ness_list_heading(c, x, y, w, title)` — a grey caps heading.
- `ness_list_item(c, r, title, sel, id, arg)` — a side panel's row.
- `ness_section_header(c, r, title)` — a section's header bar.
- `ness_header_arrow(c, header, at_right, "◀", id, arg)` — the blue fold arrow in a header.

## Scroll bars

- `ness_scrollbar(c, view, content_h, &sy)` — a vertical scroll bar for view.
- `ness_scrollbar_at(c, view, track, frac, &v, vmax, inv, horizontal)` — one at a track you choose.
- `ness_scrollbar_thumb(c, r, on)` — just the thumb.
- `ness_scrollbar_hit/press/drag/wheel(x, y, …)` — pass the mouse to the scroll bars.

## Text editing

- `NessTextEdit` — UTF-8 text with caret and anchor.
- `ness_edit_set(e, a, b, s, n)` — replaces bytes a to b.
- `ness_edit_insert(e, s)` — types over the selection.
- `ness_edit_command(e, sel)` — moveLeft:, deleteWordBackward:, selectAll:… Returns 1 if it was one.
- `ness_edit_click(e, at, clicks, shift)` — places the caret, selects a word (2 clicks) or the line (3).
- `ness_edit_drag(e, at)` — extends the selection.
- `ness_edit_selected(e, &n)` — the selected text.
- `ness_text_field(c, r, e, placeholder, focused, id)` — a one-line field. Returns the caret's x.
- `ness_text_field_index(r, e, x)` — the byte under x.
- `ness_text_area(c, r, e, marked, placeholder, focused, maxl, id, caret)` — a wrapped text area.
- `ness_text_area_lines(e, marked, w)`, `ness_text_area_index(r, e, maxl, x, y)` — its line count, and the byte under a point.

## Tabs and the reader

- `ness_tabs(c, r, bg, n, cur, other, keep, name, hot_tab, hot_close)` — a tab strip.
- `ness_reader_keep(doc)` — one document that stays as the first tab, with no ✕.
- `ness_reader_show(doc, right)` — opens doc as a tab, or in the right half.
- `ness_reader_close_tab(i)`, `ness_reader_close_others(keep, right_only)` — close tabs.
- `ness_reader_split(i)` — tab i in the right half. -1 makes it one half again.
- `ness_reader_focus_at(x, y)`, `ness_reader_menu(i, x, y)` — focus a half. The right-click menu of a tab.
- `ness_reader_draw(c, r, doc_text, page_draw)` — draws the tabs and the pages.

## Drag to reorder

- `NessOrder` — your strips: which item a zone is, where it is now, and how to move it.
- `ness_reorder_press(zone, x, &order)`, `ness_reorder_drag(x, &order)`, `ness_reorder_release()`, `ness_reorder_mark(c, &order)` — press, follow the mouse, drop, shade.
- `ness_order_reset(o, n)`, `ness_order_position(o, n, id)`, `ness_order_move(o, n, id, to)` — an order array.

## Table columns

- `ness_columns_layout(&k, table, x0, x1, widths, n, movable)` — lays out the columns.
- `ness_columns_header(c, &k, bar, labels, zoom)`, `ness_columns_edges(c, &k, y0, y1, line)` — draw them.
- `ness_column_width(&k, i)`, `ness_column_fit(&k, i, right)` — a column's width, and its content's edge for a double-click fit.
- `ness_columns_press/drag/target/order/move(…)` — resize by an edge, move by a title.
- `ness_columns_reset(table)` — back to the default order and widths. `ness_columns_state` holds them for saving.
- `ness_split_edge(table, x, y0, y1)` — a two-pane split that drags like a column edge.

## Docked sections

- `ness_dock_define(k, n, &layout, &narrow, narrow_w)` — dock k's sections and default layout.
- `ness_dock_draw(c, r, k, sections, ctx)` — draws them.
- `ness_dock_press/drag/release(…)` — move a section by its title, resize by the lines between.
- `ness_dock_get(k)`, `ness_dock_reset(k)`, `ness_dock_save(&buf)`, `ness_dock_load(json)` — the layout.

## Side panes and the status bar

- `ness_panes_layout(panes, n, area, min_center, out)` — lays out side panes. Returns the center.
- `ness_panes_draw(c, header)`, `ness_pane_header(c, header, title, i)`, `ness_panes_inset(right)` — draw them.
- `ness_panes_press/drag/release/cursor(…)` — drag a divider; dragging it far in closes the pane.
- `ness_status_bar(c, r)` — the status bar.
- `ness_status_arrow(c, arrow, bar, open, right, id, arg)` — its ▲ that opens a panel.
- `ness_panel_header(c, header)`, `ness_panel_fold_button(c, r, right, id, arg)` — the panel's header and its ▼.

## The window and the system

- `ness_platform_bind(&platform, w)` — the shell's functions.
- `ness_redraw()`, `ness_redraw_rect(x, y, w, h)` — draw again soon.
- `ness_window_title(t)`, `ness_window_close()`. `ness_window_new()` starts the app once more.
- `ness_popup_menu(items, n, x, y)` — a menu: `-` separator, `!x` greyed out, `>Title` … `<` submenu, `~x` / `~✓ x` an option that stays open. Returns the action picked, or -1.
- `ness_menu_toggled(i)` — 1 if option i was ticked or unticked.
- `ness_alert(msg, info, b1, b2, b3)` — an alert. Returns the button pressed.
- `ness_prompt(msg, default)` — asks for a line of text.
- `ness_open_panel()`, `ness_save_panel(name)` — a folder browser to choose a file or folder, or where to save.
- `ness_clipboard_set(s, n)`, `ness_clipboard_get(&n)`, `ness_clipboard_image(png_out)`, `ness_clipboard_set_image(path)`.
- `ness_open_file(path)`, `ness_reveal_in_finder(path)`, `ness_move_to_trash(path)`, `ness_watch_folder(root)`.
- `ness_resource(name, out, cap)` — the path of a file in the app bundle, or in `share` next to the program on Linux.
- `ness_set_shortcut(tag, key, mods)` — a menu item's key.

## JSON and helpers

- `ness_json_parse(&arena, s, n)`, `ness_json_free(&arena)` — parse JSON, then free it all.
- `ness_json_get(o, key)`, `ness_json_at(a, i)`, `ness_json_length(v)` — walk it.
- `ness_json_string(o, key, def)`, `ness_json_number(o, key, def)`, `ness_json_bool(o, key, def)` — read values.
- `ness_buffer_add(b, s)`, `ness_buffer_add_n`, `ness_buffer_add_json_string`, `ness_buffer_add_number`, `ness_buffer_add_int`, `ness_buffer_free` — build text.
- `ness_base64_decode(s, out, cap)`.
- `ness_malloc`, `ness_calloc`, `ness_realloc`, `ness_strdup` — allocation that stops the app if memory runs out.
- `ness_now_ms()`, `ness_app_support_dir(out, cap)`, `NESS_MIN`, `NESS_MAX`, `NESS_CLAMP`, `NESS_COUNT_OF`, `NESS_GROW`.

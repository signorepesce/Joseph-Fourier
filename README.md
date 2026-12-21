# Joseph Fourier

Every framework command, one line each.

## Build

Compile every `.c` file of this folder with the shell of the system. Here the framework is in `fourier/` next to your `app.c`, and `APP_NAME` is the window's name.

- Mac: `clang -fobjc-arc -O2 -Ifourier -DAPP_NAME='"My App"' app.c fourier/*.c fourier/macos/*.c fourier/macos/*.m -framework Cocoa -framework CoreServices -framework ImageIO -framework Metal -o app`
- Linux: `cc -std=c11 -O2 -Ifourier -DAPP_NAME='"My App"' app.c fourier/*.c fourier/linux/*.c -lm -lpthread -o app`. It needs an X server (or XWayland) and the DejaVu fonts, no libraries.
- `tests/run` — the tests, without a screen on the Mac. On Linux it also opens windows in Xvfb and clicks them.
- `podman build -t fourier-test tests` — once, and `tests/run` on the Mac runs the Linux tests too.

## fourier.h — the simple layer

- `fo_on_start()` — yours, optional: runs once before the first frame.
- `fo_on_draw()` — yours: draws the whole window, every frame.
- `fo_text(x, y, style, fmt, ...)` — printf-style text with its top at y. Style is `FO_TEXT`, `FO_BOLD`, `FO_SMALL` or `FO_TITLE`.
- `fo_fill(r, 0xRRGGBB)` — fills a rectangle.
- `fo_button(r, label)` — a button. Returns 1 on the frame it is clicked.
- `fo_toggle(r, label, &on)` — a pill that flips `on`. Returns 1 when clicked.
- `fo_slider(r, &v)` — a slider, v from 0 to 1. Returns 1 when it moves.
- `fo_arrow_left(r)`, `fo_arrow_right(r)`, `fo_arrow_up(r)`, `fo_arrow_down(r)` — blue arrows. Each returns 1 when clicked.
- `fo_width()`, `fo_height()` — the window's size.
- `fo_canvas()` — this frame's drawing context.

## fo_app.h — the full app (every one has a default)

- `fo_app_init()` — once, at start.
- `fo_app_draw(c, w, h)` — draws a frame.
- `fo_app_mouse(type, x, y, clicks, mods)` — a press, drag, release or right-click (`FO_MOUSE_*`, `FO_KEY_*`).
- `fo_app_mouse_moved(x, y)` — the mouse moved with no button down.
- `fo_app_scroll(x, y, dx, dy)` — the wheel or the trackpad.
- `fo_app_key_command(sel)` — an AppKit selector: `insertNewline:`, `deleteBackward:`, `moveLeft:`…
- `fo_app_typed(utf8)` — typed text.
- `fo_app_composing(utf8)` — the input method's text that is not yet committed.
- `fo_app_caret(&x, &y, &h)` — where the caret is, for the input method.
- `fo_app_cursor(x, y)` — which cursor to show (`FO_CURSOR_*`).
- `fo_app_menu(tag)` — a menu bar item was picked (the items come from `FO_APP_MENUS`).
- `fo_app_menu_checked(tag)` — 1 if the item shows a tick.
- `fo_app_can_quit()` — 1 if the app may quit now.
- `fo_app_wakeup()` — on the main thread, after `fo_wakeup_from_thread()`.
- `fo_app_file_dropped(path)` — a file was dropped on the window. Mac only.
- `fo_app_files_changed()` — something was made, renamed or deleted under `fo_watch_folder`.
- `FO_APP_SIZE[2]` — the window's first width and height. 1280 × 820 if the app does not set it.
- `fo_app_headless(argc, argv)` — 0 or more runs without a window and exits with that code. -1 opens the window.
- `fo_wakeup_from_thread()` — from any thread: calls `fo_app_wakeup` on the main thread.
- `fo_gpu_memory()` — how much memory the GPU may use.

## Canvas

- `FoCanvas c` — where everything is drawn. The window hands one to `fo_app_draw` every frame.
- `fo_canvas_new(w, h, scale)`, `fo_canvas_free(c)` — an off-screen canvas, w × h points at scale pixels per point.
- `fo_canvas_resize(c, w, h, scale)` — the same canvas if the size is unchanged (its pixels kept), else a new one. The window keeps one this way.
- `fo_canvas_pixels(c, &stride, &pw, &ph)` — its RGBA pixels. `fo_canvas_image(c)` — a copy as an image.
- `fo_save(c)`, `fo_restore(c)` — keep and bring back colours, clip, shadow and moves.
- `fo_clip(c, r)`, `fo_clip_path(c)`, `fo_clip_bounds(c)` — draw only inside r or the path. The area left.
- `fo_translate(c, dx, dy)`, `fo_scale(c, sx, sy)`, `fo_alpha(c, a)` — move, scale, fade what follows.
- `fo_fill_color(c, hex, a)`, `fo_stroke_color(c, hex, a)`, `fo_line_width(c, w)` — colours and line width.
- `fo_round_caps(c)`, `fo_round_joins(c)`, `fo_line_dash(c, phase, lengths, n)` — line ends, corners, dashes.
- `fo_shadow(c, dx, dy, blur, hex, a)` — a shadow under what follows. a 0 turns it off.
- `fo_move_to`, `fo_line_to`, `fo_curve_to`, `fo_arc`, `fo_arc_to`, `fo_close_path` — build a path.
- `fo_add_rect(c, r)`, `fo_add_ellipse(c, r)`, `fo_add_rounded_rect(c, r, radius)` — add a shape to the path.
- `fo_fill_path(c)`, `fo_stroke_path(c)`, `fo_fill_stroke_path(c)` — paint the path.
- `fo_fill_ellipse(c, r)`, `fo_stroke_ellipse(c, r)`, `fo_stroke_rect(c, r)` — one shape at once.
- `fo_gradient_rect(c, r, FO_GRADIENT2(top, bottom))`, `fo_gradient_fill(c, r, …)` — a top-to-bottom gradient in r, or in the path.
- `fo_image_load(path, max_px)` — a picture from a file (PNG, icns and JPEG on every system, other formats on the Mac). max_px 0 keeps its full size.
- `fo_image_width`, `fo_image_height`, `fo_image_crop(im, r)`, `fo_image_free(im)`.
- `fo_image_save_png(im, path)` — writes a PNG, in C.
- `fo_draw_image(c, im, r)` — draws a picture into r.

## Drawing

- `fo_rect(x, y, w, h)` — a rectangle, from the top left. `fo_rect_contains(r, x, y)` tests a point. `fo_rect_inset(r, dx, dy)` shrinks it.
- `fo_fonts_init(size)` — loads the fonts. `fo_font_ascent(FO_FONT_*)` — how far a font reaches above the baseline.
- `fo_fill_rect(c, r, hex, a)` — a filled rectangle.
- `fo_horizontal_line(c, x0, x1, y, hex, a)`, `fo_vertical_line(c, x, y0, y1, hex, a)` — 1 px lines.
- `fo_icon(c, FO_ICON_*, cx, cy, size, hex, a)` — play, pause, stop, bug, sidebar, console, step over/into/out, search, map.
- `fo_marker(c, r, top, bottom, border)` — a flag-shaped marker.
- `fo_bulb(c, r)` — a light bulb.
- `fo_severity_icon(c, sev, x, y)` — a red error or yellow warning dot.
- `fo_disclosure_triangle(c, x, y, open)` — ▸ or ▾.
- `fo_ease(&off, &t0, ms)` — an offset that eases to 0 over ms.

## Text

- `fo_text_width(font, s)` — the width of s.
- `fo_draw_text(c, font, s, x, baseline, hex, a)` — one line of text. Returns its width.
- `fo_draw_text_cut(c, font, s, x, baseline, maxw, hex, a)` — cut with … past maxw. Hovering shows all of it.
- `fo_cut_text_mute(on)`, `fo_cut_text_keep(redo)`, `fo_cut_text_full(i)` — the cut texts of this frame.
- `fo_draw_text_embossed(c, font, s, x, baseline, maxw, hex, shadow, alpha, dy)` — text with a light shadow.
- `fo_draw_text_wrapped(c, font, s, x, y, w, line_h, hex)` — wrapped text. Returns its height.
- `fo_draw_mono(c, font, x, baseline, s, n, cls, solid, col0, ncols, cw)` — monospaced text coloured by token class.
- `fo_draw_mono_gaps(…, gb, gw, ng)` — the same, with gaps (inlay hints).
- `fo_draw_mono_cut(c, x, baseline, s, hex, maxw)` — monospaced, cut with ….
- `fo_wrap(font, s, n, w)` — line breaks into `fo_line_starts` and `fo_line_ends`. Returns the line count.
- `fo_wrap_lines(font, s, n, w, brk, maxb, &nb)` — the same into your own array. Returns the height.
- `fo_text_line(c, font, s, a, b, x, baseline, hex)` — draws bytes a to b of s.
- `fo_paragraph(c, font, s, x, y, w, hex, clip)` — a wrapped paragraph. c NULL only measures. Returns the y under it.
- `fo_markdown(c, s, x, y, w, hex, clip, &owner)` — markdown: headings, lists, quotes, tables, inline **bold** and `code`, code blocks with colours and Copy.
- `fo_markdown_code(i, &s, &n)` — the text of code block i, for Copy.
- `fo_markdown_plain(s, out, cap)` — one line with the marks dropped and `$\to$` turned into →.
- `fo_frame_begin()` — call before each frame: forgets the last frame's code blocks.

## Code colours

- `fo_highlight_line(tag, s, n, cls, &state)` — colours one line of a ``` block by its tag (c, cpp, go, sql, shell, markdown…).
- `fo_lex_line(lang, s, n, cls, state)` — the same by language id. Returns the state for the next line.
- `fo_lang_count()`, `fo_lang_get(id)`, `fo_lang_label(id)` — the languages.
- `fo_lang_by_id("c")`, `fo_lang_from_name("a.c")`, `fo_lang_detect(name, head, n)` — find a language.
- `fo_lang_keyword_class(L, s, n)`, `fo_lang_is_header(L, name)`, `fo_lang_snippet(L, trigger, n)`, `fo_lang_shebang_command(head, n, out, cap)`.
- New languages: put a `.lang` file in `languages/`, or in the app's support folder under `languages/`. A compiler without `#embed` reads them from `languages/` when the app runs.

## Clicks

- `fo_click_zone(r, id, arg, enabled)` — makes r clickable this frame.
- `fo_click_zone_at(x, y)` — the zone under a point, or -1.
- `fo_is_pressed(id, arg)` — 1 while that zone is held down.
- `fo_handle_click(id, arg)` — passes on a click on a framework widget (`FO_ZONE_*`). Returns 1 if it was one.
- `fo_selection_begin/move/clear/hit/active/contains/find/text/draw` — selecting the text of the page with the mouse.
- `fo_tooltip(c)` — draws the hover tooltip.
- `fo_access_name(x, y, FO_ACCESS_BUTTON, "Play")` — what VoiceOver says for the zone at x, y, if it has no text of its own. Mac only.

## Buttons and controls

- `fo_push_button(c, x, y, h, icon, label, FO_BUTTON_*, enabled, id, arg)` — a toolbar button. `fo_push_button_width` gives its width.
- `fo_small_button(c, r, label, id, arg)` — a small grey button.
- `fo_close_button(c, r, show, id, arg)` — the round ✕, always on the left of what it closes.
- `fo_segmented_tabs(c, x, y, h, labels, ids, n, sel, hot, maxw)` — tabs joined in one bar.
- `fo_segmented_buttons(c, &x, y, labels, args, n, sel, hot)` — a segmented choice.
- `fo_pill(c, x, y, label, on, id, arg, maxw)` — a rounded toggle.
- `fo_pills(c, pills, n, x, y, w)`, `fo_pills_rows(pills, n, w)` — pills in rows that wrap.
- `fo_checkbox(c, x, y, on)` — a 13 px checkbox.
- `fo_badge(c, s, x, y, maxw, bg, fg, border, bold)` — a coloured label. Returns its width.
- `fo_counts(c, right, y, errors, warnings, ok, id, arg)` — error and warning counters.
- `fo_hint(c, r, label)` — an inlay hint box, like the editor's parameter names.
- `fo_progress_bar(c, r, frac)` — a bar filled to frac.
- `fo_stat_tile(c, r, label, value, note)` — a stat tile.
- `fo_line_chart(c, r, title, value, peak, data, cap, n, head, maxv, hex)` — a line chart of a ring of samples.
- `fo_format_bytes(out, cap, bytes)` — "1.2 GB".

## Lists and headers

- `fo_list_row(c, r, sel, FO_ROW_PLAIN/SIDEBAR/RULED)` — a row's background.
- `fo_list_heading(c, x, y, w, title)` — a grey caps heading.
- `fo_list_item(c, r, title, sel, id, arg)` — a side panel's row.
- `fo_section_header(c, r, title)` — a section's header bar.
- `fo_header_arrow(c, header, at_right, "◀", id, arg)` — the blue fold arrow in a header.

## Scroll bars

- `fo_scrollbar(c, view, content_h, &sy)` — a vertical scroll bar for view.
- `fo_scrollbar_at(c, view, track, frac, &v, vmax, inv, horizontal)` — one at a track you choose.
- `fo_scrollbar_thumb(c, r, on)` — just the thumb.
- `fo_scrollbar_hit/press/drag/wheel(x, y, …)` — pass the mouse to the scroll bars.

## Text editing

- `FoTextEdit` — UTF-8 text with caret and anchor.
- `fo_edit_set(e, a, b, s, n)` — replaces bytes a to b.
- `fo_edit_insert(e, s)` — types over the selection.
- `fo_edit_command(e, sel)` — moveLeft:, deleteWordBackward:, selectAll:… Returns 1 if it was one.
- `fo_edit_click(e, at, clicks, shift)` — places the caret, selects a word (2 clicks) or the line (3).
- `fo_edit_drag(e, at)` — extends the selection.
- `fo_edit_selected(e, &n)` — the selected text.
- `fo_text_field(c, r, e, placeholder, focused, id)` — a one-line field. Returns the caret's x.
- `fo_text_field_index(r, e, x)` — the byte under x.
- `fo_text_area(c, r, e, marked, placeholder, focused, maxl, id, caret)` — a wrapped text area.
- `fo_text_area_lines(e, marked, w)`, `fo_text_area_index(r, e, maxl, x, y)` — its line count, and the byte under a point.

## Tabs and the reader

- `fo_tabs(c, r, bg, n, cur, other, keep, name, hot_tab, hot_close)` — a tab strip.
- `fo_reader_keep(doc)` — one document that stays as the first tab, with no ✕.
- `fo_reader_show(doc, right)` — opens doc as a tab, or in the right half.
- `fo_reader_close_tab(i)`, `fo_reader_close_others(keep, right_only)` — close tabs.
- `fo_reader_split(i)` — tab i in the right half. -1 makes it one half again.
- `fo_reader_focus_at(x, y)`, `fo_reader_menu(i, x, y)` — focus a half. The right-click menu of a tab.
- `fo_reader_draw(c, r, doc_text, page_draw)` — draws the tabs and the pages.

## Drag to reorder

- `FoOrder` — your strips: which item a zone is, where it is now, and how to move it.
- `fo_reorder_press(zone, x, &order)`, `fo_reorder_drag(x, &order)`, `fo_reorder_release()`, `fo_reorder_mark(c, &order)` — press, follow the mouse, drop, shade.
- `fo_order_reset(o, n)`, `fo_order_position(o, n, id)`, `fo_order_move(o, n, id, to)` — an order array.

## Table columns

- `fo_columns_layout(&k, table, x0, x1, widths, n, movable)` — lays out the columns.
- `fo_columns_header(c, &k, bar, labels, zoom)`, `fo_columns_edges(c, &k, y0, y1, line)` — draw them.
- `fo_column_width(&k, i)`, `fo_column_fit(&k, i, right)` — a column's width, and its content's edge for a double-click fit.
- `fo_columns_press/drag/target/order/move(…)` — resize by an edge, move by a title.
- `fo_columns_reset(table)` — back to the default order and widths. `fo_columns_state` holds them for saving.
- `fo_split_edge(table, x, y0, y1)` — a two-pane split that drags like a column edge.

## Docked sections

- `fo_dock_define(k, n, &layout, &narrow, narrow_w)` — dock k's sections and default layout.
- `fo_dock_draw(c, r, k, sections, ctx)` — draws them.
- `fo_dock_press/drag/release(…)` — move a section by its title, resize by the lines between.
- `fo_dock_get(k)`, `fo_dock_reset(k)`, `fo_dock_save(&buf)`, `fo_dock_load(json)` — the layout.

## Side panes and the status bar

- `fo_panes_layout(panes, n, area, min_center, out)` — lays out side panes. Returns the center.
- `fo_panes_draw(c, header)`, `fo_pane_header(c, header, title, i)`, `fo_panes_inset(right)` — draw them.
- `fo_panes_press/drag/release/cursor(…)` — drag a divider; dragging it far in closes the pane.
- `fo_status_bar(c, r)` — the status bar.
- `fo_status_arrow(c, arrow, bar, open, right, id, arg)` — its ▲ that opens a panel.
- `fo_panel_header(c, header)`, `fo_panel_fold_button(c, r, right, id, arg)` — the panel's header and its ▼.

## The window and the system

- `fo_platform_bind(&platform, w)` — the shell's functions.
- `fo_redraw()`, `fo_redraw_rect(x, y, w, h)` — draw again soon.
- `fo_window_title(t)`, `fo_window_close()`. `fo_window_new()` starts the app once more.
- `fo_popup_menu(items, n, x, y)` — a menu: `-` separator, `!x` greyed out, `>Title` … `<` submenu, `~x` / `~✓ x` an option that stays open. Returns the action picked, or -1.
- `fo_menu_toggled(i)` — 1 if option i was ticked or unticked.
- `fo_alert(msg, info, b1, b2, b3)` — an alert. Returns the button pressed.
- `fo_prompt(msg, default)` — asks for a line of text.
- `fo_open_panel()`, `fo_save_panel(name)` — a folder browser to choose a file or folder, or where to save.
- `fo_clipboard_set(s, n)`, `fo_clipboard_get(&n)`, `fo_clipboard_image(png_out)`, `fo_clipboard_set_image(path)`.
- `fo_open_file(path)`, `fo_reveal_in_finder(path)`, `fo_move_to_trash(path)`, `fo_watch_folder(root)`.
- `fo_resource(name, out, cap)` — the path of a file in the app bundle, or in `share` next to the program on Linux.
- `fo_set_shortcut(tag, key, mods)` — a menu item's key.

## JSON and helpers

- `fo_json_parse(&arena, s, n)`, `fo_json_free(&arena)` — parse JSON, then free it all.
- `fo_json_get(o, key)`, `fo_json_at(a, i)`, `fo_json_length(v)` — walk it.
- `fo_json_string(o, key, def)`, `fo_json_number(o, key, def)`, `fo_json_bool(o, key, def)` — read values.
- `fo_buffer_add(b, s)`, `fo_buffer_add_n`, `fo_buffer_add_json_string`, `fo_buffer_add_number`, `fo_buffer_add_int`, `fo_buffer_free` — build text.
- `fo_base64_decode(s, out, cap)`.
- `fo_malloc`, `fo_calloc`, `fo_realloc`, `fo_strdup` — allocation that stops the app if memory runs out.
- `fo_now_ms()`, `fo_app_support_dir(out, cap)`, `FO_MIN`, `FO_MAX`, `FO_CLAMP`, `FO_COUNT_OF`, `FO_GROW`.

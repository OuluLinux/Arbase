# Arbase hooks: every touched upstream file

Rule (UPSTREAM.md, rule 5): every change to an upstream file is listed here, with the reason and the task that made it. Keep the list short: a hook is a few lines that call into a `cubase_*` file.

| File | Hook | Reason | Task |
|---|---|---|---|
| `gtk2_ardour/ui_config_vars.inc.h` | adds `UI_CONFIG_VARIABLE (std::string, ui_style, "ui-style", "ardour")` at the end of the list | the ui-style switch | 3.1 |
| `gtk2_ardour/rc_option_editor.cc` | adds a "UI Style" combo (Ardour / Classic Arranger) in the Appearance page, after the icon-set option; the combo setter shows a "restart needed" message when the value differs from the start-up value | Preferences entry for ui-style; restart prompt | 3.1, 3.2 |
| `gtk2_ardour/editor_mouse.cc` | `button_press_handler`: after the 2-button check, `if (cubase_ui_style_active () && cubase_tool_event (...)) return true;` (includes cubase_edit_tools.h, cubase_ui_style.h) | Classic Arranger edit tools (Glue, Erase, Zoom, Mute) run on the press | 5.6 |
| `gtk2_ardour/editor.h` | public inline `cubase_remove_selected_regions ()` and `cubase_clicked_regionview ()` next to `cubase_zoom_preset` | the tools reach the removal path and the clicked region view, both private | 5.6 |
| `gtk2_ardour/ui_config.cc` | `post_gui_init()` records the start-up style (`cubase_ui_style_snapshot`); `color_file_name()` uses `arbase_cubase` when color-file is the default `dark` and the style is Classic Arranger | the ui-style snapshot and the colour fallback | 3.2 |
| `gtk2_ardour/ui_config.cc` | `load_rc_file()` also loads `arbase_cubase.rc` on top of the upstream rc, when the style is Classic Arranger | Classic Arranger text sizes (4.5) | 4.5 |
| `gtk2_ardour/wscript` | adds `cubase_ui_style.cc` (3.1) and `cubase_layout.cc` (3.3) to `gtk2_ardour_sources`; installs `arbase_cubase.rc` next to `ardour.menus` (4.5) | build the style helper and the layout factories | 3.1, 3.3 |
| `gtk2_ardour/editor.cc` | `#include "cubase_info_line.h"` and `cubase_info_line_attach (*this, ebox_vpacker)` after the toolbar hook (2 lines) | the Classic Arranger Info Line (5.2); nothing is added when the style is ardour | 5.2 |
| `gtk2_ardour/wscript` (5.2 part) | adds `cubase_info_line.cc` to the sources | build the Info Line | 5.2 |
| `.gitignore` | `!/gtk2_ardour/arbase_cubase.rc` after the `*.rc` rule | track the Classic Arranger rc overlay | 4.5 |
| `gtk2_ardour/editor.cc` | `#include "cubase_layout.h"`, and one call `cubase_layout_attach (*this, _editor_list_vbox)` after the list pane is packed in `Editor::Editor` (3 lines) | the Classic Arranger layout factories (no panel yet, so the upstream layout is unchanged) | 3.3 |
| `gtk2_ardour/time_axis_view.cc` | `preset_height (HeightNormal)`: returns `cubase_track_height_normal()` when the style is Classic Arranger (3 rows), upstream otherwise; 2 includes | track header height for the Classic Arranger | 4.2 |
| `gtk2_ardour/editor.cc` | `#include "cubase_toolbar.h"`, and `cubase_toolbar_attach (*this, ebox_vpacker)` before the upstream toolbar is packed in `Editor::setup_toolbar` (2 lines) | the Classic Arranger toolbar row (5.1); nothing is added when the style is ardour | 5.1 |
| `gtk2_ardour/wscript` | adds `cubase_toolbar.cc` to the sources | build the toolbar | 5.1 |
| `libs/widgets/widgets/ardour_icon.h` | appends 12 `CubaseTool*` values (4.3) and 13 `CubaseToolbar*` values (4.6) before `NoIcon` (`NoIcon` changes value; it is only the end marker) | icons for the Classic Arranger edit tools and toolbar | 4.3, 4.6 |
| `libs/widgets/ardour_icon.cc` | `#include "cubase_icons.h"` and 25 `case Cubase*` lines that call `cubase_icon_draw` (12 tools, 13 toolbar items) | draw the Classic Arranger icons | 4.3, 4.6 |
| `libs/widgets/wscript` | adds `cubase_icons.cc` to the widgets sources | build the icon drawing | 4.3 |
| `gtk2_ardour/editor_mixer.cc` | `#include "cubase_inspector.h"`, `#include "cubase_ui_style.h"`, and an early branch in `Editor::show_editor_mixer` that shows the Classic Arranger Inspector in place of the editor-mixer strip (about 16 lines) | the Inspector (5.3); the ardour path is unchanged | 5.3 |
| `gtk2_ardour/mixer_strip.h` | one public accessor `arbase_processor_box()` at the end of the public section, so the Classic Arranger Inspector can show a strip's processor box (Inserts and Sends) | the Inspector (5.3d); no behaviour change | 5.3d |
| `gtk2_ardour/editor.cc` (5.4a) | the ruler label box moves to column 2 and the Track List toolbar takes column 1 of row 0, both only when `cubase_ui_style_active()`; two includes | the Track List toolbar (5.4a); the ardour path is unchanged | 5.4a |
| `gtk2_ardour/route_time_axis.cc` (5.4b) | two includes; a 4-line hook at the end of `RouteTimeAxisView::set_route` that calls `cubase_track_header_apply`; and a 3-line guarded call at the end of `update_track_number_visibility` that calls `cubase_track_header_place_number`. All only when `cubase_ui_style_active()` | the Classic Arranger three-row header and the track number in row 1; the ardour path is unchanged | 5.4b |
| `gtk2_ardour/route_time_axis.h` (5.4b) | one `friend class CubaseTrackHeader;` line | lets the Cubase header module move the protected header widgets | 5.4b |
| `gtk2_ardour/route_ui.h` (5.4b) | one `friend class CubaseTrackHeader;` line | same, for the RouteUI buttons | 5.4b |
| `gtk2_ardour/editor.h` (5.5) | one public inline wrapper `cubase_zoom_preset(ms)` next to `temporal_zoom_session` | the Cubase zoom presets call the upstream preset code | 5.5 |
| `gtk2_ardour/editor.cc` (5.5) | a guarded 3-line call that attaches the zoom preset menu to the zoom-in button (Classic style only), and one include | Cubase zoom presets (right-click the zoom-in button) | 5.5 |
| `gtk2_ardour/editor_actions.cc` (1.7) | a guarded call `cubase_register_actions` in `Editor::register_actions` (Classic style only), and one include | registers the `Arbase/arbase-mute`, `arbase-erase`, `arbase-glue` actions so the harness can bind keys | 1.7 |
| `gtk2_ardour/audio_region_view.cc` (5.6) | two guarded hooks: the region fill and the waveform background use the region colour (Classic style only), and two includes | Cubase Colorize | 5.6 |
| `gtk2_ardour/midi_region_view.cc` (5.6) | one guarded hook in the fill (Classic style only), and two includes | Cubase Colorize | 5.6 |
| `gtk2_ardour/editor_canvas.cc` (5.6) | a guarded block at the top of `Editor::which_mode_cursor` (Classic style only, and only when a Cubase tool is active), and two includes | tool cursors: each Cubase tool shows its own canvas cursor | 5.6 |
| `gtk2_ardour/wscript` (5.3 part) | adds `cubase_inspector.cc` to the sources | build the Inspector | 5.3 |

New files, not upstream: `gtk2_ardour/cubase_region_color.{h,cc}` (5.6, colour preset and region colour in the extra XML), `gtk2_ardour/cubase_project_area.{h,cc}` (5.5, zoom presets), `gtk2_ardour/cubase_edit_tools.{h,cc}` (5.6, edit tools; no MouseMode added), `gtk2_ardour/cubase_track_header.{h,cc}` (5.4b), `gtk2_ardour/cubase_track_list.{h,cc}` (5.4a), `gtk2_ardour/cubase_toolbar.{h,cc}` (5.1), `gtk2_ardour/cubase_info_line.{h,cc}` (5.2), `gtk2_ardour/cubase_inspector.{h,cc}` (5.3), `gtk2_ardour/arbase_cubase.rc` (4.5, text-size overrides), `libs/widgets/cubase_icons.{h,cc}` (4.3, original icons, cairo only), `tools/cubase-icon-render.cc` (4.3 test), `gtk2_ardour/cubase_layout.{h,cc}` (3.3, factories that return 0 for now), `gtk2_ardour/cubase_ui_style.{h,cc}` (3.1; the start-up snapshot and restart check added in 3.2), `gtk2_ardour/themes/arbase_cubase-ardour.colors` (4.1). The theme needs no build change: `gtk2_ardour/wscript` installs `themes/*-ardour.colors`.

Not touched: `gtk2_ardour/configuration_metadata.inc.h`. It is generated by `tools/process-metadata`, but no source file for that generator is in the tree, so the new variable has no metadata (tooltips and search keywords) yet.

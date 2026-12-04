/*
 * Arbase: layout factories for the Classic Arranger style.
 *
 * Upstream code calls these factories and does not contain Cubase layout code.
 * A factory returns 0 to mean "use the upstream panel". Every factory returns 0
 * when ui-style is not "cubase" (see cubase_ui_style.h). The panels themselves are
 * built in phases 5 and 6; until then every factory returns 0.
 *
 * This file is part of Arbase, which is licensed under the GNU GPL v2 or later,
 * the same as Ardour.
 */

#ifndef __gtk2_ardour_cubase_layout_h__
#define __gtk2_ardour_cubase_layout_h__

namespace Gtk {
	class Widget;
	class Box;
}

class Editor;

/** Inspector, to replace the editor-mixer strip (phase 5.3). */
Gtk::Widget* cubase_make_inspector (Editor&);

/** Info Line, to replace the upper info area (phase 5.2). */
Gtk::Widget* cubase_make_info_line (Editor&);

/** Track List, to replace the track header column (phase 5.4). */
Gtk::Widget* cubase_make_track_list (Editor&);

/** Transport panel, to replace the upstream transport bar (phase 6.1). */
Gtk::Widget* cubase_make_transport (Editor&);

/** Track height for the "Normal" preset in the Classic Arranger style: the Track List
 *  header is three rows high (cubase5_main_window.md, Track List). Upstream uses two.
 *  @param button_height height of one track-header button row
 *  @param extra_height  border and frame height of a track
 */
uint32_t cubase_track_height_normal (uint32_t button_height, uint32_t extra_height);

/** Called once from Editor::Editor, after the list pane is packed.
 *  @return true when a Classic Arranger panel was attached to @p list_vbox.
 */
bool cubase_layout_attach (Editor&, Gtk::Box& list_vbox);

#endif /* __gtk2_ardour_cubase_layout_h__ */

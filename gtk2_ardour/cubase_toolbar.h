/*
 * Arbase: the Classic Arranger Project Window toolbar (task 5.1).
 *
 * One row above the upstream toolbar. Items that have an Ardour action are wired; the
 * rest are disabled and marked NEW in their tooltip (see the mapping table in
 * 5-project-window/1-toolbar.md). Built by cubase_toolbar_attach() from Editor::setup_toolbar,
 * only when the style is Classic Arranger.
 *
 * This file is part of Arbase, which is licensed under the GNU GPL v2 or later,
 * the same as Ardour.
 */

#ifndef __gtk2_ardour_cubase_toolbar_h__
#define __gtk2_ardour_cubase_toolbar_h__

namespace Gtk {
	class Box;
}

class Editor;

/** Pack the Classic Arranger toolbar at the top of @p parent (before the upstream toolbar).
 *  Does nothing unless cubase_ui_style_active() is true.
 */
void cubase_toolbar_attach (Editor& editor, Gtk::Box& parent);

#endif /* __gtk2_ardour_cubase_toolbar_h__ */

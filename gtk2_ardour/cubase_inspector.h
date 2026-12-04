/*
 * Arbase: the Classic Arranger Inspector (task 5.3, first part).
 *
 * The left column of the Project Window. It replaces the editor-mixer strip in the Classic
 * Arranger style: the Mixer toggle (5.1) shows and hides it. For an audio track it has the
 * Audio panel: name, Mute, Solo, and collapsible sections. Sections with no Ardour source yet
 * are shown as NEW. Other track types show a placeholder until their panel is split out.
 *
 * This file is part of Arbase, which is licensed under the GNU GPL v2 or later,
 * the same as Ardour.
 */

#ifndef __gtk2_ardour_cubase_inspector_h__
#define __gtk2_ardour_cubase_inspector_h__

namespace Gtk {
	class Widget;
}

class Editor;

/** The Inspector widget for @p editor, created on first use. Only meaningful when
 *  cubase_ui_style_active(); the caller does not call it otherwise.
 */
Gtk::Widget* cubase_inspector_widget (Editor& editor);

#endif /* __gtk2_ardour_cubase_inspector_h__ */

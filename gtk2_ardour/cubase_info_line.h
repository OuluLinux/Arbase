/*
 * Arbase: the Classic Arranger Info Line (task 5.2).
 *
 * A black strip with white text, under the Cubase toolbar. It shows the properties of the
 * selected region: the Audio variant for an audio region, the MIDI variant for a MIDI region.
 * Fields with an existing Ardour property are wired (Name, Start, End, Length, Offset, Mute);
 * the rest are shown disabled and marked NEW (see 5-project-window/2-info-line.md).
 *
 * This file is part of Arbase, which is licensed under the GNU GPL v2 or later,
 * the same as Ardour.
 */

#ifndef __gtk2_ardour_cubase_info_line_h__
#define __gtk2_ardour_cubase_info_line_h__

namespace Gtk {
	class Box;
}

class Editor;

/** Pack the Classic Arranger Info Line into @p parent. Does nothing unless
 *  cubase_ui_style_active() is true.
 */
void cubase_info_line_attach (Editor& editor, Gtk::Box& parent);

#endif /* __gtk2_ardour_cubase_info_line_h__ */

/*
 * Arbase: layout factories for the Classic Arranger style. See cubase_layout.h.
 *
 * This file is part of Arbase, which is licensed under the GNU GPL v2 or later,
 * the same as Ardour.
 */

#include <ytkmm/box.h>
#include <stdint.h>

#include "cubase_layout.h"
#include "cubase_ui_style.h"

Gtk::Widget*
cubase_make_inspector (Editor&)
{
	/* no Classic Arranger panel yet (phase 5.3) */
	return 0;
}

Gtk::Widget*
cubase_make_info_line (Editor&)
{
	return 0; /* phase 5.2 */
}

Gtk::Widget*
cubase_make_track_list (Editor&)
{
	return 0; /* phase 5.4 */
}

Gtk::Widget*
cubase_make_transport (Editor&)
{
	return 0; /* phase 6.1 */
}

uint32_t
cubase_track_height_normal (uint32_t button_height, uint32_t extra_height)
{
	/* three rows: 3 * button_height. The value is "to verify" on a real track (task 5.4). */
	return (3 * button_height) + extra_height;
}

bool
cubase_layout_attach (Editor& editor, Gtk::Box& list_vbox)
{
	if (!cubase_ui_style_active ()) {
		return false;
	}

	Gtk::Widget* inspector = cubase_make_inspector (editor);
	Gtk::Widget* info      = cubase_make_info_line (editor);
	Gtk::Widget* tracks    = cubase_make_track_list (editor);
	Gtk::Widget* transport = cubase_make_transport (editor);

	/* nothing is attached yet: every panel is still upstream */
	if (!inspector && !info && !tracks && !transport) {
		return false;
	}

	(void) list_vbox;
	return true;
}

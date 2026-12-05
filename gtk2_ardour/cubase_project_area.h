/*
 * Copyright (C) 2026 Arbase contributors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifndef __gtk2_ardour_cubase_project_area_h__
#define __gtk2_ardour_cubase_project_area_h__

class Editor;

namespace Gtk {
class Menu;
class Widget;
}

/* Adds the Cubase zoom presets (5.5, zoom step) to the horizontal zoom-in button: a right-click
 * shows Whole, 6 min, 1 min, 30 s, 10 s, 3 s, 1 s. Only used when ui-style is cubase. */
void cubase_zoom_menu_attach (Editor& editor, Gtk::Widget& w);

/* Vertical rows (5.5a): the menu of the Rows button in the Cubase toolbar. Row N = N Normal track heights.
 * Lock Track Heights blocks the row and fit items. The caller pops the menu up. */
Gtk::Menu* cubase_track_rows_menu (Editor& editor);
void cubase_set_track_rows (Editor& editor, int n);
bool cubase_track_heights_locked ();
void cubase_set_track_heights_locked (bool on);

#endif /* __gtk2_ardour_cubase_project_area_h__ */

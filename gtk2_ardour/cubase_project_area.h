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
class Widget;
}

/* Adds the Cubase zoom presets (5.5, zoom step) to the horizontal zoom-in button: a right-click
 * shows Whole, 6 min, 1 min, 30 s, 10 s, 3 s, 1 s. Only used when ui-style is cubase. */
void cubase_zoom_menu_attach (Editor& editor, Gtk::Widget& w);

#endif /* __gtk2_ardour_cubase_project_area_h__ */

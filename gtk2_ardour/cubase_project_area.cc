/*
 * Copyright (C) 2026 Arbase contributors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <ytkmm/menu.h>
#include <ytkmm/menuitem.h>

#include "pbd/i18n.h"

#include "editor.h"
#include "cubase_project_area.h"

namespace {

void
zoom_preset (Editor* ed, int64_t ms)
{
	ed->cubase_zoom_preset (ms);
}

/* The Cubase presets, in the order of the spec. 0 means Whole (the session). */
struct Preset {
	const char* label;
	int64_t ms;
};

const Preset presets[] = {
	{ N_("Whole"), 0 },
	{ N_("6 min"), 6 * 60 * 1000 },
	{ N_("1 min"), 60 * 1000 },
	{ N_("30 s"), 30 * 1000 },
	{ N_("10 s"), 10 * 1000 },
	{ N_("3 s"), 3 * 1000 },
	{ N_("1 s"), 1000 },
};

bool
zoom_menu_press (GdkEventButton* ev, Editor* ed)
{
	if (ev->type != GDK_BUTTON_PRESS || ev->button != 3) {
		return false;
	}
	Gtk::Menu* menu = manage (new Gtk::Menu);
	for (Preset const& p : presets) {
		Gtk::MenuItem* mi = manage (new Gtk::MenuItem (_(p.label)));
		mi->signal_activate ().connect (sigc::bind (sigc::ptr_fun (&zoom_preset), ed, p.ms));
		menu->append (*mi);
	}
	Gtk::MenuItem* manage_item = manage (new Gtk::MenuItem (_("Manage... (NEW, not wired yet)")));
	manage_item->set_sensitive (false);
	menu->append (*manage_item);
	menu->show_all ();
	menu->popup (ev->button, ev->time);
	return true;
}

} /* anonymous namespace */

void
cubase_zoom_menu_attach (Editor& editor, Gtk::Widget& w)
{
	w.add_events (Gdk::BUTTON_PRESS_MASK);
	w.signal_button_press_event ().connect (sigc::bind (sigc::ptr_fun (&zoom_menu_press), &editor), false);
}

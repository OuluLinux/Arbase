/*
 * Copyright (C) 2026 Arbase contributors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <ytkmm/checkmenuitem.h>
#include <ytkmm/menu.h>
#include <ytkmm/menuitem.h>
#include <ytkmm/separatormenuitem.h>

#include "pbd/i18n.h"
#include "pbd/string_convert.h"

#include "actions.h"
#include "editor.h"
#include "enums.h"
#include "time_axis_view.h"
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

/* ---- Vertical rows (Arbase 5.5a) ---- */

namespace {
bool track_heights_locked = false;
}

bool
cubase_track_heights_locked ()
{
	return track_heights_locked;
}

void
cubase_set_track_heights_locked (bool on)
{
	track_heights_locked = on;
}

/* One row is one Normal track height (TimeAxisView::preset_height (HeightNormal)); n rows make n of them. */
void
cubase_set_track_rows (Editor& editor, int n)
{
	if (track_heights_locked || n < 1) {
		return;
	}
	uint32_t const h = TimeAxisView::preset_height (HeightNormal) * n;
	TrackViewList const& views = editor.get_track_views ();
	for (TrackViewList::const_iterator i = views.begin (); i != views.end (); ++i) {
		(*i)->set_height (h, TimeAxisView::HeightPerLane);
	}
}

/* The fit actions (Zoom Tracks Full, Show n tracks) are blocked by the lock too. */
static void
fit_action (char const* name)
{
	if (track_heights_locked) {
		return;
	}
	Glib::RefPtr<Gtk::Action> act = ActionManager::get_action (X_("Editor"), name);
	if (act) {
		act->activate ();
	}
}

Gtk::Menu*
cubase_track_rows_menu (Editor& editor)
{
	Gtk::Menu* menu = Gtk::manage (new Gtk::Menu);
	for (int n = 1; n <= 4; ++n) {
		Gtk::MenuItem* mi = Gtk::manage (new Gtk::MenuItem (string_compose (_("%1 row%2"), n, n == 1 ? "" : "s")));
		mi->signal_activate ().connect ([&editor, n] () { cubase_set_track_rows (editor, n); });
		menu->append (*mi);
	}
	menu->append (*Gtk::manage (new Gtk::SeparatorMenuItem));
	Gtk::MenuItem* full = Gtk::manage (new Gtk::MenuItem (_("Zoom Tracks Full")));
	full->signal_activate ().connect ([] () { fit_action ("fit_all_tracks"); });
	menu->append (*full);
	struct { char const* label; char const* action; } shows[] = {
		{ _("Show 4 Tracks"), "fit_4_tracks" }, { _("Show 8 Tracks"), "fit_8_tracks" }, { _("Show 16 Tracks"), "fit_16_tracks" }
	};
	for (auto const& s : shows) {
		Gtk::MenuItem* mi = Gtk::manage (new Gtk::MenuItem (s.label));
		char const* act = s.action;
		mi->signal_activate ().connect ([act] () { fit_action (act); });
		menu->append (*mi);
	}
	menu->append (*Gtk::manage (new Gtk::SeparatorMenuItem));
	Gtk::CheckMenuItem* lock = Gtk::manage (new Gtk::CheckMenuItem (_("Lock Track Heights")));
	lock->set_active (track_heights_locked);
	lock->signal_toggled ().connect ([lock] () { track_heights_locked = lock->get_active (); });
	menu->append (*lock);
	menu->show_all ();
	return menu;
}

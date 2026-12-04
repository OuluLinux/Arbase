/*
 * Copyright (C) 2026 Arbase contributors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <vector>

#include <ytkmm/box.h>
#include <ytkmm/table.h>

#include "pbd/i18n.h"

#include "widgets/ardour_button.h"
#include "widgets/tooltips.h"

#include "ardour/track.h"

#include "cubase_track_header.h"
#include "route_time_axis.h"

using namespace ARDOUR;
using namespace ArdourWidgets;

/* The member widgets of the header are protected in RouteTimeAxisView and RouteUI; this class is
 * their friend (route_time_axis.h, route_ui.h). It only moves them: nothing is deleted, so the
 * upstream owners stay valid. */
class CubaseTrackHeader
{
public:
	static void apply (RouteTimeAxisView& rtav);
	static void place_number (RouteTimeAxisView& rtav);

private:
	/* A button with no upstream action yet: shown, insensitive, with its Cubase name as tooltip. */
	static ArdourButton* new_button (std::string const& text, std::string const& tip);
	static void pack (Gtk::Box& box, Gtk::Widget& w, std::vector<Gtk::Widget*>& placed, bool expand = false);
};

ArdourButton*
CubaseTrackHeader::new_button (std::string const& text, std::string const& tip)
{
	ArdourButton* b = manage (new ArdourButton (text, ArdourButton::Text, false));
	b->set_sensitive (false);
	set_tooltip (*b, tip + _(" (NEW, not wired yet)"));
	return b;
}

void
CubaseTrackHeader::apply (RouteTimeAxisView& rtav)
{
	/* 1. Take every widget out of the upstream table. The number label stays where it is (it is
	 * moved into row 1 below). Each widget gets an extra reference first: some are managed
	 * (mute, solo, record, blanks) and removing them could destroy them. */
	std::vector<Gtk::Widget*> kids;
	rtav.controls_table.foreach ([&kids, &rtav] (Gtk::Widget& w) {
		if (&w != static_cast<Gtk::Widget*> (&rtav.number_label)) {
			kids.push_back (&w);
		}
	});
	for (Gtk::Widget* w : kids) {
		w->reference ();
		rtav.controls_table.remove (*w);
	}
	std::vector<Gtk::Widget*> placed; /* packed into a row: unreferenced once the row owns them */

	const bool is_track = rtav.is_track ();
	const bool is_midi = rtav.is_midi_track ();
	const bool is_master = rtav.route ()->is_master ();

	/* 2. The three rows. */
	Gtk::VBox* rows = manage (new Gtk::VBox);
	rows->set_spacing (1);

	/* Row 1: Mute, Solo, Name, Record, Monitor, Read/Write. The automation button stands for
	 * Read and Write together (Ardour has one automation mode button, Cubase two). */
	Gtk::HBox* row1 = manage (new Gtk::HBox);
	row1->set_spacing (1);
	rtav.name_label.set_alignment (0.0, 0.5);
	pack (*row1, *rtav.mute_button, placed);
	if (!is_master) {
		pack (*row1, *rtav.solo_button, placed);
	}
	pack (*row1, rtav.name_label, placed, true);
	if (is_track) {
		pack (*row1, *rtav.rec_enable_button, placed);
		row1->pack_start (*new_button (_("Mon"), _("Monitor")), false, false);
	}
	pack (*row1, rtav.automation_button, placed);
	rows->pack_start (*row1, false, false);

	/* Row 2: channel and lane buttons. Track Lanes is Ardour's playlist button. */
	Gtk::HBox* row2 = manage (new Gtk::HBox);
	row2->set_spacing (1);
	if (is_track) {
		row2->pack_start (*new_button (_("Ch"), _("Edit Channel Settings")), false, false);
		row2->pack_start (*new_button (_("Ed"), _("In-Place Edit")), false, false);
		row2->pack_start (*new_button (_("Bi"), _("Bypass Inserts")), false, false);
		row2->pack_start (*new_button (_("Be"), _("Bypass EQ")), false, false);
		row2->pack_start (*new_button (_("Bs"), _("Bypass Sends")), false, false);
		if (is_midi) {
			row2->pack_start (*new_button (_("DM"), _("Drum Map")), false, false);
		}
		row2->pack_start (*new_button (_("Lk"), _("Lock")), false, false);
		if (rtav.track ()->mode () == ARDOUR::Normal) {
			rtav.playlist_button.set_text (_("Ln"));
			set_tooltip (rtav.playlist_button, _("Track Lanes (Ardour playlists)"));
			pack (*row2, rtav.playlist_button, placed);
		}
	}
	rows->pack_start (*row2, false, false);

	/* Row 3: the instrument preset. Only MIDI tracks have one. */
	if (is_midi) {
		Gtk::HBox* row3 = manage (new Gtk::HBox);
		row3->pack_start (*new_button (_("Instrument Preset"), _("Instrument Preset")), true, true);
		rows->pack_start (*row3, false, false);
	}

	/* 3. Put the rows where the table was. Route group and the gain slider have no Cubase
	 * counterpart in the header: they are left out, and stay unparented. */
	rtav.controls_table.attach (*rows, 0, 5, 0, 3, Gtk::FILL|Gtk::EXPAND, Gtk::FILL|Gtk::EXPAND, 2, 2);
	rows->show_all ();

	/* 4. Ownership: the rows own what they took; the rest is released. Every reference taken in
	 * step 1 is given back here, so nothing is left with an extra count. */
	for (Gtk::Widget* w : placed) {
		w->unreference ();
	}
	for (Gtk::Widget* w : kids) {
		if (std::find (placed.begin (), placed.end (), w) == placed.end ()) {
			w->unreference ();
		}
	}

	place_number (rtav);
}

void
CubaseTrackHeader::pack (Gtk::Box& box, Gtk::Widget& w, std::vector<Gtk::Widget*>& placed, bool expand)
{
	box.pack_start (w, expand, expand);
	placed.push_back (&w);
}

void
cubase_track_header_apply (RouteTimeAxisView& rtav)
{
	CubaseTrackHeader::apply (rtav);
}

void
CubaseTrackHeader::place_number (RouteTimeAxisView& rtav)
{
	/* Only an active route has the label in the upstream table; an inactive one keeps it in the
	 * inactive table, which upstream shows instead. */
	if (rtav.number_label.get_parent () != &rtav.controls_table) {
		return;
	}
	Gtk::Box* row = dynamic_cast<Gtk::Box*> (rtav.name_label.get_parent ());
	if (!row) {
		return;
	}
	rtav.controls_table.remove (rtav.number_label);
	row->pack_start (rtav.number_label, false, false);
	row->reorder_child (rtav.number_label, 0);
}

void
cubase_track_header_place_number (RouteTimeAxisView& rtav)
{
	CubaseTrackHeader::place_number (rtav);
}

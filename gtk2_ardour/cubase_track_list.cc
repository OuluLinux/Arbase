/*
 * Copyright (C) 2026 Arbase contributors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <memory>

#include <ytkmm/box.h>
#include <ytkmm/table.h>

#include "pbd/controllable.h"
#include "ardour/types.h"
#include "pbd/i18n.h"

#include "ardour/automation_control.h"
#include "ardour/route.h"
#include "ardour/session.h"
#include "ardour/track.h"

#include "widgets/ardour_button.h"

#include "cubase_track_list.h"
#include "editor.h"

using namespace ARDOUR;
using namespace ArdourWidgets;

namespace {

/* The Track List toolbar: the Cubase list buttons (5.4a). Buttons that the upstream editor
 * does not have yet are insensitive, and their NEW status is shown by the tooltip. */
class CubaseTrackList : public Gtk::HBox
{
public:
	explicit CubaseTrackList (Editor& ed)
		: _editor (ed)
		, _preset (_("Preset"), ArdourButton::Text, false)
		, _inplace (_("Ed"), ArdourButton::Text, false)
		, _mute_all (_("M"), ArdourButton::Text, false)
		, _unsolo (_("S"), ArdourButton::Text, false)
		, _read (_("R"), ArdourButton::Text, false)
		, _write (_("W"), ArdourButton::Text, false)
		, _colours (_("Col"), ArdourButton::Text, true)
		, _colour_btn (_("Colour"), ArdourButton::Text, false)
	{
		set_spacing (1);
		set_name ("CubaseTrackList");

		_preset.set_sensitive (false);
		_preset.set_tooltip_text (_("Preset menu (NEW, not wired yet)"));
		_inplace.set_sensitive (false);
		_inplace.set_tooltip_text (_("Edit In-Place (NEW, not wired yet)"));
		_colours.set_sensitive (false);
		_colours.set_tooltip_text (_("Show/Hide Track Colours (NEW, not wired yet)"));
		_colour_btn.set_sensitive (false);
		_colour_btn.set_tooltip_text (_("Track colour (NEW, not wired yet)"));

		_mute_all.set_tooltip_text (_("Mute All tracks"));
		_unsolo.set_tooltip_text (_("Deactivate All Solos"));
		_read.set_tooltip_text (_("Read All automation"));
		_write.set_tooltip_text (_("Write All automation"));

		_mute_all.signal_clicked.connect (sigc::mem_fun (*this, &CubaseTrackList::mute_all));
		_unsolo.signal_clicked.connect (sigc::mem_fun (*this, &CubaseTrackList::unsolo_all));
		_read.signal_clicked.connect (sigc::bind (sigc::mem_fun (*this, &CubaseTrackList::set_all_automation), Play));
		_write.signal_clicked.connect (sigc::bind (sigc::mem_fun (*this, &CubaseTrackList::set_all_automation), Write));

		pack_start (_preset, false, false);
		pack_start (_inplace, false, false);
		pack_start (_mute_all, false, false);
		pack_start (_unsolo, false, false);
		pack_start (_read, false, false);
		pack_start (_write, false, false);
		pack_start (_colours, false, false);
		pack_start (_colour_btn, true, true);
		show_all ();
	}

private:
	Editor& _editor;
	ArdourButton _preset;
	ArdourButton _inplace;
	ArdourButton _mute_all;
	ArdourButton _unsolo;
	ArdourButton _read;
	ArdourButton _write;
	ArdourButton _colours;
	ArdourButton _colour_btn;

	/* The tracks, not the buses and master: Cubase's Track List buttons act on tracks. */
	std::shared_ptr<RouteList const> tracks () {
		Session* s = _editor.session ();
		if (!s) {
			return std::shared_ptr<RouteList const> ();
		}
		return s->get_routes ();
	}

	/* Mute All: mute every track, or unmute them all when every track is already muted. */
	void mute_all () {
		std::shared_ptr<RouteList const> rl = tracks ();
		if (!rl) {
			return;
		}
		bool all_muted = true;
		for (auto const& r : *rl) {
			if (!std::dynamic_pointer_cast<Track> (r)) {
				continue;
			}
			if (!r->muted_by_self ()) {
				all_muted = false;
			}
		}
		for (auto const& r : *rl) {
			if (std::dynamic_pointer_cast<Track> (r)) {
				r->mute_control ()->set_value (all_muted ? 0.0 : 1.0, PBD::Controllable::NoGroup);
			}
		}
	}

	void unsolo_all () {
		Session* s = _editor.session ();
		if (s) {
			s->cancel_all_solo ();
		}
	}

	/* Read All / Write All: set the automation state of the gain, pan and mute controls of
	 * every track. */
	void set_all_automation (AutoState as) {
		std::shared_ptr<RouteList const> rl = tracks ();
		if (!rl) {
			return;
		}
		for (auto const& r : *rl) {
			if (!std::dynamic_pointer_cast<Track> (r)) {
				continue;
			}
			r->gain_control ()->set_automation_state (as);
			r->mute_control ()->set_automation_state (as);
			std::shared_ptr<AutomationControl> pan = r->pan_azimuth_control ();
			if (pan) {
				pan->set_automation_state (as);
			}
		}
	}
};

} /* anonymous namespace */

void
cubase_track_list_attach (Editor& editor, Gtk::Table& edit_packer)
{
	CubaseTrackList* tl = new CubaseTrackList (editor);
	edit_packer.attach (*manage (tl), 1, 2, 0, 1, Gtk::FILL, Gtk::SHRINK, 0, 0);
}

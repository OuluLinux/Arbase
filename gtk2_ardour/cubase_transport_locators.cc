/*
 * Arbase 6.2: the locators block of the Classic Transport Panel.
 *
 * Left and right locators are the cycle (loop) range; punch in and out are the punch range. The clocks show
 * and set the session's loop and punch locations, so the editor and the panel always agree. Go-to buttons
 * locate to the left or right locator. The punch buttons reuse the Transport punch actions.
 * Pre-roll is the RC setting preroll-seconds (a spin button). Post-roll is NEW: Ardour has no post-roll setting.
 */
#include <algorithm>
#include <cmath>

#include <ytkmm/label.h>

#include "ardour/rc_configuration.h"

#include "ardour/location.h"
#include "ardour/session.h"

#include "gtkmm2ext/gui_thread.h"
#include "gtkmm2ext/actions.h"

#include "ardour_ui.h"
#include "cubase_postroll.h"
#include "cubase_transport_locators.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace Gtk;
using namespace Gtkmm2ext;

CubaseTransportLocators::CubaseTransportLocators ()
	: _left_clock ("cubase-left-locator", true, "cubase-locator-clock", true, false)
	, _right_clock ("cubase-right-locator", true, "cubase-locator-clock", true, false)
	, _punch_in_clock ("cubase-punch-in", true, "cubase-locator-clock", true, false)
	, _punch_out_clock ("cubase-punch-out", true, "cubase-locator-clock", true, false)
	, _punch_in_button (ArdourWidgets::ArdourButton::default_elements)
	, _punch_out_button (ArdourWidgets::ArdourButton::default_elements)
	, _go_left_button (_("Go to Left"), ArdourWidgets::ArdourButton::default_elements)
	, _go_right_button (_("Go to Right"), ArdourWidgets::ArdourButton::default_elements)
	, _updating (false)
	, _updating_rolls (false)
{
	set_spacing (6);

	_left_clock.ValueChanged.connect (sigc::mem_fun (*this, &CubaseTransportLocators::left_changed));
	_right_clock.ValueChanged.connect (sigc::mem_fun (*this, &CubaseTransportLocators::right_changed));
	_punch_in_clock.ValueChanged.connect (sigc::mem_fun (*this, &CubaseTransportLocators::punch_in_changed));
	_punch_out_clock.ValueChanged.connect (sigc::mem_fun (*this, &CubaseTransportLocators::punch_out_changed));

	_go_left_button.signal_clicked.connect (sigc::mem_fun (*this, &CubaseTransportLocators::go_left));
	_go_right_button.signal_clicked.connect (sigc::mem_fun (*this, &CubaseTransportLocators::go_right));

	_punch_in_button.set_related_action (ActionManager::get_action (X_("Transport"), X_("TogglePunchIn")));
	_punch_out_button.set_related_action (ActionManager::get_action (X_("Transport"), X_("TogglePunchOut")));
	_punch_in_button.set_text (_("Punch In"));
	_punch_out_button.set_text (_("Punch Out"));

	VBox* left = manage (new VBox);
	left->set_spacing (2);
	left->pack_start (*manage (new Label (_("Left locator / cycle start"))), false, false);
	left->pack_start (_left_clock, false, false);
	left->pack_start (_go_left_button, false, false);
	left->pack_start (*manage (new Label (_("Punch In"))), false, false);
	left->pack_start (_punch_in_clock, false, false);
	left->pack_start (_punch_in_button, false, false);

	VBox* right = manage (new VBox);
	right->set_spacing (2);
	right->pack_start (*manage (new Label (_("Right locator / cycle end"))), false, false);
	right->pack_start (_right_clock, false, false);
	right->pack_start (_go_right_button, false, false);
	right->pack_start (*manage (new Label (_("Punch Out"))), false, false);
	right->pack_start (_punch_out_clock, false, false);
	right->pack_start (_punch_out_button, false, false);

	_roll_in_bars = false;
	_pre_roll_spin.set_range (0.0, 60.0);
	_pre_roll_spin.set_increments (0.5, 5.0);
	_pre_roll_spin.set_digits (1);
	_pre_roll_spin.signal_value_changed ().connect (sigc::mem_fun (*this, &CubaseTransportLocators::pre_roll_changed));
	_pre_roll_unit.set_text (_("s"));
	_pre_roll_unit.signal_clicked.connect (sigc::mem_fun (*this, &CubaseTransportLocators::pre_roll_unit_clicked));
	_post_roll_spin.set_range (0.0, 60.0);
	_post_roll_spin.set_increments (0.5, 5.0);
	_post_roll_spin.set_digits (1);
	_post_roll_spin.signal_value_changed ().connect (sigc::mem_fun (*this, &CubaseTransportLocators::post_roll_changed));

	VBox* rolls = manage (new VBox);
	rolls->set_spacing (2);
	HBox* pre = manage (new HBox);
	pre->set_spacing (4);
	pre->pack_start (*manage (new Label (_("Pre-Roll (s)"))), false, false);
	pre->pack_start (_pre_roll_spin, false, false);
	pre->pack_start (_pre_roll_unit, false, false);
	rolls->pack_start (*pre, false, false);
	HBox* post = manage (new HBox);
	post->set_spacing (4);
	post->pack_start (*manage (new Label (_("Post-Roll (s)"))), false, false);
	post->pack_start (_post_roll_spin, false, false);
	rolls->pack_start (*post, false, false);

	pack_start (*left, false, false);
	pack_start (*right, false, false);
	pack_start (*rolls, false, false);
}

void
CubaseTransportLocators::set_session (Session* s)
{
	SessionHandlePtr::set_session (s);
	_left_clock.set_session (s);
	_right_clock.set_session (s);
	_punch_in_clock.set_session (s);
	_punch_out_clock.set_session (s);
	load_rolls ();

	if (!s) {
		return;
	}

	s->auto_loop_location_changed.connect (_session_connections, MISSING_INVALIDATOR,
	                                       std::bind (&CubaseTransportLocators::refresh, this), gui_context ());
	s->auto_punch_location_changed.connect (_session_connections, MISSING_INVALIDATOR,
	                                        std::bind (&CubaseTransportLocators::refresh, this), gui_context ());
	/* a loop or punch edge moved in place (editor drag, MCP): the location object stays the same */
	Location::start_changed.connect (_session_connections, MISSING_INVALIDATOR,
	                                 std::bind (&CubaseTransportLocators::location_moved, this, std::placeholders::_1), gui_context ());
	Location::end_changed.connect (_session_connections, MISSING_INVALIDATOR,
	                               std::bind (&CubaseTransportLocators::location_moved, this, std::placeholders::_1), gui_context ());
	Location::changed.connect (_session_connections, MISSING_INVALIDATOR,
	                           std::bind (&CubaseTransportLocators::location_moved, this, std::placeholders::_1), gui_context ());
	refresh ();
}

void
CubaseTransportLocators::location_moved (Location* loc)
{
	if (!_session || _updating) {
		return;
	}
	if (loc == _session->locations ()->auto_loop_location () || loc == _session->locations ()->auto_punch_location ()) {
		refresh ();
	}
}

void
CubaseTransportLocators::refresh ()
{
	if (!_session) {
		return;
	}

	_updating = true;

	Location* loop = _session->locations ()->auto_loop_location ();
	Location* punch = _session->locations ()->auto_punch_location ();

	_left_clock.set_sensitive (loop != 0);
	_right_clock.set_sensitive (loop != 0);
	_go_left_button.set_sensitive (loop != 0);
	_go_right_button.set_sensitive (loop != 0);
	_punch_in_clock.set_sensitive (punch != 0);
	_punch_out_clock.set_sensitive (punch != 0);

	if (loop) {
		_left_clock.set (loop->start (), true);
		_right_clock.set (loop->end (), true);
	}
	if (punch) {
		_punch_in_clock.set (punch->start (), true);
		_punch_out_clock.set (punch->end (), true);
	}

	_updating = false;
}

void
CubaseTransportLocators::left_changed ()
{
	if (_updating || !_session) {
		return;
	}
	if (Location* loop = _session->locations ()->auto_loop_location ()) {
		loop->set_start (_left_clock.last_when (), false);
	}
}

void
CubaseTransportLocators::right_changed ()
{
	if (_updating || !_session) {
		return;
	}
	if (Location* loop = _session->locations ()->auto_loop_location ()) {
		loop->set_end (_right_clock.last_when (), false);
	}
}

void
CubaseTransportLocators::punch_in_changed ()
{
	if (_updating || !_session) {
		return;
	}
	if (Location* punch = _session->locations ()->auto_punch_location ()) {
		punch->set_start (_punch_in_clock.last_when (), false);
	}
}

void
CubaseTransportLocators::punch_out_changed ()
{
	if (_updating || !_session) {
		return;
	}
	if (Location* punch = _session->locations ()->auto_punch_location ()) {
		punch->set_end (_punch_out_clock.last_when (), false);
	}
}

void
CubaseTransportLocators::go_left ()
{
	if (_session) {
		if (Location* loop = _session->locations ()->auto_loop_location ()) {
			_session->request_locate (loop->start ().samples ());
		}
	}
}

void
CubaseTransportLocators::go_right ()
{
	if (_session) {
		if (Location* loop = _session->locations ()->auto_loop_location ()) {
			_session->request_locate (loop->end ().samples ());
		}
	}
}

void
CubaseTransportLocators::load_rolls ()
{
	/* pre-roll: the RC setting, negative = bars */
	const float pr = ARDOUR::Config->get_preroll_seconds ();
	_roll_in_bars = pr < 0.0f;
	_pre_roll_unit.set_text (_roll_in_bars ? _("bars") : _("s"));
	_updating_rolls = true;
	_pre_roll_spin.set_digits (_roll_in_bars ? 0 : 1);
	_pre_roll_spin.set_value (std::fabs (pr));
	_updating_rolls = false;

	/* post-roll: the session extra XML (GUI-only) */
	_updating_rolls = true;
	_post_roll_spin.set_value (_session ? cubase_postroll_seconds (_session) : 0.0);
	_updating_rolls = false;
}

void
CubaseTransportLocators::pre_roll_changed ()
{
	if (_updating_rolls) {
		return;
	}
	const float v = static_cast<float> (_pre_roll_spin.get_value ());
	/* the RC setting is global, not per session: the panel and the preferences share it */
	ARDOUR::Config->set_preroll_seconds (_roll_in_bars ? -v : v);
}

void
CubaseTransportLocators::pre_roll_unit_clicked ()
{
	_roll_in_bars = !_roll_in_bars;
	_pre_roll_unit.set_text (_roll_in_bars ? _("bars") : _("s"));
	_pre_roll_spin.set_digits (_roll_in_bars ? 0 : 1);
	pre_roll_changed ();
}

void
CubaseTransportLocators::post_roll_changed ()
{
	if (_updating_rolls || !_session) {
		return;
	}
	cubase_postroll_set_seconds (_session, _post_roll_spin.get_value ());
}

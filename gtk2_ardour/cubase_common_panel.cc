/*
 * Arbase 8.2c: the Classic common panel.
 *
 * Cubase 5 puts the Control Room and the monitor controls on the right of the MixConsole (the Studio tab
 * of the VST Connections gives Monitor 1 and Disable Control Room). Here: a "Monitor" header, the Control
 * Room toggle (Disable Control Room in the spec) which is Ardour's session "use monitor section" toggle
 * (Monitor/UseMonitorSection, no new engine code), the monitor output name, and Dim, Mono and Cut, which
 * activate the Monitor Section actions. The monitor level fader is not built here: use the monitor section.
 */
#include "gtkmm2ext/actions.h"

#include "ardour/route.h"
#include "ardour/rc_configuration.h"
#include "ardour/session.h"
#include "ardour/gain_control.h"
#include "ardour/types.h"

#include "cubase_common_panel.h"
#include "cubase_mixer_strip.h" /* Arbase 8.3 */

#include "pbd/i18n.h"

using namespace Gtk;
using namespace ARDOUR;
using namespace ArdourWidgets;

CubaseCommonPanel::CubaseCommonPanel ()
	: _control_room (_("Control Room"), ArdourButton::default_elements, false)
	, _dim (_("Dim"), ArdourButton::default_elements, false)
	, _mono (_("Mono"), ArdourButton::default_elements, false)
	, _cut (_("Cut"), ArdourButton::default_elements, false)
	, _extended (_("Extended"), ArdourButton::default_elements, false)
	, _header (_("Monitor"))
	, _source (_("no monitor"))
	, _fader_adj (0.0, 0.0, 1.0, 0.001, 0.01)
	, _fader (_fader_adj, ArdourFader::VERT, 120, 12)
	, _updating (false)
{
	set_spacing (2);
	set_border_width (2);

	_header.set_alignment (0.5, 0.5);
	pack_start (_header, false, false);
	pack_start (_extended, false, false);
	pack_start (_control_room, false, false);
	pack_start (_source, false, false);
	pack_start (_dim, false, false);
	pack_start (_mono, false, false);
	pack_start (_cut, false, false);
	_fader.set_cubase_cap (true); /* Classic fader cap (4.7) */
	pack_start (_fader, false, false);
	pack_start (_gain_label, false, false);
	_fader_adj.signal_value_changed ().connect (sigc::mem_fun (*this, &CubaseCommonPanel::fader_moved));

	_control_room.signal_clicked.connect (sigc::mem_fun (*this, &CubaseCommonPanel::control_room_clicked));
	_extended.signal_clicked.connect (sigc::mem_fun (*this, &CubaseCommonPanel::extended_clicked));
	_extended.set_active_state (cubase_extended_view () ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
	_dim.signal_clicked.connect (sigc::bind (sigc::mem_fun (*this, &CubaseCommonPanel::action_clicked), "Monitor Section", "monitor-dim-all"));
	_mono.signal_clicked.connect (sigc::bind (sigc::mem_fun (*this, &CubaseCommonPanel::action_clicked), "Monitor Section", "monitor-mono"));
	_cut.signal_clicked.connect (sigc::bind (sigc::mem_fun (*this, &CubaseCommonPanel::action_clicked), "Monitor Section", "monitor-cut-all"));

	show_all ();
}

CubaseCommonPanel::~CubaseCommonPanel ()
{
	_timer.disconnect ();
}

void
CubaseCommonPanel::set_session (Session* s)
{
	SessionHandlePtr::set_session (s);
	_timer.disconnect ();
	if (s) {
		_timer = Glib::signal_timeout().connect (sigc::mem_fun (*this, &CubaseCommonPanel::update), 500);
		update ();
	}
}

void
CubaseCommonPanel::control_room_clicked ()
{
	/* the toggle action flips the session setting; the button follows in update() */
	Glib::RefPtr<Gtk::Action> a = ActionManager::get_action (X_("Monitor"), X_("UseMonitorSection"), false);
	if (a) {
		a->activate ();
	}
	update ();
}

void
CubaseCommonPanel::extended_clicked ()
{
	cubase_set_extended_view (!cubase_extended_view ());
	_extended.set_active_state (cubase_extended_view () ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
	ExtendedToggled ();
}

void
CubaseCommonPanel::action_clicked (const char* group, const char* name)
{
	Glib::RefPtr<Gtk::Action> a = ActionManager::get_action (group, name, false);
	if (a) {
		a->activate ();
	}
}

bool
CubaseCommonPanel::update ()
{
	if (!_session) {
		return true;
	}
	const bool on = Config->get_use_monitor_bus ();
	_control_room.set_active_state (on ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
	std::shared_ptr<Route> mo = _session->monitor_out ();
	_source.set_text (on && mo ? mo->name () : _("no monitor"));

	/* Arbase 8.3: the monitor level fader is shown only while the monitor section is in use */
	_fader.set_visible (on && mo);
	_gain_label.set_visible (on && mo);
	if (on && mo) {
		_updating = true;
		_fader_adj.set_value (mo->gain_control ()->get_interface ());
		_updating = false;
		char buf[32];
		snprintf (buf, sizeof (buf), "%.1f dB", accurate_coefficient_to_dB (mo->gain_control ()->get_value ()));
		_gain_label.set_text (mo->gain_control ()->get_value () > 0.0 ? buf : _("-inf dB"));
	}

	/* Dim, Mono and Cut show their state when the monitor action is a toggle */
	const char* names[3] = { "monitor-dim-all", "monitor-mono", "monitor-cut-all" };
	ArdourButton* btns[3] = { &_dim, &_mono, &_cut };
	for (int i = 0; i < 3; ++i) {
		Glib::RefPtr<Gtk::Action> a = ActionManager::get_action (X_("Monitor Section"), names[i], false);
		Glib::RefPtr<Gtk::ToggleAction> t = Glib::RefPtr<Gtk::ToggleAction>::cast_dynamic (a);
		if (t) {
			btns[i]->set_active_state (t->get_active () ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
		}
	}
	return true;
}

void
CubaseCommonPanel::fader_moved ()
{
	if (_updating || !_session || !_session->monitor_out ()) {
		return;
	}
	_session->monitor_out ()->gain_control ()->set_interface (static_cast<float> (_fader_adj.get_value ()));
}

/*
 * Arbase 6.1 (record modes, precount).
 *
 * Linear record mode, shown with the Cubase names. The mapping to Ardour's session record mode is
 * (to verify): Normal -> Layered, Merge -> Sound on Sound, Replace -> Non-Layered.
 * Precount: the session's count-in config (the same setting the stock Record w/Count-In action uses).
 * Auto Quantize (MIDI) (6.5): see cubase_auto_quantize.cc. Cycle record modes: won't-do for now (Ardour has no cycle modes).
 */
#include "ardour/session.h"

#include "gtkmm2ext/gtk_ui.h"

#include "cubase_transport_recording.h"

#include "pbd/i18n.h"

#include <ytkmm/menu.h>

using namespace ARDOUR;
using namespace Gtk;
using namespace Gtk::Menu_Helpers;
using namespace ArdourWidgets;

CubaseTransportRecording::CubaseTransportRecording ()
	: _precount (_("Precount"), ArdourButton::default_elements, true)
	, _auto_quantize_btn (_("Auto Quantize"), ArdourButton::default_elements, true)
	, _updating (false)
{
	set_spacing (2);

	/* Cubase name -> Ardour record mode (to verify) */
	_mode.add_menu_elem (MenuElem (_("Normal"), sigc::bind (sigc::mem_fun (*this, &CubaseTransportRecording::mode_chosen), RecLayered)));
	_mode.add_menu_elem (MenuElem (_("Merge"), sigc::bind (sigc::mem_fun (*this, &CubaseTransportRecording::mode_chosen), RecSoundOnSound)));
	_mode.add_menu_elem (MenuElem (_("Replace"), sigc::bind (sigc::mem_fun (*this, &CubaseTransportRecording::mode_chosen), RecNonLayered)));

	_precount.signal_clicked.connect (sigc::mem_fun (*this, &CubaseTransportRecording::precount_clicked));
	_auto_quantize_btn.signal_clicked.connect (sigc::mem_fun (*this, &CubaseTransportRecording::auto_quantize_clicked));

	pack_start (*manage (new Label (_("Linear record mode (mapping to verify: Normal = Layered, Merge = Sound on Sound, Replace = Non-Layered)"))), false, false);
	pack_start (_mode, false, false);
	pack_start (_precount, false, false);
	pack_start (_auto_quantize_btn, false, false);
	pack_start (*manage (new Label (_("Cycle record modes: won't-do for now"))), false, false);

	_timer = Glib::signal_timeout ().connect (sigc::mem_fun (*this, &CubaseTransportRecording::update), 200);
}

CubaseTransportRecording::~CubaseTransportRecording ()
{
	_timer.disconnect ();
}

void
CubaseTransportRecording::set_session (Session* s)
{
	SessionHandlePtr::set_session (s);
	_auto_quantize.set_session (s);
	sync_from_session ();
}

static char const*
mode_name (RecordMode m)
{
	switch (m) {
	case RecLayered:      return "Normal";
	case RecSoundOnSound: return "Merge";
	case RecNonLayered:   return "Replace";
	}
	return "Normal";
}

void
CubaseTransportRecording::sync_from_session ()
{
	if (!_session) {
		return;
	}
	_updating = true;
	_mode.set_active (std::string (mode_name (_session->config.get_record_mode ())));
	_precount.set_active_state (_session->config.get_count_in () ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
	_auto_quantize_btn.set_active_state (_auto_quantize.enabled () ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
	_updating = false;
}

bool
CubaseTransportRecording::update ()
{
	if (!_updating) {
		sync_from_session ();
	}
	return true;
}

void
CubaseTransportRecording::mode_chosen (RecordMode m)
{
	if (_updating || !_session) {
		return;
	}
	_session->config.set_record_mode (m);
	_mode.set_active (std::string (mode_name (m)));
}

void
CubaseTransportRecording::auto_quantize_clicked ()
{
	if (_updating) {
		return;
	}
	_auto_quantize.set_enabled (!_auto_quantize.enabled ());
	sync_from_session ();
}

void
CubaseTransportRecording::precount_clicked ()
{
	if (_updating || !_session) {
		return;
	}
	_session->config.set_count_in (!_session->config.get_count_in ());
	sync_from_session ();
}

/*
 * Arbase 6.1 (record modes): the linear record mode, as the session's record-mode config (Layered,
 * Non-Layered, Sound on Sound: the same setting as the stock record-mode selector).
 * The spec's Cubase names (Normal, Merge, Replace) are NOT mapped: which Ardour mode is which is to verify.
 * NEW, not wired: the cycle record modes (Mix MIDI, Overwrite MIDI, Keep Last, Stacked) and Auto Quantize (MIDI).
 */
#include "ardour/session.h"

#include "cubase_transport_recording.h"

#include "pbd/i18n.h"

#include <ytkmm/menu.h>

using namespace ARDOUR;
using namespace Gtk;
using namespace Gtk::Menu_Helpers;
using namespace ArdourWidgets;

CubaseTransportRecording::CubaseTransportRecording ()
	: _updating (false)
{
	set_spacing (2);
	_mode.add_menu_elem (MenuElem (_("Layered"), sigc::bind (sigc::mem_fun (*this, &CubaseTransportRecording::mode_chosen), RecLayered)));
	_mode.add_menu_elem (MenuElem (_("Non-Layered"), sigc::bind (sigc::mem_fun (*this, &CubaseTransportRecording::mode_chosen), RecNonLayered)));
	_mode.add_menu_elem (MenuElem (_("Sound on Sound"), sigc::bind (sigc::mem_fun (*this, &CubaseTransportRecording::mode_chosen), RecSoundOnSound)));

	pack_start (*manage (new Label (_("Linear record mode (to verify against Normal / Merge / Replace)"))), false, false);
	pack_start (_mode, false, false);
	pack_start (*manage (new Label (_("Cycle record modes, Auto Quantize (MIDI): NEW (not wired)"))), false, false);
}

void
CubaseTransportRecording::set_session (Session* s)
{
	SessionHandlePtr::set_session (s);
	sync_from_session ();
}

void
CubaseTransportRecording::sync_from_session ()
{
	if (!_session) {
		return;
	}
	_updating = true;
	_mode.set_active (static_cast<int> (_session->config.get_record_mode ()));
	_updating = false;
}

void
CubaseTransportRecording::mode_chosen (RecordMode m)
{
	if (_updating || !_session) {
		return;
	}
	_session->config.set_record_mode (m);
	_mode.set_active (static_cast<int> (m));
}

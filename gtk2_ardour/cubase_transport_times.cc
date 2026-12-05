/*
 * Arbase 6.3: the time displays of the Classic Transport Panel.
 *
 * The primary clock (Bars+Beats by default) and the secondary clock (Seconds by default) are AudioClocks
 * that follow the playhead. Format picks the primary clock's mode: Bars+Beats, Seconds, Timecode or
 * Samples. Swap exchanges the two clocks' modes. Nudge Earlier and Nudge Later reuse the Editor nudge actions.
 * NEW, not wired: the 60 fps format (will not do, see 5.5e) and the position slider.
 */
#include <ytkmm/menu.h>
#include <ytkmm/menuitem.h>

#include "gtkmm2ext/actions.h"
#include "gtkmm2ext/gui_thread.h"

#include "ardour/session.h"

#include "cubase_transport_times.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace Gtk;
using namespace Gtkmm2ext;
using namespace Gtk::Menu_Helpers;
using namespace ArdourWidgets;

CubaseTransportTimes::CubaseTransportTimes ()
	: _primary ("cubase-primary-time", true, "cubase-time-clock", true, true)
	, _secondary ("cubase-secondary-time", true, "cubase-time-clock", true, true)
	, _format_button (_("Bars+Beats"), ArdourButton::default_elements)
	, _swap_button (_("Swap"), ArdourButton::default_elements)
	, _nudge_back (_("Nudge -"), ArdourButton::default_elements)
	, _nudge_fwd (_("Nudge +"), ArdourButton::default_elements)
{
	set_spacing (6);

	_primary.set_mode (AudioClock::BBT);
	_secondary.set_mode (AudioClock::Seconds);

	_format_button.signal_clicked.connect (sigc::mem_fun (*this, &CubaseTransportTimes::format_menu));
	_swap_button.signal_clicked.connect (sigc::mem_fun (*this, &CubaseTransportTimes::swap));

	_nudge_back.set_related_action (ActionManager::get_action (X_("Editor"), X_("nudge-backward")));
	_nudge_fwd.set_related_action (ActionManager::get_action (X_("Editor"), X_("nudge-forward")));

	_position_label = manage (new Label (_("Position slider: NEW (not wired)")));

	VBox* nudge = manage (new VBox);
	nudge->set_spacing (2);
	nudge->pack_start (_nudge_back, false, false);
	nudge->pack_start (_nudge_fwd, false, false);

	VBox* format = manage (new VBox);
	format->set_spacing (2);
	format->pack_start (_format_button, false, false);
	format->pack_start (_swap_button, false, false);

	pack_start (*nudge, false, false);
	pack_start (_primary, false, false);
	pack_start (*format, false, false);
	pack_start (_secondary, false, false);
	pack_start (*_position_label, false, false);

	refresh_format_label ();
}

void
CubaseTransportTimes::set_session (Session* s)
{
	SessionHandlePtr::set_session (s);
	_primary.set_session (s);
	_secondary.set_session (s);
}

void
CubaseTransportTimes::format_menu ()
{
	Menu* menu = manage (new Menu);
	MenuList& items = menu->items ();
	items.push_back (MenuElem (_("Bars+Beats"), sigc::bind (sigc::mem_fun (*this, &CubaseTransportTimes::set_primary_mode), AudioClock::BBT)));
	items.push_back (MenuElem (_("Seconds"), sigc::bind (sigc::mem_fun (*this, &CubaseTransportTimes::set_primary_mode), AudioClock::Seconds)));
	items.push_back (MenuElem (_("Timecode"), sigc::bind (sigc::mem_fun (*this, &CubaseTransportTimes::set_primary_mode), AudioClock::Timecode)));
	items.push_back (MenuElem (_("Samples"), sigc::bind (sigc::mem_fun (*this, &CubaseTransportTimes::set_primary_mode), AudioClock::Samples)));
	menu->popup (0, gtk_get_current_event_time ());
}

void
CubaseTransportTimes::set_primary_mode (AudioClock::Mode m)
{
	_primary.set_mode (m);
	refresh_format_label ();
}

void
CubaseTransportTimes::swap ()
{
	AudioClock::Mode p = _primary.mode ();
	AudioClock::Mode s = _secondary.mode ();
	_primary.set_mode (s);
	_secondary.set_mode (p);
	refresh_format_label ();
}

void
CubaseTransportTimes::refresh_format_label ()
{
	switch (_primary.mode ()) {
	case AudioClock::BBT:      _format_button.set_text (_("Bars+Beats")); break;
	case AudioClock::Seconds:  _format_button.set_text (_("Seconds")); break;
	case AudioClock::Timecode: _format_button.set_text (_("Timecode")); break;
	case AudioClock::Samples:  _format_button.set_text (_("Samples")); break;
	case AudioClock::MinSec:   _format_button.set_text (_("Min:Sec")); break;
	}
}

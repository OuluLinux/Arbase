/*
 * Arbase 6.1 (master slider): a horizontal fader on the master bus gain, read and written as the gain's
 * interface fraction. The dB readout follows it. Shown with the Classic fader cap (4.7).
 * NEW, not wired: the temporary large slider that appears while the spec's master slider is pressed.
 */
#include "ardour/session.h"
#include "ardour/route.h"
#include "ardour/gain_control.h"

#include "cubase_transport_master.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace Gtk;
using namespace ArdourWidgets;

CubaseTransportMaster::CubaseTransportMaster ()
	: _adj (0.0, 0.0, 1.0, 0.001, 0.01)
	, _fader (_adj, ArdourFader::HORIZ, 160, 12)
	, _updating (false)
{
	set_spacing (2);
	_fader.set_cubase_cap (true);
	_db_label.set_alignment (0.5, 0.5);

	_adj.signal_value_changed ().connect (sigc::mem_fun (*this, &CubaseTransportMaster::slider_moved));

	pack_start (*manage (new Label (_("Master"))), false, false);
	pack_start (_fader, false, false);
	pack_start (_db_label, false, false);

	_timer = Glib::signal_timeout ().connect (sigc::mem_fun (*this, &CubaseTransportMaster::update), 100);
}

CubaseTransportMaster::~CubaseTransportMaster ()
{
	_timer.disconnect ();
}

void
CubaseTransportMaster::set_session (Session* s)
{
	SessionHandlePtr::set_session (s);
	update ();
}

bool
CubaseTransportMaster::update ()
{
	if (!_session || !_session->master_out ()) {
		_fader.set_sensitive (false);
		_db_label.set_text ("");
		return true;
	}
	std::shared_ptr<GainControl> gain = _session->master_out ()->gain_control ();
	_fader.set_sensitive (true);
	_updating = true;
	_adj.set_value (gain->get_interface ());
	_updating = false;
	char buf[32];
	snprintf (buf, sizeof (buf), "%.1f dB", accurate_coefficient_to_dB (gain->get_value ()));
	_db_label.set_text (gain->get_value () > 0.0 ? buf : _("-inf dB"));
	return true;
}

void
CubaseTransportMaster::slider_moved ()
{
	if (_updating || !_session || !_session->master_out ()) {
		return;
	}
	_session->master_out ()->gain_control ()->set_interface (static_cast<float> (_adj.get_value ()));
}

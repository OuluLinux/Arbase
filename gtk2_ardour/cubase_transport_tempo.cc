/*
 * Arbase 6.1 step 5 (tempo, metronome, sync).
 *
 * Click and Click on Rec, and External Sync, reuse the stock Transport actions ToggleClick, ToggleClickOnRec and
 * ToggleExternalSync. The tempo and the meter are read from the tempo map at the playhead every 200 ms.
 * Metronome Setup opens the Metronome page of the stock preferences (6.5). Synchronization Settings: open item.
 * Fixed Tempo / Tempo Track: no Ardour equivalent (won't-do for now).
 */
#include "gtkmm2ext/actions.h"

#include "ardour_ui.h"

#include "ardour/session.h"
#include "temporal/tempo.h"

#include "cubase_transport_tempo.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace Gtk;
using namespace Gtkmm2ext;
using namespace ArdourWidgets;

CubaseTransportTempo::CubaseTransportTempo ()
	: _click (_("Click"), ArdourButton::default_elements, true)
	, _click_on_rec (_("Click on Rec"), ArdourButton::default_elements, true)
	, _ext_sync (_("Ext. Sync"), ArdourButton::default_elements, true)
	, _metronome_setup (_("Metronome Setup"), ArdourButton::default_elements, false)
{
	set_spacing (3);

	_click.set_related_action (ActionManager::get_action (X_("Transport"), X_("ToggleClick")));
	_click_on_rec.set_related_action (ActionManager::get_action (X_("Transport"), X_("ToggleClickOnRec")));
	_ext_sync.set_related_action (ActionManager::get_action (X_("Transport"), X_("ToggleExternalSync")));

	HBox* row = manage (new HBox);
	row->set_spacing (3);
	row->pack_start (_click, false, false);
	row->pack_start (_click_on_rec, false, false);
	row->pack_start (_ext_sync, false, false);
	row->pack_start (_metronome_setup, false, false);
	_metronome_setup.signal_clicked.connect (sigc::mem_fun (*this, &CubaseTransportTempo::metronome_setup_clicked));

	pack_start (*row, false, false);
	pack_start (_tempo_label, false, false);
	pack_start (_meter_label, false, false);
	pack_start (*manage (new Label (_("Fixed Tempo / Tempo Track: not in Ardour (won't-do for now)"))), false, false);

	_tempo_label.set_alignment (0.0, 0.5);
	_meter_label.set_alignment (0.0, 0.5);

	_timer = Glib::signal_timeout ().connect (sigc::mem_fun (*this, &CubaseTransportTempo::update), 200);
	update ();
}

void
CubaseTransportTempo::set_session (Session* s)
{
	SessionHandlePtr::set_session (s);
	update ();
}

/* Arbase 6.5: the stock preferences are shown from the idle loop, not inside the button's own event
 * (a new toplevel shown from inside the press killed the X connection in the harness). */
static bool
show_metronome_prefs_idle ()
{
	ARDOUR_UI::instance ()->show_metronome_prefs ();
	return false;
}

void
CubaseTransportTempo::metronome_setup_clicked ()
{
	Glib::signal_idle ().connect (sigc::ptr_fun (&show_metronome_prefs_idle));
}

bool
CubaseTransportTempo::update ()
{
	if (!_session) {
		_tempo_label.set_text (_("Tempo: no session"));
		_meter_label.set_text ("");
		return true;
	}
	const samplepos_t pos = _session->audible_sample ();
	const Temporal::TempoMetric metric = Temporal::TempoMap::use ()->metric_at (Temporal::timepos_t (pos));
	const double bpm = metric.tempo ().note_types_per_minute ();
	_tempo_label.set_text (string_compose (_("Tempo %1 bpm"), (int) (bpm + 0.5)));
	_meter_label.set_text (string_compose (_("Signature %1/%2"), metric.meter ().divisions_per_bar (), metric.meter ().note_value ()));
	return true;
}

/*
 * Arbase 6.1 step 5: the meters block of the Classic Transport Panel.
 *
 * DSP: the engine's DSP load (AudioEngine::get_dsp_load) on a bar. The overload LED latches on an engine
 * xrun (AudioEngine::Xrun). Click it to clear. Disk: the LED latches on a disk overrun or underrun
 * (DiskWriter::Overrun, DiskReader::Underrun); the disk buffer figure is the emptiest playback buffer (6.5; not an I/O load). Audio out:
 * the master bus level meter. In: the sum of the record-armed tracks' input peaks (a sum, not a bus meter).
 */
#include <cstdio>
#include <algorithm>

#include <ytkmm/box.h>

#include "ardour/audioengine.h"
#include "ardour/disk_reader.h"
#include "ardour/disk_writer.h"
#include "ardour/session.h"
#include "ardour/route.h"
#include "ardour/midi_track.h"
#include "ardour/track.h"
#include "ardour/types.h"
#include "ardour/meter.h"

#include "gtkmm2ext/gui_thread.h"

#include "level_meter.h"
#include "cubase_transport_meters.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace Gtk;
using namespace ArdourWidgets;

CubaseTransportMeters::CubaseTransportMeters ()
	: _overload_led (_("Overload"), ArdourButton::led_default_elements)
	, _disk_led (_("Disk"), ArdourButton::led_default_elements)
	, _out_meter (0)
{
	set_spacing (4);

	_dsp_bar = manage (new FastMeter (0, 8, FastMeter::Horizontal, 120));

	HBox* dsp_row = manage (new HBox);
	dsp_row->set_spacing (4);
	dsp_row->pack_start (*manage (new Label (_("DSP"))), false, false);
	dsp_row->pack_start (*_dsp_bar, true, true);
	dsp_row->pack_start (_overload_led, false, false);

	HBox* disk_row = manage (new HBox);
	disk_row->set_spacing (4);
	_disk_label = manage (new Label (_("Disk buffers: --")));
	disk_row->pack_start (*_disk_label, true, true);
	disk_row->pack_start (_disk_led, false, false);

	_overload_led.signal_clicked.connect (sigc::mem_fun (*this, &CubaseTransportMeters::overload_clicked));
	_disk_led.signal_clicked.connect (sigc::mem_fun (*this, &CubaseTransportMeters::disk_clicked));

	pack_start (*dsp_row, false, false);
	pack_start (*disk_row, false, false);
	pack_start (*manage (new Label (_("Audio out"))), false, false);
	_out_meter = manage (new LevelMeterHBox (0));
	pack_start (*_out_meter, false, false);
	_in_bar = manage (new FastMeter (0, 8, FastMeter::Horizontal, 120));
	HBox* in_row = manage (new HBox);
	in_row->set_spacing (4);
	in_row->pack_start (*manage (new Label (_("In"))), false, false);
	in_row->pack_start (*_in_bar, true, true);
	pack_start (*in_row, false, false);
	_midi_in_bar = manage (new FastMeter (0, 8, FastMeter::Horizontal, 120));
	HBox* midi_row = manage (new HBox);
	midi_row->set_spacing (4);
	midi_row->pack_start (*manage (new Label (_("MIDI In"))), false, false);
	midi_row->pack_start (*_midi_in_bar, true, true);
	pack_start (*midi_row, false, false);

	_timer = Glib::signal_timeout ().connect (sigc::mem_fun (*this, &CubaseTransportMeters::update), 100);
}

CubaseTransportMeters::~CubaseTransportMeters ()
{
	_timer.disconnect ();
	_xrun_conn.disconnect ();
}

void
CubaseTransportMeters::set_session (Session* s)
{
	SessionHandlePtr::set_session (s);

	if (_out_meter) {
		_out_meter->set_session (s);
	}
	if (s) {
		if (Route* m = s->master_out ().get ()) {
			if (m->peak_meter ()) {
				_out_meter->set_meter (m->peak_meter ().get ());
			}
		}
	}
	connect_engine ();
}

void
CubaseTransportMeters::connect_engine ()
{
	_xrun_conn.disconnect ();
	AudioEngine::instance ()->Xrun.connect (_xrun_conn, MISSING_INVALIDATOR,
	                                        std::bind (&CubaseTransportMeters::latch_overload, this), gui_context ());
	DiskWriter::Overrun.connect (_session_connections, MISSING_INVALIDATOR,
	                             std::bind (&CubaseTransportMeters::latch_disk, this), gui_context ());
	DiskReader::Underrun.connect (_session_connections, MISSING_INVALIDATOR,
	                              std::bind (&CubaseTransportMeters::latch_disk, this), gui_context ());
}

bool
CubaseTransportMeters::update ()
{
	/* get_dsp_load() is a PERCENT figure (0..100), as in ARDOUR_UI::update_cpu_load: divide by 100 for the bar */
	float load = AudioEngine::instance ()->get_dsp_load () / 100.0f;
	if (load < 0.0f) {
		load = 0.0f;
	}
	if (load > 1.0f) {
		load = 1.0f;
	}
	_dsp_bar->set (load);

	/* input: the sum of the record-armed tracks' peak levels (channel 1; the track meter point decides input or output), clamped to the bar */
	float in = 0.0f;
	if (_session) {
		std::shared_ptr<RouteList const> routes = _session->get_routes ();
		for (auto const& r : *routes) {
			std::shared_ptr<Track> t = std::dynamic_pointer_cast<Track> (r);
			if (!t || !t->rec_enable_control () || t->rec_enable_control ()->get_value () < 0.5 || !t->peak_meter ()) {
				continue;
			}
			in += t->peak_meter ()->meter_level (0, MeterPeak);
		}
	}
	_in_bar->set (std::min (1.0f, std::max (0.0f, in)));

	/* MIDI input (6.5): the record-armed MIDI tracks' meter (Ardour's peak meter reads MIDI as well) */
	float midi = 0.0f;
	if (_session) {
		std::shared_ptr<RouteList const> routes = _session->get_routes ();
		for (auto const& r : *routes) {
			std::shared_ptr<MidiTrack> mt = std::dynamic_pointer_cast<MidiTrack> (r);
			if (!mt || !mt->rec_enable_control () || mt->rec_enable_control ()->get_value () < 0.5 || !mt->peak_meter ()) {
				continue;
			}
			midi = std::max (midi, mt->peak_meter ()->meter_level (0, MeterPeak));
		}
	}
	_midi_in_bar->set (std::min (1.0f, std::max (0.0f, midi)));

	/* disk buffers (6.5): Ardour exposes the buffer fill, not the disk I/O load. The figure is the emptiest
	 * playback buffer: it drops when the disk falls behind. Idle buffers are full (100%). */
	float disk = 1.0f;
	bool any = false;
	if (_session) {
		std::shared_ptr<RouteList const> routes = _session->get_routes ();
		for (auto const& r : *routes) {
			std::shared_ptr<Track> t = std::dynamic_pointer_cast<Track> (r);
			if (t) {
				disk = std::min (disk, t->playback_buffer_load ());
				any = true;
			}
		}
	}
	char buf[64];
	snprintf (buf, sizeof (buf), any ? _("Disk buffers: %d%%") : _("Disk buffers: --"), (int) std::min (100.0f, std::max (0.0f, disk * 100.0f)));
	_disk_label->set_text (buf);
	return true;
}

void
CubaseTransportMeters::latch_overload ()
{
	_overload_led.set_active_state (Gtkmm2ext::ExplicitActive);
}

void
CubaseTransportMeters::latch_disk ()
{
	_disk_led.set_active_state (Gtkmm2ext::ExplicitActive);
}

void
CubaseTransportMeters::overload_clicked ()
{
	_overload_led.set_active_state (Gtkmm2ext::Off);
}

void
CubaseTransportMeters::disk_clicked ()
{
	_disk_led.set_active_state (Gtkmm2ext::Off);
}

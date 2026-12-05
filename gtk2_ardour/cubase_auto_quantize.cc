/*
 * Arbase 6.5: Auto Quantize (MIDI). When recording stops with the toggle on, the MIDI regions that the
 * capture created are quantized to the 5.7 Quantize value, as one undoable command.
 *
 * The regions are found by comparing the MIDI playlists' regions before the capture (taken when recording
 * starts) with the regions after it (read a moment after recording stops, so the capture has added its
 * regions). The quantize is the Ardour Quantize operator (start snapped, strength 100 %, no swing).
 */
#include <glibmm/main.h>

#include "gtkmm2ext/gui_thread.h"

#include "ardour/midi_model.h"
#include "ardour/midi_region.h"
#include "ardour/midi_track.h"
#include "ardour/playlist.h"
#include "ardour/quantize.h"
#include "ardour/session.h"

#include "temporal/beats.h"

#include "cubase_auto_quantize.h"
#include "cubase_quantize.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using namespace std;

CubaseAutoQuantize::CubaseAutoQuantize ()
	: _enabled (false)
	, _recording (false)
{
}

CubaseAutoQuantize::~CubaseAutoQuantize ()
{
}

void
CubaseAutoQuantize::set_session (Session* s)
{
	SessionHandlePtr::set_session (s);
	_recording = false;
	_before.clear ();
	if (_session) {
		_session->RecordStateChanged.connect (_session_connections, MISSING_INVALIDATOR,
		                                      std::bind (&CubaseAutoQuantize::record_state_changed, this), gui_context ());
	}
}

void
CubaseAutoQuantize::set_enabled (bool on)
{
	_enabled = on;
}

set<shared_ptr<Region> >
CubaseAutoQuantize::midi_regions () const
{
	set<shared_ptr<Region> > out;
	if (!_session) {
		return out;
	}
	shared_ptr<RouteList const> routes = _session->get_routes ();
	for (auto const& r : *routes) {
		shared_ptr<MidiTrack> mt = dynamic_pointer_cast<MidiTrack> (r);
		if (!mt || !mt->playlist ()) {
			continue;
		}
		shared_ptr<RegionList> rl = mt->playlist ()->region_list ();
		for (auto const& reg : *rl) {
			if (dynamic_pointer_cast<MidiRegion> (reg)) {
				out.insert (reg);
			}
		}
	}
	return out;
}

void
CubaseAutoQuantize::record_state_changed ()
{
	if (!_session) {
		return;
	}
	if (_session->actively_recording ()) {
		_before = midi_regions ();
		_recording = true;
		return;
	}
	if (!_recording) {
		return;
	}
	_recording = false;
	if (_enabled) {
		/* the capture adds its regions a moment after the transport stops */
		Glib::signal_timeout ().connect_once (sigc::mem_fun (*this, &CubaseAutoQuantize::capture_done), 500);
	}
}

void
CubaseAutoQuantize::capture_done ()
{
	if (!_session || !_enabled) {
		return;
	}
	cubase_quantize_follow_meter (_session); /* 5.7b: the Bar base follows the meter at the playhead */
	set<shared_ptr<Region> > after = midi_regions ();
	vector<shared_ptr<Region> > fresh;
	for (auto const& r : after) {
		if (_before.find (r) == _before.end ()) {
			fresh.push_back (r);
		}
	}
	_before.clear ();
	if (fresh.empty ()) {
		return;
	}
	_session->begin_reversible_command (_("Auto Quantize"));
	for (auto const& r : fresh) {
		quantize_region (r);
	}
	_session->commit_reversible_command ();
}

void
CubaseAutoQuantize::quantize_region (shared_ptr<Region> r)
{
	shared_ptr<MidiRegion> mr = dynamic_pointer_cast<MidiRegion> (r);
	if (!mr) {
		return;
	}
	shared_ptr<MidiModel> model = mr->model ();
	if (!model) {
		return;
	}

	/* the classic quantize value (5.7) in beats: its length in ticks at 1920 per beat */
	int idx = cubase_current_quantize ();
	Temporal::Beats grid = Temporal::Beats::ticks (cubase_quantize_length_ticks (idx));

	Quantize quant (true, false, grid, grid, 1.0f, 0.0f, Temporal::Beats ());

	vector<Evoral::Sequence<Temporal::Beats>::Notes> v;
	{
		Evoral::Sequence<Temporal::Beats>::ReadLock lock (model->read_lock ());
		v.push_back (model->notes ());
	}

	PBD::Command* cmd = quant (model, mr->source_position ().beats (), v);
	if (cmd) {
		(*cmd) ();
		_session->add_command (cmd);
	}
}

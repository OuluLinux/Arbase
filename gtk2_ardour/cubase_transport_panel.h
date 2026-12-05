/*
 * Arbase 6.1: the Classic Arranger Transport Panel. See cubase_transport_panel.cc.
 */
#ifndef __gtk2_ardour_cubase_transport_panel_h__
#define __gtk2_ardour_cubase_transport_panel_h__

#include <ytkmm/box.h>

#include "big_transport_window.h"

class CubaseTransportLocators;
class CubaseTransportTimes;
class CubaseTransportMeters;
class CubaseTransportMarkers;
class CubaseTransportTempo;
class CubaseTransportMaster;
class CubaseTransportRecording;

/* The floating transport window of the Classic style. It is a BigTransportWindow (same toggle action, same WM
 * proxy), created by the factory when the Classic style is active. Its content is laid out in named slots, one
 * per section of the spec (6.1 step 1 table). Each later step fills one slot. */
class CubaseTransportPanel : public BigTransportWindow
{
public:
	CubaseTransportPanel ();
	void set_session (ARDOUR::Session* s);

	/* The slots (empty boxes until their step fills them). */
	Gtk::Box& slot_meters ()     { return *_slot_meters; }      /* 6.1 step 5: ASIO/disk bars, activity, master */
	Gtk::Box& slot_recording ()  { return *_slot_recording; }   /* 6.1 step 5: record modes, auto quantize */
	Gtk::Box& slot_locators ()   { return *_slot_locators; }    /* 6.2: left and right locators, punch, pre/post roll */
	Gtk::Box& slot_times ()      { return *_slot_times; }       /* 6.3: primary and secondary time, swap, nudge */
	Gtk::Box& slot_tempo ()      { return *_slot_tempo; }       /* 6.1 step 5: metronome, tempo, sync */
	Gtk::Box& slot_markers ()    { return *_slot_markers; }     /* 6.1 step 5: show markers, quick buttons */

private:
	Gtk::Box* _slot_meters;
	Gtk::Box* _slot_recording;
	Gtk::Box* _slot_locators;
	CubaseTransportLocators* _locators;
	CubaseTransportTimes* _times;
	CubaseTransportMeters* _meters;
	CubaseTransportMarkers* _markers;
	CubaseTransportTempo* _tempo;
	CubaseTransportMaster* _master;
	CubaseTransportRecording* _recording;
	Gtk::Box* _slot_times;
	Gtk::Box* _slot_tempo;
	Gtk::Box* _slot_markers;
};

#endif /* __gtk2_ardour_cubase_transport_panel_h__ */

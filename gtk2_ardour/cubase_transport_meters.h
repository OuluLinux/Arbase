/*
 * Arbase 6.1 step 5: the meters block of the Classic Transport Panel (DSP and overload, disk, audio out).
 * See cubase_transport_meters.cc.
 */
#ifndef __gtk2_ardour_cubase_transport_meters_h__
#define __gtk2_ardour_cubase_transport_meters_h__

#include <ytkmm/box.h>
#include <ytkmm/label.h>

#include "pbd/signals.h"
#include "ardour/session_handle.h"

#include "widgets/ardour_button.h"
#include "widgets/fastmeter.h"

class LevelMeterHBox;

class CubaseTransportMeters : public Gtk::VBox, public ARDOUR::SessionHandlePtr
{
public:
	CubaseTransportMeters ();
	~CubaseTransportMeters ();

	void set_session (ARDOUR::Session*);

private:
	ArdourWidgets::FastMeter* _dsp_bar;             /* engine DSP load, 0..100 % */
	ArdourWidgets::ArdourButton _overload_led;      /* latched: engine xrun (DSP overload) */
	ArdourWidgets::ArdourButton _disk_led;          /* latched: disk overrun or underrun */
	LevelMeterHBox* _out_meter;                     /* master bus peak (audio out) */
	Gtk::Label* _disk_label;
	ArdourWidgets::FastMeter* _in_bar;             /* sum of record-armed tracks' input peaks, 0..1 */
	ArdourWidgets::FastMeter* _midi_in_bar;        /* 6.5: record-armed MIDI tracks' input peak (the MIDI meter), 0..1 */
	sigc::connection _timer;
	PBD::ScopedConnection _xrun_conn;

	bool update ();
	void overload_clicked ();
	void disk_clicked ();
	void latch_overload ();
	void latch_disk ();
	void connect_engine ();
};

#endif /* __gtk2_ardour_cubase_transport_meters_h__ */

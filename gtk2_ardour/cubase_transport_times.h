/*
 * Arbase 6.3: the time displays of the Classic Transport Panel. See cubase_transport_times.cc.
 */
#ifndef __gtk2_ardour_cubase_transport_times_h__
#define __gtk2_ardour_cubase_transport_times_h__

#include <ytkmm/box.h>
#include <ytkmm/adjustment.h>
#include <ytkmm/label.h>
#include <ytkmm/scale.h>

#include "ardour/session_handle.h"

#include "widgets/ardour_button.h"
#include "audio_clock.h"

class CubaseTransportTimes : public Gtk::HBox, public ARDOUR::SessionHandlePtr
{
public:
	CubaseTransportTimes ();

	void set_session (ARDOUR::Session*);

private:
	AudioClock _primary;   /* Bars+Beats by default */
	AudioClock _secondary; /* Seconds by default */
	ArdourWidgets::ArdourButton _format_button;
	ArdourWidgets::ArdourButton _swap_button;
	ArdourWidgets::ArdourButton _nudge_back;
	ArdourWidgets::ArdourButton _nudge_fwd;
	Gtk::Adjustment _pos_adj;   /* the position slider: session start to session end, in samples */
	Gtk::HScale _position;
	bool _pos_updating;
	sigc::connection _pos_timer;

	bool update_position ();
	bool position_pressed (GdkEventButton*);
	void position_moved ();

	void format_menu ();
	void set_primary_mode (AudioClock::Mode);
	void swap ();
	void refresh_format_label ();
};

#endif /* __gtk2_ardour_cubase_transport_times_h__ */

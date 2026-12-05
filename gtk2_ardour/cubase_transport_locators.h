/*
 * Arbase 6.2: the locators block of the Classic Transport Panel (left and right locators with cycle
 * and punch). See cubase_transport_locators.cc.
 */
#ifndef __gtk2_ardour_cubase_transport_locators_h__
#define __gtk2_ardour_cubase_transport_locators_h__

#include <ytkmm/box.h>
#include <ytkmm/button.h>
#include <ytkmm/spinbutton.h>

#include "ardour/location.h"
#include "ardour/session_handle.h"

#include "widgets/ardour_button.h"
#include "audio_clock.h"

class CubaseTransportLocators : public Gtk::HBox, public ARDOUR::SessionHandlePtr
{
public:
	CubaseTransportLocators ();

	void set_session (ARDOUR::Session*);

private:
	AudioClock _left_clock;     /* loop start (cycle left locator) */
	AudioClock _right_clock;    /* loop end (cycle right locator) */
	AudioClock _punch_in_clock; /* punch in */
	AudioClock _punch_out_clock;/* punch out */
	ArdourWidgets::ArdourButton _punch_in_button;
	ArdourWidgets::ArdourButton _punch_out_button;
	ArdourWidgets::ArdourButton _go_left_button;
	ArdourWidgets::ArdourButton _go_right_button;
	Gtk::SpinButton _pre_roll_spin;  /* the RC setting preroll-seconds, or its bar count (see _roll_in_bars) */
	ArdourWidgets::ArdourButton _pre_roll_unit; /* "s" or "bars": a negative preroll-seconds means bars */
	Gtk::SpinButton _post_roll_spin; /* GUI-only post-roll, seconds, kept in the session extra XML */
	bool _roll_in_bars;
	bool _updating_rolls;
	void pre_roll_changed ();
	void pre_roll_unit_clicked ();
	void post_roll_changed ();
	void load_rolls ();

	bool _updating; /* true while the clocks are set from the session, so they do not write back */

	void refresh ();
	void location_moved (ARDOUR::Location*);
	void left_changed ();
	void right_changed ();
	void punch_in_changed ();
	void punch_out_changed ();
	void go_left ();
	void go_right ();
};

#endif /* __gtk2_ardour_cubase_transport_locators_h__ */

/*
 * Arbase 6.1 step 5 (tempo, metronome, sync): the block of the Classic Transport Panel. See cubase_transport_tempo.cc.
 */
#ifndef __gtk2_ardour_cubase_transport_tempo_h__
#define __gtk2_ardour_cubase_transport_tempo_h__

#include <ytkmm/box.h>
#include <ytkmm/label.h>

#include "ardour/session_handle.h"

#include "widgets/ardour_button.h"

class CubaseTransportTempo : public Gtk::VBox, public ARDOUR::SessionHandlePtr
{
public:
	CubaseTransportTempo ();

	void set_session (ARDOUR::Session*);

private:
	ArdourWidgets::ArdourButton _click;
	ArdourWidgets::ArdourButton _click_on_rec;
	ArdourWidgets::ArdourButton _ext_sync;
	ArdourWidgets::ArdourButton _metronome_setup;
	ArdourWidgets::ArdourButton _sync_settings;
	void open_preferences_clicked ();
	Gtk::Label _tempo_label;
	Gtk::Label _meter_label;
	sigc::connection _timer;

	bool update ();
};

#endif /* __gtk2_ardour_cubase_transport_tempo_h__ */

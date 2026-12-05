/*
 * Arbase 6.1 (record modes, precount): the recording block of the Classic Transport Panel. See cubase_transport_recording.cc.
 */
#ifndef __gtk2_ardour_cubase_transport_recording_h__
#define __gtk2_ardour_cubase_transport_recording_h__

#include <ytkmm/box.h>
#include <ytkmm/label.h>

#include "ardour/session_handle.h"
#include "ardour/types.h"

#include "widgets/ardour_button.h"
#include "widgets/ardour_dropdown.h"

#include "cubase_auto_quantize.h"

class CubaseTransportRecording : public Gtk::VBox, public ARDOUR::SessionHandlePtr
{
public:
	CubaseTransportRecording ();
	~CubaseTransportRecording ();

	void set_session (ARDOUR::Session*);

private:
	ArdourWidgets::ArdourDropdown _mode;
	ArdourWidgets::ArdourButton _precount;
	ArdourWidgets::ArdourButton _auto_quantize_btn;
	CubaseAutoQuantize _auto_quantize;
	bool _updating;
	sigc::connection _timer;

	void mode_chosen (ARDOUR::RecordMode);
	void precount_clicked ();
	void auto_quantize_clicked ();
	void sync_from_session ();
	bool update ();
};

#endif /* __gtk2_ardour_cubase_transport_recording_h__ */

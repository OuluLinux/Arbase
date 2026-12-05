/*
 * Arbase 6.1 (record modes): the recording block of the Classic Transport Panel. See cubase_transport_recording.cc.
 */
#ifndef __gtk2_ardour_cubase_transport_recording_h__
#define __gtk2_ardour_cubase_transport_recording_h__

#include <ytkmm/box.h>
#include <ytkmm/label.h>

#include "ardour/session_handle.h"
#include "ardour/types.h"

#include "widgets/ardour_dropdown.h"

class CubaseTransportRecording : public Gtk::VBox, public ARDOUR::SessionHandlePtr
{
public:
	CubaseTransportRecording ();

	void set_session (ARDOUR::Session*);

private:
	ArdourWidgets::ArdourDropdown _mode;
	bool _updating;

	void mode_chosen (ARDOUR::RecordMode);
	void sync_from_session ();
};

#endif /* __gtk2_ardour_cubase_transport_recording_h__ */

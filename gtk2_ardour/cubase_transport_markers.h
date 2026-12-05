/*
 * Arbase 6.1 step 5 (markers): the marker block of the Classic Transport Panel. See cubase_transport_markers.cc.
 */
#ifndef __gtk2_ardour_cubase_transport_markers_h__
#define __gtk2_ardour_cubase_transport_markers_h__

#include <ytkmm/box.h>
#include <ytkmm/label.h>

#include "ardour/session_handle.h"

#include "widgets/ardour_button.h"

class CubaseTransportMarkers : public Gtk::VBox, public ARDOUR::SessionHandlePtr
{
public:
	CubaseTransportMarkers ();

private:
	void goto_mark (int nth);
};

#endif /* __gtk2_ardour_cubase_transport_markers_h__ */

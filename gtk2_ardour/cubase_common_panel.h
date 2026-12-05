/*
 * Arbase 8.2c: the Classic common panel (monitor section controls at the left of the master strip).
 * See cubase_common_panel.cc and 8-mixconsole/2-common-panel.md.
 */
#ifndef __gtk2_ardour_cubase_common_panel_h__
#define __gtk2_ardour_cubase_common_panel_h__

#include <ytkmm/box.h>
#include <ytkmm/label.h>
#include <sigc++/connection.h>

#include "ardour/session_handle.h"
#include "widgets/ardour_button.h"

class CubaseCommonPanel : public Gtk::VBox, public ARDOUR::SessionHandlePtr
{
public:
	CubaseCommonPanel ();
	~CubaseCommonPanel ();

	void set_session (ARDOUR::Session*);

private:
	ArdourWidgets::ArdourButton _control_room; /* Disable Control Room (Studio tab): the session's monitor section */
	ArdourWidgets::ArdourButton _dim;
	ArdourWidgets::ArdourButton _mono;
	ArdourWidgets::ArdourButton _cut;
	Gtk::Label _header;
	Gtk::Label _source;
	sigc::connection _timer;

	void control_room_clicked ();
	void action_clicked (const char* group, const char* name);
	bool update ();
};

#endif /* __gtk2_ardour_cubase_common_panel_h__ */

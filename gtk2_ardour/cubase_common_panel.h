/*
 * Arbase 8.2c: the Classic common panel (monitor section controls at the left of the master strip).
 * See cubase_common_panel.cc and 8-mixconsole/2-common-panel.md.
 */
#ifndef __gtk2_ardour_cubase_common_panel_h__
#define __gtk2_ardour_cubase_common_panel_h__

#include <ytkmm/box.h>
#include <ytkmm/label.h>
#include <sigc++/connection.h>
#include <sigc++/signal.h>

#include "ardour/session_handle.h"
#include "widgets/ardour_button.h"
#include "widgets/ardour_fader.h"

class CubaseCommonPanel : public Gtk::VBox, public ARDOUR::SessionHandlePtr
{
public:
	CubaseCommonPanel ();
	~CubaseCommonPanel ();

	void set_session (ARDOUR::Session*);

	/* Arbase 8.3: emitted when the Extended button changes the view; the mixer applies it to its strips */
	sigc::signal<void> ExtendedToggled;

private:
	ArdourWidgets::ArdourButton _extended; /* Arbase 8.3: Extended view (inserts, sends, EQ in the strips) */
	ArdourWidgets::ArdourButton _control_room; /* Disable Control Room (Studio tab): the session's monitor section */
	ArdourWidgets::ArdourButton _dim;
	ArdourWidgets::ArdourButton _mono;
	ArdourWidgets::ArdourButton _cut;
	Gtk::Label _header;
	Gtk::Label _source;
	Gtk::Adjustment _fader_adj; /* Arbase 8.3: monitor level, the monitor out's gain (interface value) */
	ArdourWidgets::ArdourFader _fader;
	Gtk::Label _gain_label;
	bool _updating;
	sigc::connection _timer;

	void control_room_clicked ();
	void extended_clicked ();
	void action_clicked (const char* group, const char* name);
	bool update ();
	void fader_moved ();
};

#endif /* __gtk2_ardour_cubase_common_panel_h__ */

/*
 * Arbase 6.1 (master slider): the master output slider of the Classic Transport Panel. See cubase_transport_master.cc.
 */
#ifndef __gtk2_ardour_cubase_transport_master_h__
#define __gtk2_ardour_cubase_transport_master_h__

#include <ytkmm/adjustment.h>
#include <ytkmm/box.h>
#include <ytkmm/label.h>

#include "ardour/session_handle.h"

#include "widgets/ardour_fader.h"

class CubaseTransportMaster : public Gtk::VBox, public ARDOUR::SessionHandlePtr
{
public:
	CubaseTransportMaster ();
	~CubaseTransportMaster ();

	void set_session (ARDOUR::Session*);

private:
	Gtk::Adjustment _adj;                       /* the master gain as an interface fraction, 0..1 */
	ArdourWidgets::ArdourFader _fader;
	Gtk::Label _db_label;
	bool _updating;
	sigc::connection _timer;

	bool update ();
	void slider_moved ();
};

#endif /* __gtk2_ardour_cubase_transport_master_h__ */

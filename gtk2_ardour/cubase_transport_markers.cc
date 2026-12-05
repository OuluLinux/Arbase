/*
 * Arbase 6.1 step 5 (markers): quick-jump buttons for the markers, and Add Mark.
 *
 * The buttons reuse the stock actions Transport/goto-mark-N (Locate to Mark N) and Common/add-location-from-playhead.
 * Stock has 9 mark actions, so the spec's 15 quick buttons (1-5, 6-10, 11-15) are 9 here: NEW for 6-15.
 * Show Markers: NEW, not wired (stock has no toggle for the marker ruler).
 */
#include "gtkmm2ext/actions.h"

#include "cubase_transport_markers.h"

#include "pbd/i18n.h"

using namespace Gtk;
using namespace Gtkmm2ext;
using namespace ArdourWidgets;

CubaseTransportMarkers::CubaseTransportMarkers ()
{
	set_spacing (3);

	HBox* row = manage (new HBox);
	row->set_spacing (2);
	for (int i = 1; i <= 9; ++i) {
		std::string name = string_compose (X_("goto-mark-%1"), i);
		ArdourButton* b = manage (new ArdourButton (string_compose ("%1", i), ArdourButton::default_elements));
		b->set_related_action (ActionManager::get_action (X_("Transport"), name.c_str ()));
		row->pack_start (*b, false, false);
	}

	ArdourButton* add = manage (new ArdourButton (_("Add Mark"), ArdourButton::default_elements));
	add->set_related_action (ActionManager::get_action (X_("Common"), X_("add-location-from-playhead")));

	pack_start (*row, false, false);
	pack_start (*add, false, false);
	pack_start (*manage (new Label (_("Show Markers, buttons 10-15: NEW (not wired)"))), false, false);
}

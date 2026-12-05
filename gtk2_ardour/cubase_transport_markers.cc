/*
 * Arbase 6.1 step 5 (markers): quick-jump buttons for the markers, and Add Mark.
 *
 * The buttons reuse the stock actions Transport/goto-mark-N (Locate to Mark N) and Common/add-location-from-playhead.
 * Quick buttons 10-15 call PublicEditor::goto_nth_marker (the same method as the stock goto-mark actions, which
 * stop at 9). Show Markers is the stock Rulers/toggle-marker-ruler action (the marker ruler, not the Locations window).
 */
#include "gtkmm2ext/actions.h"

#include "cubase_transport_markers.h"

#include "pbd/i18n.h"

#include "public_editor.h"

using namespace Gtk;
using namespace Gtkmm2ext;
using namespace ArdourWidgets;
using namespace ARDOUR;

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

	HBox* row2 = manage (new HBox);
	row2->set_spacing (2);
	for (int i = 10; i <= 15; ++i) {
		ArdourButton* b = manage (new ArdourButton (string_compose ("%1", i), ArdourButton::default_elements));
		b->signal_clicked.connect (sigc::bind (sigc::mem_fun (*this, &CubaseTransportMarkers::goto_mark), i - 1));
		row2->pack_start (*b, false, false);
	}

	ArdourButton* show = manage (new ArdourButton (_("Show Markers"), ArdourButton::default_elements, true));
	show->set_related_action (ActionManager::get_action (X_("Rulers"), X_("toggle-marker-ruler")));

	ArdourButton* add = manage (new ArdourButton (_("Add Mark"), ArdourButton::default_elements));
	add->set_related_action (ActionManager::get_action (X_("Common"), X_("add-location-from-playhead")));

	pack_start (*row, false, false);
	pack_start (*row2, false, false);
	pack_start (*show, false, false);
	pack_start (*add, false, false);
}

void
CubaseTransportMarkers::goto_mark (int nth)
{
	PublicEditor::instance ().goto_nth_marker (nth);
}

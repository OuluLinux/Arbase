/*
 * Arbase 6.1: the Classic Arranger Transport Panel (layout skeleton, step 2).
 * Created by ARDOUR_UI::create_big_transport_window when the Classic style is active.
 *
 * Layout (top to bottom):
 *   row 1: left column (meters) | centre (recording, transport buttons, times) | right column (markers)
 *   row 2: locators (6.2) | tempo, metronome, sync (step 5)
 * Each section is a slot box; empty slots show a grey caption until their step fills them.
 */
#include <ytkmm/box.h>
#include <ytkmm/frame.h>
#include <ytkmm/label.h>

#include "cubase_transport_panel.h"
#include "cubase_transport_locators.h" /* Arbase 6.2 */
#include "cubase_transport_times.h" /* Arbase 6.3 */
#include "cubase_transport_meters.h" /* Arbase 6.1 step 5 */
#include "cubase_transport_markers.h" /* Arbase 6.1 step 5 */
#include "cubase_transport_tempo.h" /* Arbase 6.1 step 5 */
#include "cubase_transport_master.h" /* Arbase 6.1 master slider */
#include "cubase_transport_recording.h" /* Arbase 6.1 record modes */

#include "pbd/i18n.h"

using namespace Gtk;

static Frame*
section (const std::string& caption, Box* slot_box)
{
	Frame* f = manage (new Frame);
	VBox* inner = manage (new VBox);
	inner->set_spacing (2);
	inner->set_border_width (3);
	inner->pack_start (*slot_box, true, true);
	f->add (*inner);
	Label* l = manage (new Label (caption));
	l->set_alignment (0.0, 0.5);
	f->set_label_widget (*l);
	return f;
}

CubaseTransportPanel::CubaseTransportPanel ()
	: BigTransportWindow ()
{
	_slot_meters    = manage (new VBox);
	_slot_recording = manage (new HBox);
	_slot_locators  = manage (new HBox);
	_slot_times     = manage (new HBox);
	_slot_tempo     = manage (new VBox);
	_slot_markers   = manage (new VBox);

	/* the transport buttons stay as they are: move them into the centre */
	VBox* root = dynamic_cast<VBox*> (get_child ());
	if (root) {
		root->remove (transport_ctrl);
	}

	HBox* top = manage (new HBox);
	top->set_spacing (4);

	VBox* left = manage (new VBox);
	left->set_spacing (4);
	left->pack_start (*section (_("Meters (6.1 step 5)"), _slot_meters), true, true);

	_meters = manage (new CubaseTransportMeters);
	_markers = manage (new CubaseTransportMarkers);
	_slot_markers->pack_start (*_markers, true, true);
	_tempo = manage (new CubaseTransportTempo);
	_master = manage (new CubaseTransportMaster);
	_slot_meters->pack_start (*_master, false, false);
	_recording = manage (new CubaseTransportRecording);
	_slot_recording->pack_start (*_recording, true, true);
	_slot_tempo->pack_start (*_tempo, true, true);
	_slot_meters->pack_start (*_meters, true, true);
	_times = manage (new CubaseTransportTimes);
	_slot_times->pack_start (*_times, true, true);
	VBox* centre = manage (new VBox);
	centre->set_spacing (4);
	centre->pack_start (*section (_("Recording (6.1 step 5)"), _slot_recording), false, false);
	centre->pack_start (transport_ctrl, false, false);
	centre->pack_start (*section (_("Time displays (6.3)"), _slot_times), false, false);

	VBox* right = manage (new VBox);
	right->set_spacing (4);
	right->pack_start (*section (_("Markers (6.1 step 5)"), _slot_markers), true, true);

	top->pack_start (*left, true, true);
	top->pack_start (*centre, false, false);
	top->pack_start (*right, true, true);

	HBox* bottom = manage (new HBox);
	bottom->set_spacing (4);
	_locators = manage (new CubaseTransportLocators);
	_slot_locators->pack_start (*_locators, true, true);
	bottom->pack_start (*section (_("Locators and cycle/punch (6.2)"), _slot_locators), true, true);
	bottom->pack_start (*section (_("Tempo, metronome, sync (6.1 step 5)"), _slot_tempo), false, false);

	VBox* all = manage (new VBox);
	all->set_spacing (4);
	all->set_border_width (4);
	all->pack_start (*top, true, true);
	all->pack_start (*bottom, false, false);

	if (root) {
		root->pack_start (*all, true, true);
	}
	show_all ();
}

void
CubaseTransportPanel::set_session (ARDOUR::Session* s)
{
	BigTransportWindow::set_session (s);
	_locators->set_session (s);
	_times->set_session (s);
	_meters->set_session (s);
	_tempo->set_session (s);
	_master->set_session (s);
	_recording->set_session (s);
}

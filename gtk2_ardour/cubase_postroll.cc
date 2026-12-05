/*
 * Arbase 6.2 (post-roll): a GUI-only post-roll. Ardour has no post-roll setting, so the value lives in the
 * session extra XML as <Arbase postroll="s"/>, and a 50 ms watcher stops the transport postroll seconds after
 * the playhead passes punch-out. Only when punch-out is on and the transport rolls.
 */
#include <glibmm/main.h>

#include "ardour/session.h"
#include "ardour/location.h"
#include "ardour/types.h"

#include "pbd/xml++.h"

#include "ardour_ui.h"
#include "cubase_postroll.h"
#include "cubase_ui_style.h"

using namespace ARDOUR;

double
cubase_postroll_seconds (Session* s)
{
	if (!s) {
		return 0.0;
	}
	XMLNode* node = s->extra_xml ("Arbase", false);
	if (!node) {
		return 0.0;
	}
	XMLProperty const* p = node->property ("postroll");
	if (!p) {
		return 0.0;
	}
	double v = 0.0;
	if (sscanf (p->value ().c_str (), "%lf", &v) != 1 || v < 0.0) {
		return 0.0;
	}
	return v;
}

void
cubase_postroll_set_seconds (Session* s, double seconds)
{
	if (!s) {
		return;
	}
	XMLNode* node = s->extra_xml ("Arbase", true);
	char buf[32];
	snprintf (buf, sizeof (buf), "%.3f", seconds < 0.0 ? 0.0 : seconds);
	node->set_property ("postroll", std::string (buf));
}

namespace {

/* the armed stop point, or 0 when not armed */
samplepos_t stop_at = 0;

bool
watch_tick ()
{
	if (!cubase_ui_style_active ()) {
		return true;
	}
	Session* s = ARDOUR_UI::instance ()->the_session ();
	if (!s || !s->transport_rolling () || !s->config.get_punch_out ()) {
		stop_at = 0;
		return true;
	}
	Location* punch = s->locations ()->auto_punch_location ();
	const double post = cubase_postroll_seconds (s);
	if (!punch || post <= 0.0) {
		stop_at = 0;
		return true;
	}

	const samplepos_t pos = s->audible_sample ();
	const samplepos_t out = punch->end_sample ();

	if (pos < out) {
		/* before punch-out (a locate back or a loop): disarm */
		stop_at = 0;
		return true;
	}
	if (stop_at == 0) {
		/* the playhead has just passed punch-out: arm the stop */
		stop_at = out + (samplepos_t) (post * s->sample_rate ());
	}
	if (pos >= stop_at) {
		stop_at = 0;
		s->request_stop (false, true);
	}
	return true;
}

bool started = false;

} /* namespace */

void
cubase_postroll_start_watch ()
{
	if (started) {
		return;
	}
	started = true;
	Glib::signal_timeout ().connect (sigc::ptr_fun (watch_tick), 50);
}

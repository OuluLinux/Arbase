/*
 * Arbase 5.5b: the Cubase audio clip identifier. See cubase_clip.h.
 * The identifier is the name of the clip's source (the file), shown small at the bottom left.
 */
#include "ardour/audioregion.h"
#include "ardour/audiosource.h"

#include "canvas/container.h"
#include "canvas/text.h"

#include "pbd/i18n.h"
#include "pbd/command.h"
#include "pbd/stateful_diff_command.h"
#include "pbd/xml++.h"

#include "ardour/dB.h"
#include "ardour/session.h"
#include "canvas/rectangle.h"
#include "gtkmm2ext/colors.h"
#include "ui_config.h"
#include "gtkmm2ext/colors.h"

#include "cubase_clip.h"
#include "cubase_ui_style.h"

namespace {
const double identifier_x = 4.0; /* from the clip's left edge */
const double identifier_bottom = 3.0; /* from the clip's bottom edge */
}

ArdourCanvas::Text*
cubase_clip_identifier_attach (ArdourCanvas::Container* group, std::shared_ptr<ARDOUR::AudioRegion> region)
{
	if (!cubase_ui_style_active () || !group || !region) {
		return 0;
	}
	std::shared_ptr<ARDOUR::Source> src = region->source (0);
	ArdourCanvas::Text* text = new ArdourCanvas::Text (group);
	text->set_font_description (Pango::FontDescription (UIConfiguration::instance ().get_ArdourSmallFont ()));
	text->set_color (0xddddddff); /* RGBA */
	text->set (src ? src->name () : region->name ());
	text->set_position (ArdourCanvas::Duple (identifier_x, 0));
	return text;
}

void
cubase_clip_identifier_place (ArdourCanvas::Text* text, double height)
{
	if (!text) {
		return;
	}
	text->set_position (ArdourCanvas::Duple (identifier_x, height - identifier_bottom - text->text_height ()));
}

/* ---- Arbase 5.5f: fade handles and the volume handle ---- */

bool
cubase_clip_handles_always_visible ()
{
	return cubase_ui_style_active ();
}

void
cubase_clip_fade_handles_show (ArdourCanvas::Rectangle* fade_in, ArdourCanvas::Rectangle* fade_out, double pixel_width)
{
	if (!cubase_clip_handles_always_visible () || pixel_width <= 20.0) {
		return;
	}
	if (fade_in) {
		fade_in->show ();
	}
	if (fade_out) {
		fade_out->show ();
	}
}

namespace {

const double volume_handle_width = 12.0;
const double volume_handle_height = 8.0;
const double volume_db_per_pixel = 0.1;
const float volume_max_gain = 2.0f; /* about +6 dB */

struct VolumeDrag {
	std::shared_ptr<ARDOUR::AudioRegion> region;
	ARDOUR::Session* session;
	ArdourCanvas::Rectangle* handle;
	bool active;
	double grab_y;
	float start_gain;
	bool moved;
	VolumeDrag () : session (0), handle (0), active (false), grab_y (0), start_gain (1.0f), moved (false) {}
};

bool
volume_event (std::shared_ptr<VolumeDrag> d, GdkEvent* ev)
{
	switch (ev->type) {
	case GDK_BUTTON_PRESS:
		if (ev->button.button != 1 || d->active) {
			return true;
		}
		/* upstream gain change pattern: clear the recorded changes, change, then a diff command */
		d->region->clear_changes ();
		d->active = true;
		d->grab_y = ev->button.y_root;
		d->start_gain = d->region->scale_amplitude ();
		d->moved = false;
		d->handle->grab ();
		return true;
	case GDK_MOTION_NOTIFY:
		if (!d->active) {
			return true;
		}
		{
			double const db = (d->grab_y - ev->motion.y_root) * volume_db_per_pixel;
			float gain = d->start_gain * dB_to_coefficient (db);
			if (gain > volume_max_gain) {
				gain = volume_max_gain;
			}
			if (gain < 0.0f) {
				gain = 0.0f;
			}
			d->region->set_scale_amplitude (gain);
			d->moved = true;
		}
		return true;
	case GDK_BUTTON_RELEASE:
		if (!d->active) {
			return true;
		}
		d->handle->ungrab ();
		if (d->moved) {
			/* add_command needs an open undo transaction, or the command is dropped */
			d->session->begin_reversible_command (_("change clip volume"));
			d->session->add_command (new PBD::StatefulDiffCommand (d->region));
			d->session->commit_reversible_command ();
		}
		d->active = false;
		return true;
	default:
		return false;
	}
}

} // namespace

ArdourCanvas::Rectangle*
cubase_clip_volume_handle_attach (ArdourCanvas::Container* group, std::shared_ptr<ARDOUR::AudioRegion> region, ARDOUR::Session* session)
{
	if (!cubase_clip_handles_always_visible () || !group || !region || !session) {
		return 0;
	}
	ArdourCanvas::Rectangle* h = new ArdourCanvas::Rectangle (group);
	h->set_outline_color (Gtkmm2ext::rgba_to_color (0, 0, 0, 1.0));
	h->set_fill_color (UIConfiguration::instance ().color ("inactive fade handle"));
	std::shared_ptr<VolumeDrag> d = std::make_shared<VolumeDrag> ();
	d->region = region;
	d->session = session;
	d->handle = h;
	h->Event.connect ([d] (GdkEvent* ev) { return volume_event (d, ev); });
	return h;
}

void
cubase_clip_volume_handle_place (ArdourCanvas::Rectangle* handle, double pixel_width)
{
	if (!handle) {
		return;
	}
	if (!cubase_clip_handles_always_visible () || pixel_width <= 20.0) {
		handle->hide ();
		return;
	}
	double const x = pixel_width / 2.0;
	handle->set (ArdourCanvas::Rect (x - volume_handle_width / 2.0, 0.0, x + volume_handle_width / 2.0, volume_handle_height));
	handle->show ();
	handle->raise_to_top ();
}


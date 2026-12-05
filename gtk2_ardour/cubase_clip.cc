/*
 * Arbase 5.5b: the Cubase audio clip identifier. See cubase_clip.h.
 * The identifier is the name of the clip's source (the file), shown small at the bottom left.
 */
#include "ardour/audioregion.h"
#include "ardour/audiosource.h"

#include "canvas/container.h"
#include "canvas/text.h"

#include "pbd/i18n.h"
#include "gtkmm2ext/colors.h"
#include "ui_config.h"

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

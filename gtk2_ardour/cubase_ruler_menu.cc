/*
 * Arbase 7.3: the ruler format menu. See cubase_ruler_menu.h.
 */
#include <ytkmm/checkmenuitem.h>
#include <ytkmm/menuitem.h>

#include "gtkmm2ext/actions.h"

#include "pbd/i18n.h"

#include "cubase_ruler_menu.h"


void
cubase_ruler_format_items (Gtk::Menu& menu)
{
	struct Format {
		const char* label;
		const char* action;
	};
	const Format formats[] = {
		{ N_("Bars+Beats"), "toggle-bbt-ruler" },
		{ N_("Seconds"),    "toggle-minsec-ruler" },
		{ N_("Timecode"),   "toggle-timecode-ruler" },
		{ N_("Samples"),    "toggle-samples-ruler" },
	};

	for (size_t i = 0; i < sizeof (formats) / sizeof (formats[0]); ++i) {
		Gtk::CheckMenuItem* item = new Gtk::CheckMenuItem;
		Glib::RefPtr<Gtk::Action> a = ActionManager::get_action ("Rulers", formats[i].action, false);
		if (a) {
			gtk_activatable_set_related_action (GTK_ACTIVATABLE (item->gobj ()), a->gobj ());
		}
		item->set_label (_(formats[i].label)); /* after the action: the action's own label is not the format name */
		menu.append (*item);
	}

	/* 60 fps (user): the user frame rate of the timecode ruler. Not built. */
	Gtk::MenuItem* fps = new Gtk::MenuItem (_("60 fps (user): NEW, not yet built"));
	fps->set_sensitive (false);
	fps->set_tooltip_text (_("NEW: the user frame rate ruler is not built yet (Classic Arranger follow-up)"));
	menu.append (*fps);

	menu.show_all ();
}

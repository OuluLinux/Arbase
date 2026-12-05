/*
 * Arbase 7.3: the clip palette. See cubase_clip_palette.h.
 */
#include <cstdlib>
#include <iostream>

#include <ytkmm/box.h>
#include <ytkmm/button.h>
#include <ytkmm/table.h>
#include <ytkmm/window.h>

#include "gtkmm2ext/actions.h"

#include "pbd/i18n.h"

#include "cubase_clip_palette.h"

using namespace Gtk;

namespace {

struct PaletteTool {
	const char* label;
	const char* action;   /* Arbase group action from cubase_edit_tools.cc (7.2) */
};

/* Two rows of six, in the Cubase palette order (the order of the tools is "to verify") */
const PaletteTool palette_tools[12] = {
	{ N_("Object"),    "arbase-select-tool-object" },
	{ N_("Range"),     "arbase-select-tool-range" },
	{ N_("Split"),     "arbase-select-tool-split" },
	{ N_("Glue"),      "arbase-select-tool-glue" },
	{ N_("Erase"),     "arbase-select-tool-erase" },
	{ N_("Zoom"),      "arbase-select-tool-zoom" },
	{ N_("Mute"),      "arbase-select-tool-mute" },
	{ N_("Time Warp"), "arbase-select-tool-timewarp" },
	{ N_("Draw"),      "arbase-select-tool-draw" },
	{ N_("Scrub"),     "arbase-select-tool-scrub" },
	{ N_("Colorize"),  "arbase-select-tool-colorize" },
	{ N_("Line"),      "arbase-line-tool" },
};

class ClipPalette : public Gtk::Window
{
public:
	ClipPalette ();
	void present_at (int x, int y, sigc::slot<void> more);

protected:
	bool on_key_press_event (GdkEventKey* ev);
	bool on_focus_out (GdkEventFocus*);

private:
	sigc::slot<void> _more;

	void run_tool (std::string action);
	void run_more ();
};

ClipPalette::ClipPalette ()
	: Gtk::Window (Gtk::WINDOW_TOPLEVEL)
{
	set_decorated (false);
	set_resizable (false);
	set_skip_taskbar_hint (true);
	/* A click outside takes the focus away, and the palette closes */
	signal_focus_out_event ().connect (sigc::mem_fun (*this, &ClipPalette::on_focus_out), false);

	Gtk::VBox* vbox = manage (new Gtk::VBox);
	Gtk::Table* table = manage (new Gtk::Table (2, 6, true));

	for (int i = 0; i < 12; ++i) {
		Gtk::Button* b = manage (new Gtk::Button (_(palette_tools[i].label)));
		b->signal_clicked ().connect (sigc::bind (sigc::mem_fun (*this, &ClipPalette::run_tool), std::string (palette_tools[i].action)));
		table->attach (*b, i % 6, i % 6 + 1, i / 6, i / 6 + 1);
	}

	Gtk::Button* more = manage (new Gtk::Button (_("Menu...")));
	more->signal_clicked ().connect (sigc::mem_fun (*this, &ClipPalette::run_more));

	vbox->pack_start (*table, true, true);
	vbox->pack_start (*more, false, false);
	add (*vbox);
}

void
ClipPalette::present_at (int x, int y, sigc::slot<void> more)
{
	_more = more;
	move (x, y);
	show_all ();
}

bool
ClipPalette::on_focus_out (GdkEventFocus*)
{
	hide ();
	return false;
}

bool
ClipPalette::on_key_press_event (GdkEventKey* ev)
{
	if (ev->keyval == GDK_Escape) {
		hide ();
		return true;
	}
	return Gtk::Window::on_key_press_event (ev);
}

void
ClipPalette::run_tool (std::string action)
{
	hide ();
	Glib::RefPtr<Gtk::Action> a = ActionManager::get_action ("Arbase", action.c_str (), false);
	if (a) {
		a->activate ();
	}
}

void
ClipPalette::run_more ()
{
	hide ();
	if (_more) {
		_more ();
	}
}

ClipPalette* palette = 0;

} /* anonymous namespace */

void
cubase_clip_palette_show (int x_root, int y_root, sigc::slot<void> more)
{
	if (getenv ("ARBASE_TRACE_TOOLS")) {
		std::cerr << "arbase-palette: show at " << x_root << "," << y_root << std::endl;
	}
	if (!palette) {
		palette = new ClipPalette ();
	}
	palette->present_at (x_root - 12, y_root - 12, more);
}

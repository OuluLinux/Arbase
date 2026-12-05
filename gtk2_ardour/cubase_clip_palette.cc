/*
 * Arbase 7.3: the clip palette. See cubase_clip_palette.h.
 */
#include <cstdlib>
#include <iostream>
#include <vector>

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
	bool on_button_press_event (GdkEventButton* ev);
	void on_hide ();

private:
	sigc::slot<void> _more;
	int _x;
	int _y;
	std::vector<Gtk::Button*> _buttons;

	void run_tool (std::string action);
	void run_more ();
	bool grab_pointer ();
};

/* Arbase 7.3: a popup window (no decorations, no focus-out handler). It is shown from an idle
 * callback, after the context-menu path has finished, and it closes on Escape, a button, or a
 * press outside of it (the pointer is grabbed while it is open). It is hidden, never deleted, so
 * a signal handler never frees the window it is running in. */
ClipPalette::ClipPalette ()
	: Gtk::Window (Gtk::WINDOW_POPUP)
	, _x (0)
	, _y (0)
{
	set_resizable (false);

	Gtk::VBox* vbox = manage (new Gtk::VBox);
	Gtk::Table* table = manage (new Gtk::Table (2, 6, true));

	for (int i = 0; i < 12; ++i) {
		Gtk::Button* b = manage (new Gtk::Button (_(palette_tools[i].label)));
		b->signal_clicked ().connect (sigc::bind (sigc::mem_fun (*this, &ClipPalette::run_tool), std::string (palette_tools[i].action)));
		_buttons.push_back (b);
		table->attach (*b, i % 6, i % 6 + 1, i / 6, i / 6 + 1);
	}

	Gtk::Button* more = manage (new Gtk::Button (_("Menu...")));
	more->signal_clicked ().connect (sigc::mem_fun (*this, &ClipPalette::run_more));
	_buttons.push_back (more);

	vbox->pack_start (*table, true, true);
	vbox->pack_start (*more, false, false);
	add (*vbox);
}

void
ClipPalette::present_at (int x, int y, sigc::slot<void> more)
{
	_more = more;
	_x = x;
	_y = y;
	move (x, y);
	show_all ();
	/* the window is mapped by now: grab the pointer so a press outside closes the palette */
	grab_pointer ();
}

bool
ClipPalette::grab_pointer ()
{
	Glib::RefPtr<Gdk::Window> w = get_window ();
	if (!w) {
		return false;
	}
	return gdk_pointer_grab (w->gobj (), false,
	                         GdkEventMask (GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK),
	                         NULL, NULL, GDK_CURRENT_TIME) == GDK_GRAB_SUCCESS;
}

void
ClipPalette::on_hide ()
{
	gdk_pointer_ungrab (GDK_CURRENT_TIME);
	Gtk::Window::on_hide ();
}

bool
ClipPalette::on_button_press_event (GdkEventButton* ev)
{
	Gtk::Allocation a = get_allocation ();
	bool inside = ev->x >= 0 && ev->y >= 0 && ev->x < a.get_width () && ev->y < a.get_height ();
	if (!inside) {
		/* a press outside closes the palette and is not passed on */
		hide ();
		return true;
	}
	/* the pointer grab keeps the release from reaching the button, so the button under the press is activated here */
	for (std::vector<Gtk::Button*>::iterator i = _buttons.begin (); i != _buttons.end (); ++i) {
		Gtk::Allocation b = (*i)->get_allocation ();
		if (ev->x >= b.get_x () && ev->y >= b.get_y () && ev->x < b.get_x () + b.get_width () && ev->y < b.get_y () + b.get_height ()) {
			(*i)->clicked ();
			return true;
		}
	}
	return Gtk::Window::on_button_press_event (ev);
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
struct PendingShow {
	int x;
	int y;
	sigc::slot<void> more;
};
PendingShow pending;

/* runs from the idle loop, after the caller (the context-menu path) has returned */
bool
show_pending ()
{
	if (!palette) {
		palette = new ClipPalette ();
	}
	palette->present_at (pending.x, pending.y, pending.more);
	return false;
}

} /* anonymous namespace */

void
cubase_clip_palette_show (int x_root, int y_root, sigc::slot<void> more)
{
	if (getenv ("ARBASE_TRACE_TOOLS")) {
		std::cerr << "arbase-palette: show at " << x_root << "," << y_root << std::endl;
	}
	pending.x = x_root - 12;
	pending.y = y_root - 12;
	pending.more = more;
	Glib::signal_idle ().connect (sigc::ptr_fun (&show_pending));
}

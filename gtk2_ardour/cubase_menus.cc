/*
 * Arbase 7.1 / 7.1b: the Classic menu bar. The menu file cubase.menus is generated from MENUBAR.md by
 * tools/arbase-gen-cubase-menus.py, which also writes the two .inc files below.
 *
 * Mapped entries use the existing Ardour actions. The NEW entries and the Cubase sub-menus are stub actions:
 * NEW items are insensitive, with a tooltip naming the phase that implements them, and stay in the menu.
 * "Precount On" is an Arbase action (cubase-precount), registered here.
 *
 * Start-up check: every action name the menu file uses must resolve through ActionManager. A miss is logged
 * as a warning, with the name, so a rename in Ardour shows up at start-up and not as a silent dead item.
 */
#include "gtkmm2ext/actions.h"
#include "gtkmm2ext/bindings.h"

#include "ardour/session.h"
#include "ardour/session_configuration.h"

#include "ardour_ui.h"
#include "cubase_menus.h"

#include "pbd/i18n.h"
#include <iostream>

using namespace Gtkmm2ext;

namespace {
struct CubaseMenuStub {
	char const* name;
	char const* label;
	char const* tooltip;
	bool        is_menu;
};

CubaseMenuStub const stubs[] = {
#include "cubase_menu_stubs.inc"
};

char const* const popup_names[] = {
#include "cubase_popup_names.inc"
};

char const* const menu_actions[] = {
#include "cubase_menu_actions.inc"
};

/* Precount On: the session's count-in setting (the same as the Precount button in the Transport Panel) */
void
cubase_precount_on ()
{
	ARDOUR::Session* s = ARDOUR_UI::instance ()->the_session ();
	if (s) {
		s->config.set_count_in (!s->config.get_count_in ());
	}
}
}

void
cubase_register_menu_stubs ()
{
	Gtkmm2ext::Bindings* global_keys = Bindings::get_bindings (X_("Global"));
	Glib::RefPtr<Gtk::ActionGroup> group = ActionManager::create_action_group (global_keys, X_("CubaseMenus"));

	Glib::RefPtr<Gtk::Action> precount = ActionManager::register_action (group, "cubase-precount", _("Precount On"));
	precount->signal_activate ().connect (sigc::ptr_fun (&cubase_precount_on));

	for (CubaseMenuStub const& s : stubs) {
		Glib::RefPtr<Gtk::Action> act = ActionManager::register_action (group, s.name, s.label);
		if (!s.is_menu) {
			act->set_sensitive (false);
			act->set_tooltip (s.tooltip);
		}
	}
}

void
cubase_check_menu_actions ()
{
	unsigned int misses = 0;
	for (char const* name : menu_actions) {
		if (!ActionManager::action_name_exists (name)) {
			std::cerr << "Classic menu: action '" << name << "' does not resolve (cubase.menus)" << std::endl;
			++misses;
		}
	}
	if (misses) {
		std::cerr << "Classic menu: " << misses << " action(s) missing" << std::endl;
	}
	/* Arbase 7.3b: every <popup> of the upstream menu file must exist in the Classic set (a missing one is a null popup) */
	unsigned int popup_misses = 0;
	for (char const* name : popup_names) {
		if (!ActionManager::get_widget ((std::string ("/") + name).c_str ())) {
			std::cerr << "Classic menu: popup '" << name << "' is missing (cubase.menus)" << std::endl;
			++popup_misses;
		}
	}
	if (popup_misses) {
		std::cerr << "Classic menu: " << popup_misses << " popup(s) missing" << std::endl;
	}
}

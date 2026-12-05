/*
 * Arbase 7.1: the Classic menu bar. The menu file cubase.menus is generated from MENUBAR.md by
 * tools/arbase-gen-cubase-menus.py. Mapped entries use the existing Ardour actions. The NEW entries and the
 * Cubase sub-menus are stub actions, registered here: NEW items are insensitive, with the tooltip
 * "not yet implemented", and stay in the menu (they are not removed).
 */
#include "gtkmm2ext/actions.h"
#include "gtkmm2ext/bindings.h"

#include "cubase_menus.h"

#include "pbd/i18n.h"

namespace {
struct CubaseMenuStub {
	char const* name;
	char const* label;
	bool        is_menu;
};

CubaseMenuStub const stubs[] = {
#include "cubase_menu_stubs.inc"
};
}

using namespace Gtkmm2ext;

void
cubase_register_menu_stubs ()
{
	Gtkmm2ext::Bindings* global_keys = Bindings::get_bindings (X_("Global"));
	Glib::RefPtr<Gtk::ActionGroup> group = ActionManager::create_action_group (global_keys, X_("CubaseMenus"));

	for (CubaseMenuStub const& s : stubs) {
		Glib::RefPtr<Gtk::Action> act = ActionManager::register_action (group, s.name, s.label);
		if (!s.is_menu) {
			act->set_sensitive (false);
			act->set_tooltip (_("not yet implemented"));
		}
	}
}

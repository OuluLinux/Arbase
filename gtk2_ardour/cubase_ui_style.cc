/*
 * Arbase: the ui-style switch helper. See cubase_ui_style.h.
 *
 * This file is part of Arbase, which is licensed under the GNU GPL v2 or later,
 * the same as Ardour.
 */

#include "ui_config.h"
#include "cubase_ui_style.h"

static bool        _snapshot_taken = false;
static std::string _style_in_use;

void
cubase_ui_style_snapshot ()
{
	if (!_snapshot_taken) {
		_style_in_use = UIConfiguration::instance().get_ui_style();
		_snapshot_taken = true;
	}
}

bool
cubase_ui_style_active ()
{
	cubase_ui_style_snapshot ();
	return _style_in_use == "cubase";
}

bool
cubase_ui_style_restart_needed ()
{
	cubase_ui_style_snapshot ();
	return UIConfiguration::instance().get_ui_style() != _style_in_use;
}

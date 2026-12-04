/*
 * Arbase: the ui-style switch helper. See cubase_ui_style.h.
 *
 * This file is part of Arbase, which is licensed under the GNU GPL v2 or later,
 * the same as Ardour.
 */

#include "ui_config.h"
#include "cubase_ui_style.h"

bool
cubase_ui_style_active ()
{
	return UIConfiguration::instance().get_ui_style() == "cubase";
}

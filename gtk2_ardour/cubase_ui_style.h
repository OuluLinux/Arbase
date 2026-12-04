/*
 * Arbase: the ui-style switch.
 *
 * "ardour" (default) keeps the upstream look and behaviour.
 * "cubase" selects the Classic Arranger style (Cubase 5 layout and behaviour).
 *
 * Code outside cubase_*.cc must use this helper, not compare the string itself.
 * See ARCHITECTURE.md (hook strategy) and ARBASE-HOOKS.md.
 *
 * This file is part of Arbase, which is licensed under the GNU GPL v2 or later,
 * the same as Ardour.
 */

#ifndef __gtk2_ardour_cubase_ui_style_h__
#define __gtk2_ardour_cubase_ui_style_h__

/** @return true when the ui-style configuration is "cubase". */
bool cubase_ui_style_active ();

#endif /* __gtk2_ardour_cubase_ui_style_h__ */

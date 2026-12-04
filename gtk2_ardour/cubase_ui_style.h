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

/** Record the ui-style value at start-up. Call once, after the UI configuration
 *  is loaded (UIConfiguration::post_gui_init). Later calls do nothing.
 */
void cubase_ui_style_snapshot ();

/** @return true when the style in use is "cubase". This is the value recorded by
 *  cubase_ui_style_snapshot(), not the current configuration, so a change made in
 *  Preferences does not switch the running GUI.
 */
bool cubase_ui_style_active ();

/** @return true when the configured ui-style differs from the one in use, so a
 *  restart is needed for the change to take effect.
 */
bool cubase_ui_style_restart_needed ();

#endif /* __gtk2_ardour_cubase_ui_style_h__ */

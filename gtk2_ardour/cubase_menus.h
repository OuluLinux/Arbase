/*
 * Arbase 7.1: the Classic menu file (cubase.menus) and its stub actions. See cubase_menus.cc.
 */
#ifndef __gtk2_ardour_cubase_menus_h__
#define __gtk2_ardour_cubase_menus_h__

/* Registers the stub actions used by cubase.menus. Call before ActionManager::load_menus (Classic only). */
void cubase_register_menu_stubs ();

/* Logs every action the Classic menu file uses that does not resolve. Call after load_menus. */
void cubase_check_menu_actions ();

#endif /* __gtk2_ardour_cubase_menus_h__ */

/*
 * Arbase 6.1: the Classic Arranger Transport Panel (first slice). See cubase_transport_panel.cc.
 */
#ifndef __gtk2_ardour_cubase_transport_panel_h__
#define __gtk2_ardour_cubase_transport_panel_h__

#include "big_transport_window.h"

/* The floating transport window of the Classic style. It is the BigTransportWindow (same transport buttons,
 * same toggle action and WM proxy) created by the factory when the Classic style is active. The Cubase
 * panel content (meters, locators, time displays, tempo, markers, keyboard) is added here in 6.1 steps 3-7. */
class CubaseTransportPanel : public BigTransportWindow
{
public:
	CubaseTransportPanel () {}
};

#endif /* __gtk2_ardour_cubase_transport_panel_h__ */

/*
 * Arbase 5.10: Cubase folder tracks, as a GUI-only folder over a route group.
 *
 * A folder is a route group named "Folder ..." with Mute and Solo shared by its members (the group's Mute and
 * Solo are the folder's). The folder's record (name, collapsed) is kept in the session's extra XML "ArbaseFolders",
 * so no engine object is added. Collapse hides the members (presentation hidden). See cubase_folder.cc.
 */
#ifndef __gtk2_ardour_cubase_folder_h__
#define __gtk2_ardour_cubase_folder_h__

#include <list>
#include <memory>
#include <string>
#include <vector>

namespace ARDOUR {
class Route;
class RouteGroup;
class Session;
}

/* Creates a folder over the routes (a route group with Mute and Solo shared), and records it in the session. */
std::shared_ptr<ARDOUR::RouteGroup> cubase_folder_create (ARDOUR::Session& s, std::list<std::shared_ptr<ARDOUR::Route> > const& routes);

/* The folder the route belongs to, or 0 when it is not in a folder. */
std::shared_ptr<ARDOUR::RouteGroup> cubase_folder_of (ARDOUR::Session& s, std::shared_ptr<ARDOUR::Route> r);

bool cubase_folder_is_folder (ARDOUR::Session& s, ARDOUR::RouteGroup const& g);
bool cubase_folder_collapsed (ARDOUR::Session& s, ARDOUR::RouteGroup const& g);
void cubase_folder_set_collapsed (ARDOUR::Session& s, ARDOUR::RouteGroup& g, bool collapsed);

/* The names of the folder's member tracks (the Contents of the Folder panel). */
std::vector<std::string> cubase_folder_contents (ARDOUR::RouteGroup const& g);

#endif /* __gtk2_ardour_cubase_folder_h__ */

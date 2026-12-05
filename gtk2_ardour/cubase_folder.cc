/*
 * Arbase 5.10: Cubase folder tracks over a route group. See cubase_folder.h.
 */
#include <algorithm>

#include "ardour/presentation_info.h"
#include "ardour/route.h"
#include "ardour/route_group.h"
#include "ardour/session.h"

#include "pbd/xml++.h"

#include "cubase_folder.h"

using namespace ARDOUR;
using std::shared_ptr;
using std::string;

namespace {

const char* folder_prefix = "Folder ";
const char* extra_name = "ArbaseFolders";

/* The record of a folder in the session's extra XML (created when asked). */
XMLNode*
record_of (Session& s, RouteGroup const& g, bool create)
{
	XMLNode* root = s.extra_xml (extra_name, create);
	if (!root) {
		return 0;
	}
	for (XMLNodeList::const_iterator i = root->children ().begin (); i != root->children ().end (); ++i) {
		string group;
		if ((*i)->name () == "Folder" && (*i)->get_property ("group", group) && group == g.name ()) {
			return *i;
		}
	}
	if (!create) {
		return 0;
	}
	XMLNode* n = new XMLNode ("Folder");
	n->set_property ("group", g.name ());
	n->set_property ("collapsed", false);
	root->add_child_nocopy (*n);
	return n;
}

} // namespace

shared_ptr<RouteGroup>
cubase_folder_create (Session& s, std::list<shared_ptr<Route> > const& routes)
{
	if (routes.empty ()) {
		return shared_ptr<RouteGroup> ();
	}
	/* a unique name: "Folder", "Folder 2", ... */
	string name = folder_prefix;
	name.pop_back ();
	for (int n = 2; s.route_group_by_name (name); ++n) {
		name = string (folder_prefix) + std::to_string (n);
	}
	shared_ptr<RouteGroup> g = s.new_route_group (name); /* a new group; new_route_group does not register it */
	s.add_route_group (g);
	g->set_mute (true);
	g->set_solo (true);
	for (std::list<shared_ptr<Route> >::const_iterator i = routes.begin (); i != routes.end (); ++i) {
		g->add (*i);
	}
	record_of (s, *g, true);
	return g;
}

shared_ptr<RouteGroup>
cubase_folder_of (Session& s, shared_ptr<Route> r)
{
	if (!r) {
		return shared_ptr<RouteGroup> ();
	}
	for (RouteGroupList::const_iterator i = s.route_groups ().begin (); i != s.route_groups ().end (); ++i) {
		if (!cubase_folder_is_folder (s, **i)) {
			continue;
		}
		RouteList rl = *(*i)->route_list ();
		if (std::find (rl.begin (), rl.end (), r) != rl.end ()) {
			return *i;
		}
	}
	return shared_ptr<RouteGroup> ();
}

bool
cubase_folder_is_folder (Session& s, RouteGroup const& g)
{
	return record_of (s, g, false) != 0;
}

bool
cubase_folder_collapsed (Session& s, RouteGroup const& g)
{
	XMLNode* n = record_of (s, g, false);
	bool c = false;
	return n && n->get_property ("collapsed", c) && c;
}

void
cubase_folder_set_collapsed (Session& s, RouteGroup& g, bool collapsed)
{
	XMLNode* n = record_of (s, g, true);
	n->set_property ("collapsed", collapsed);
	RouteList rl = *g.route_list ();
	for (RouteList::iterator i = rl.begin (); i != rl.end (); ++i) {
		(*i)->presentation_info ().set_hidden (collapsed);
	}
}

std::vector<string>
cubase_folder_contents (RouteGroup const& g)
{
	std::vector<string> names;
	RouteList rl = *const_cast<RouteGroup&> (g).route_list ();
	for (RouteList::const_iterator i = rl.begin (); i != rl.end (); ++i) {
		names.push_back ((*i)->name ());
	}
	return names;
}

/*
 * Arbase 5.6: Cubase Colorize. See cubase_region_color.h.
 */
#include <cstdio>
#include <string>

#include "pbd/command.h"
#include "pbd/memento_command.h"
#include "pbd/xml++.h"

#include "ardour/region.h"
#include "ardour/session.h"

#include "cubase_region_color.h"

using namespace ARDOUR;

namespace {

/* Cubase 5 style presets; the first is the default. */
const uint32_t presets[] = {
	0x4D8FE0FF, /* blue (default) */
	0xE04D4DFF, /* red */
	0x4DBE4DFF, /* green */
	0xE0B84DFF, /* yellow */
	0xA04DE0FF, /* violet */
	0x4DD0D0FF, /* cyan */
	0xE07A4DFF, /* orange */
	0x8A8A8AFF, /* grey */
	0xF06CA8FF, /* pink */
	0x7AC74FFF, /* lime */
	0x3D6FB0FF, /* dark blue */
	0xB0553DFF, /* brown */
	0x6D4DB0FF, /* dark violet */
	0x2FA58AFF, /* teal */
	0xD9C23DFF, /* olive */
	0x5A5A5AFF, /* dark grey */
};

const int preset_count = sizeof (presets) / sizeof (presets[0]);

int current_index = 0;

} /* anonymous namespace */

int
cubase_color_preset_count ()
{
	return preset_count;
}

uint32_t
cubase_color_preset (int index)
{
	if (index < 0 || index >= preset_count) {
		index = 0;
	}
	return presets[index];
}

int
cubase_current_color_index ()
{
	return current_index;
}

void
cubase_set_current_color_index (int index)
{
	current_index = (index < 0 || index >= preset_count) ? 0 : index;
}

bool
cubase_region_color (std::shared_ptr<Region> r, uint32_t& rgba)
{
	if (!r) {
		return false;
	}
	XMLNode* node = r->extra_xml ("Arbase");
	if (!node) {
		return false;
	}
	XMLProperty const* p = node->property ("color");
	if (!p) {
		return false;
	}
	unsigned int v = 0;
	if (sscanf (p->value ().c_str (), "0x%x", &v) != 1) {
		return false;
	}
	rgba = v;
	return true;
}

namespace {

/* The region's memento (before and after state), plus a change notice after each apply and undo.
 * Restoring the extra XML sends no property change by itself, so the region view would keep the
 * old fill until it redraws. Opacity is the notice that makes RegionView recompute its fill. */
class RegionColorCommand : public PBD::Command
{
public:
	RegionColorCommand (std::shared_ptr<Region> r, XMLNode* before, XMLNode* after)
		: _region (r), _memento (new MementoCommand<Region> (*r, before, after)) {}

	~RegionColorCommand () {
		delete _memento;
	}

	void operator() () {
		(*_memento) ();
		notify ();
	}

	void undo () {
		_memento->undo ();
		notify ();
	}

	XMLNode& get_state () const {
		return _memento->get_state ();
	}

private:
	void notify () {
		_region->PropertyChanged (PBD::PropertyChange (ARDOUR::Properties::opaque));
	}

	std::shared_ptr<Region> _region;
	MementoCommand<Region>* _memento;
};

} /* anonymous namespace */

void
cubase_set_region_color (Session& session, std::shared_ptr<Region> r, uint32_t rgba)
{
	/* The before state is taken before the change, the after state after it. The memento
	 * restores the whole region state, so undo also removes the colour when there was none. */
	/* Stateful::save_extra_xml only replaces the extra XML when the restored state has an Extra
	 * node. Create the node first, so the before state has one and undo removes the colour. */
	r->extra_xml ("Arbase", true);
	XMLNode* before = &r->get_state ();
	char buf[16];
	snprintf (buf, sizeof (buf), "0x%08X", (unsigned int) rgba);
	r->extra_xml ("Arbase", true)->set_property ("color", std::string (buf));
	/* The change is applied here, not by the command, so the views are told now. */
	r->PropertyChanged (PBD::PropertyChange (ARDOUR::Properties::opaque));
	XMLNode* after = &r->get_state ();
	session.add_command (new RegionColorCommand (r, before, after));
}

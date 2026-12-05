/*
 * Arbase 5.10b: the folder as its own row in the editor's track list. See cubase_folder_row.cc.
 * A GUI-only TimeAxisView: it has no route. Its name is the folder's name; its buttons fold the folder and
 * mute or solo its members (the folder's route group, see cubase_folder.h).
 */
#ifndef __gtk2_ardour_cubase_folder_row_h__
#define __gtk2_ardour_cubase_folder_row_h__

#include <memory>

#include "widgets/ardour_button.h"

#include "time_axis_view.h"

namespace ARDOUR {
class RouteGroup;
class Stripable;
}

class CubaseFolderRow : public TimeAxisView
{
public:
	CubaseFolderRow (ARDOUR::Session* s, PublicEditor& ed, ArdourCanvas::Canvas& canvas, std::shared_ptr<ARDOUR::RouteGroup> g);

	std::shared_ptr<ARDOUR::RouteGroup> group () const { return _group; }

	std::string name () const;
	Gdk::Color color () const;
	std::shared_ptr<ARDOUR::Stripable> stripable () const { return std::shared_ptr<ARDOUR::Stripable> (); }
	std::string state_id () const;

	/* the folder's first member, the row's place in the track order (0 when the folder is empty) */
	std::shared_ptr<ARDOUR::Stripable> sort_key () const;

private:
	std::shared_ptr<ARDOUR::RouteGroup> _group;
	ARDOUR::Session* _folder_session; /* kept here: the row is built before the session handle is set */
	ArdourWidgets::ArdourButton _fold_button;
	ArdourWidgets::ArdourButton _mute_button;
	ArdourWidgets::ArdourButton _solo_button;

	void update_buttons ();
	bool fold_release (GdkEventButton*);
	bool mute_release (GdkEventButton*);
	bool solo_release (GdkEventButton*);
};

/* For the track sorter (editor.cc): a folder row sorts with its first member, above it.
 * Returns true when tav is a folder row; key is then the first member (0 when empty). */
bool cubase_folder_row_sort_key (TimeAxisView const* tav, std::shared_ptr<ARDOUR::Stripable>& key);

class Editor;
/* Adds a row for each folder that has none, in the track order, and redisplays (called from editor.cc). */
void cubase_folder_rows_sync (Editor& ed);

#endif /* __gtk2_ardour_cubase_folder_row_h__ */

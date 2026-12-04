/* Renders the Classic Arranger tool icons to PNG for a visual check (task 4.3).
 * Build: g++ -Ilibs/widgets -o render tools/cubase-icon-render.cc libs/widgets/cubase_icons.cc $(pkg-config --cflags --libs cairo)
 * Usage: render <outdir> <size> */
#include <stdio.h>
#include <stdlib.h>
#include <cairo.h>
#include "cubase_icons.h"
int main (int argc, char** argv) {
	if (argc < 3) return 1;
	int size = atoi (argv[2]);
	char path[4096];
	for (int i = 0; i < CubaseIndexCount; ++i) {
		cairo_surface_t* s = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, size, size);
		cairo_t* cr = cairo_create (s);
		cairo_set_source_rgba (cr, 0.2, 0.2, 0.2, 1);
		cairo_paint (cr);
		cubase_icon_draw (cr, i, size, size, 0xf0f0f0ff);
		snprintf (path, sizeof path, "%s/tool-%02d-%dpx.png", argv[1], i, size);
		cairo_surface_write_to_png (s, path);
		cairo_destroy (cr);
		cairo_surface_destroy (s);
	}
	return 0;
}

#include <stdlib.h>
#include "common.h"
#include "render.h"

unsigned char *svg_render_bgrx(const char *path, int size);

xcb_pixmap_t load_icon(const char *icon_path) {
    unsigned char *px = svg_render_bgrx(icon_path, icon_size);
    if (!px) return XCB_NONE;

    xcb_pixmap_t pixmap = xcb_generate_id(connection);
    xcb_create_pixmap(connection, screen->root_depth, pixmap, window, icon_size, icon_size);
    xcb_put_image(connection, XCB_IMAGE_FORMAT_Z_PIXMAP, pixmap, gc, icon_size, icon_size,
                  0, 0, 0, screen->root_depth, (uint32_t)icon_size * icon_size * 4, px);
    free(px);
    return pixmap;
}

void draw(void) {
    for (int i = 0; i < icon_count; i++) {
        DesktopIcon *icon = &icons[i];
        if (i == selected_icon) {
            xcb_rectangle_t r = {icon->x - 5, icon->y - 5, icon_size + 10, icon_size + 10};
            xcb_poly_rectangle(connection, window, gc, 1, &r);
        }
        if (icon->pixmap) {
            xcb_copy_area(connection, icon->pixmap, window, gc, 0, 0,
                          icon->x, icon->y, icon_size, icon_size);
        }
    }
}

int find_icon_at(int x, int y) {
    for (int i = 0; i < icon_count; i++) {
        if (x >= icons[i].x && x < icons[i].x + icon_size &&
            y >= icons[i].y && y < icons[i].y + icon_size) {
            return i;
        }
    }
    return -1;
}

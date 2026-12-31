#ifndef RENDER_H
#define RENDER_H

#include "common.h"

// Серверный pixmap с иконкой, XCB_NONE при ошибке.
xcb_pixmap_t load_icon(const char *icon_path);
void draw(void);
// Индекс иконки под точкой (x, y), либо -1.
int find_icon_at(int x, int y);

#endif

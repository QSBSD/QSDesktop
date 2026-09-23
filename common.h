#ifndef COMMON_H
#define COMMON_H

#include <xcb/xcb.h>

#define MAX_ICONS 50
#define MAX_EXEC_LEN 256

// Растеризованная и один раз сблендированная с чёрным фоном иконка: прямой
// BGRX8 (см. draw_rgba_icon в render.c), готова к XPutImage как есть.
// rgba == NULL, если иконки нет или она не загрузилась.
// is_mmap: rgba указывает на mmap(cache-файл) (кэш-хит) вместо malloc()
// (кэш-мисс, только что срендерили). Освобождать нужно соответствующим
// вызовом (munmap(rgba, size) / free(rgba)), а не всегда free().
typedef struct {
    unsigned char *rgba;
    size_t size;
    int is_mmap;
} IconImage;

typedef struct {
    char exec[MAX_EXEC_LEN];
    char icon_path[MAX_EXEC_LEN];
    char desktop_file[MAX_EXEC_LEN];
    int x, y;
    IconImage image;
    int position;
} DesktopIcon;

// Настраиваемые параметры (дефолты статические, см. config.c; от
// разрешения экрана не зависят)
extern int icon_size;
extern int icon_padding;
extern int icon_spacing;         // icon_size + icon_padding
extern int grid_start_x;
extern int grid_start_y;
extern int row_gap;              // отступ между рядами сетки
extern char icons_dir[512];      // из config.conf ("icons_dir"); директория поиска .svg для относительных Icon=; пусто = "~/Desktop"

extern DesktopIcon icons[MAX_ICONS];
extern int icon_count;
extern int grid_cols;
extern int selected_icon;        // индекс иконки, выбранной для перемещения

extern xcb_connection_t *connection;
extern xcb_window_t window;
extern xcb_screen_t *screen;
extern xcb_gcontext_t gc;
extern int screen_width, screen_height;

#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "common.h"
#include "config.h"

int icon_size = 48;
int icon_padding = 30;
int icon_spacing;
int grid_start_x = 50;
int grid_start_y = 50;
int row_gap = 38;
char icons_dir[512] = "";

DesktopIcon icons[MAX_ICONS];
int icon_count = 0;
int grid_cols = 4;
int selected_icon = -1;

xcb_connection_t *connection;
xcb_window_t window;
xcb_screen_t *screen;
xcb_gcontext_t gc;
int screen_width, screen_height;

static void write_default_config(const char *path) {
    FILE *f = fopen(path, "w");
    if (!f) return;

    fprintf(f,
        "# ~/.config/QSDesktop/config.conf - необязательный файл. Отсутствующие\n"
        "# или закомментированные строки оставляют дефолты из config.c.\n\n"
        "icon_size=%d\n"
        "icon_padding=%d\n"
        "row_gap=%d\n"
        "grid_start_x=%d\n"
        "grid_start_y=%d\n"
        "icons_dir=%s/Desktop\n",
        icon_size, icon_padding, row_gap, grid_start_x, grid_start_y, getenv("HOME"));

    fclose(f);
}

void load_config(void) {
    char base[512];
    char dir[512];
    char path[512];
    const char *home = getenv("HOME");
    snprintf(base, sizeof(base), "%s/.config", home);
    snprintf(dir, sizeof(dir), "%s/QSDesktop", base);
    snprintf(path, sizeof(path), "%s/config.conf", dir);

    struct stat st;
    if (stat(path, &st) != 0) {
        mkdir(base, 0755);
        mkdir(dir, 0755);
        write_default_config(path);
    }

    FILE *f = fopen(path, "r");
    if (f) {
        char line[256];
        while (fgets(line, sizeof(line), f)) {
            line[strcspn(line, "\r\n")] = '\0';
            if (line[0] == '\0' || line[0] == '#') continue;

            char *eq = strchr(line, '=');
            if (!eq) continue;
            *eq = '\0';

            char *key = line;
            char *value = eq + 1;
            key[strcspn(key, " \t")] = '\0';
            while (*value == ' ' || *value == '\t') value++;

            int vlen = strlen(value);
            while (vlen > 0 && (value[vlen-1] == ' ' || value[vlen-1] == '\t')) {
                value[--vlen] = '\0';
            }

            if (strcmp(key, "icon_size") == 0) {
                icon_size = atoi(value);
            } else if (strcmp(key, "icon_padding") == 0) {
                icon_padding = atoi(value);
            } else if (strcmp(key, "row_gap") == 0) {
                row_gap = atoi(value);
            } else if (strcmp(key, "grid_start_x") == 0) {
                grid_start_x = atoi(value);
            } else if (strcmp(key, "grid_start_y") == 0) {
                grid_start_y = atoi(value);
            } else if (strcmp(key, "icons_dir") == 0) {
                strncpy(icons_dir, value, sizeof(icons_dir) - 1);
                icons_dir[sizeof(icons_dir) - 1] = '\0';
            }
        }
        fclose(f);
    }

    icon_spacing = icon_size + icon_padding;
}

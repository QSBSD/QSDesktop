#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <fcntl.h>
#include "common.h"
#include "render.h"

// Растеризация SVG - через nanosvg/nanosvgrast, см. svgrender.c.
int svg_render_to_rgba(const char *icon_path, int icon_size, unsigned char *out);

// djb2 - только чтобы получить короткое имя файла кэша из произвольного пути.
static unsigned long hash_str(const char *s) {
    unsigned long h = 5381;
    int c;
    while ((c = *s++)) h = ((h << 5) + h) + (unsigned long)c;
    return h;
}

static void ensure_cache_dir(const char *dir) {
    char tmp[512];
    snprintf(tmp, sizeof(tmp), "%s", dir);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0700);
            *p = '/';
        }
    }
    mkdir(tmp, 0700);
}

static void cache_path_for(const char *icon_path, char *out, size_t outsz) {
    const char *home = getenv("HOME");
    char dir[480];
    snprintf(dir, sizeof(dir), "%s/.cache/QSDesktop", home ? home : "/tmp");
    ensure_cache_dir(dir);
    snprintf(out, outsz, "%s/%lx_%d.raw", dir, hash_str(icon_path), icon_size);
}

// Кладёт готовые premultiplied-байты иконки в кэш-файл (best effort - если
// запись не удалась, просто отдаём иконку из памяти в этом запуске без кэша).
static void write_cache(const char *cache_file, unsigned char *data, size_t size) {
    char tmp_path[560];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", cache_file);
    int fd = open(tmp_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) return;
    size_t total = 0;
    while (total < size) {
        ssize_t w = write(fd, data + total, size - total);
        if (w <= 0) break;
        total += (size_t)w;
    }
    close(fd);
    if (total == size) {
        rename(tmp_path, cache_file);
    } else {
        unlink(tmp_path);
    }
}

// Кэш-хит: маппим кэш-файл напрямую (MAP_PRIVATE, read-only) вместо
// malloc()+read(). Страницы file-backed - под memory pressure ядро может
// вытеснить их без записи на диск (они и так read-only) и перечитать
// обратно вместо того, чтобы держать их анонимными до конца работы процесса.
static int mmap_cache(const char *cache_file, size_t size, IconImage *out) {
    int fd = open(cache_file, O_RDONLY);
    if (fd < 0) return 1;
    void *map = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (map == MAP_FAILED) return 1;
    out->rgba = (unsigned char *)map;
    out->size = size;
    out->is_mmap = 1;
    return 0;
}

IconImage load_icon(const char *icon_path) {
    IconImage none = {0};
    if (icon_path[0] == '\0') return none;

    struct stat svg_st;
    if (stat(icon_path, &svg_st) != 0) return none;

    char cache_file[512];
    cache_path_for(icon_path, cache_file, sizeof(cache_file));

    size_t expected = (size_t)icon_size * icon_size * 4;

    struct stat cache_st;
    int cache_valid = stat(cache_file, &cache_st) == 0 &&
                      cache_st.st_mtime >= svg_st.st_mtime &&
                      (size_t)cache_st.st_size == expected;

    if (cache_valid) {
        IconImage img;
        if (mmap_cache(cache_file, expected, &img) == 0) {
            return img;
        }
        // Замаппить не удалось (напр. файл пропал между stat и open) -
        // просто рендерим заново ниже.
    }

    unsigned char *rgba = malloc(expected);
    if (!rgba) return none;

    if (svg_render_to_rgba(icon_path, icon_size, rgba) != 0) {
        free(rgba);
        return none;
    }
    write_cache(cache_file, rgba, expected);

    IconImage img = { rgba, expected, 0 };
    return img;
}

// Кладёт уже готовые пиксели иконки в window одним xcb_put_image.
// Предполагает TrueColor-визуал (24/32 бит, R/G/B маски
// 0xff0000/0xff00/0xff, нативный порядок байт совпадает с image_byte_order
// из xcb_setup_t) - стандартный случай для X11 без палитры.
static void draw_rgba_icon(unsigned char *blended, int w, int h, int dst_x, int dst_y) {
    xcb_put_image(connection, XCB_IMAGE_FORMAT_Z_PIXMAP, window, gc,
                 w, h, dst_x, dst_y, 0, screen->root_depth,
                 (uint32_t)w * h * 4, blended);
}

// true, если прямоугольник (x, y, w, h) пересекается с clip (NULL = весь экран).
static int rect_intersects_clip(int x, int y, int w, int h, const xcb_rectangle_t *clip) {
    if (!clip) return 1;
    return x < clip->x + clip->width && x + w > clip->x &&
           y < clip->y + clip->height && y + h > clip->y;
}

void render_to_buffer(const xcb_rectangle_t *clip) {
    uint32_t black = screen->black_pixel;
    xcb_change_gc(connection, gc, XCB_GC_FOREGROUND, &black);
    xcb_rectangle_t bg_rect = {0, 0, (uint16_t)screen_width, (uint16_t)screen_height};
    xcb_poly_fill_rectangle(connection, window, gc, 1, &bg_rect);

    for (int i = 0; i < icon_count; i++) {
        DesktopIcon *icon = &icons[i];

        // Иконка (с учётом рамки подсветки) вне клипа - пропускаем целиком.
        if (!rect_intersects_clip(icon->x - 5, icon->y - 5, icon_size + 10, icon_size + 10, clip)) {
            continue;
        }

        // Подсветка выбранной иконки
        if (i == selected_icon) {
            uint32_t highlight = 0xffcc00;
            xcb_change_gc(connection, gc, XCB_GC_FOREGROUND, &highlight);
            xcb_rectangle_t rect = {
                (int16_t)(icon->x - 5), (int16_t)(icon->y - 5),
                (uint16_t)(icon_size + 10), (uint16_t)(icon_size + 10)
            };
            xcb_poly_rectangle(connection, window, gc, 1, &rect);
        }

        if (icon->image.rgba) {
            draw_rgba_icon(icon->image.rgba, icon_size, icon_size, icon->x, icon->y);
        }
    }
}

int find_icon_at(int x, int y) {
    for (int i = 0; i < icon_count; i++) {
        DesktopIcon *icon = &icons[i];
        if (x >= icon->x && x <= icon->x + icon_size &&
            y >= icon->y && y <= icon->y + icon_size) {
            return i;
        }
    }
    return -1;
}

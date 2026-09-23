// Растеризация SVG через nanosvg/nanosvgrast (однозаголовочные библиотеки,
// см. nanosvg.h и nanosvgrast.h). Линкуется прямо в QSDesktop - без dlopen,
// без embedding в отдельную .so и без memfd-плагина, которые использовались
// для кастомного рендерера раньше.
//
// Экспортируемая функция: svg_render_to_rgba(icon_path, icon_size, out) -
// та же сигнатура, что была у обёртки над кастомным парсером, поэтому
// вызывающий код (render.c) меняется минимально.

#define NANOSVG_IMPLEMENTATION
#include "nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "nanosvgrast.h"

#include <stdlib.h>

int svg_render_to_rgba(const char *icon_path, int icon_size, unsigned char *out) {
    if (icon_size <= 0) return 1;

    NSVGimage *image = nsvgParseFromFile(icon_path, "px", 96.0f);
    if (!image) return 1;
    if (image->width <= 0 || image->height <= 0) {
        nsvgDelete(image);
        return 1;
    }

    NSVGrasterizer *rast = nsvgCreateRasterizer();
    if (!rast) {
        nsvgDelete(image);
        return 1;
    }

    float scale = icon_size / (image->width > image->height ? image->width : image->height);
    float tx = (icon_size / scale - image->width) / 2.0f;
    float ty = (icon_size / scale - image->height) / 2.0f;

    unsigned char *raw = malloc((size_t)icon_size * icon_size * 4);
    if (!raw) {
        nsvgDeleteRasterizer(rast);
        nsvgDelete(image);
        return 1;
    }

    // nsvgRasterize отдаёт прямой (не премультиплицированный) RGBA.
    nsvgRasterize(rast, image, tx, ty, scale, raw, icon_size, icon_size, icon_size * 4);

    nsvgDeleteRasterizer(rast);
    nsvgDelete(image);

    // Премультиплицируем альфой и блендим с чёрным фоном - см.
    // draw_rgba_icon в render.c, который ожидает уже готовые BGRX8-байты.
    for (int i = 0; i < icon_size * icon_size; i++) {
        unsigned char *s = raw + (size_t)i * 4;
        unsigned char *d = out + (size_t)i * 4;
        unsigned char a = s[3];
        d[0] = (unsigned char)((s[2] * a) / 255); // B
        d[1] = (unsigned char)((s[1] * a) / 255); // G
        d[2] = (unsigned char)((s[0] * a) / 255); // R
        d[3] = 0;
    }
    free(raw);
    return 0;
}

#define NANOSVG_IMPLEMENTATION
#include "nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "nanosvgrast.h"

#include <stdlib.h>

// SVG -> BGRX8 size x size на чёрном фоне. NULL при ошибке, освобождает вызывающий.
unsigned char *svg_render_bgrx(const char *path, int size) {
    if (size <= 0) return NULL;

    NSVGimage *image = nsvgParseFromFile(path, "px", 96.0f);
    NSVGrasterizer *rast = nsvgCreateRasterizer();
    unsigned char *px = malloc((size_t)size * size * 4);

    if (image && rast && px && image->width > 0 && image->height > 0) {
        float scale = size / (image->width > image->height ? image->width : image->height);
        nsvgRasterize(rast, image,
                      (size - image->width * scale) / 2, (size - image->height * scale) / 2,
                      scale, px, size, size, size * 4);
        for (unsigned char *p = px, *end = px + (size_t)size * size * 4; p < end; p += 4) {
            unsigned char r = p[0], g = p[1], b = p[2], a = p[3];
            p[0] = b * a / 255;
            p[1] = g * a / 255;
            p[2] = r * a / 255;
            p[3] = 0;
        }
    } else {
        free(px);
        px = NULL;
    }
    nsvgDeleteRasterizer(rast);
    nsvgDelete(image);
    return px;
}

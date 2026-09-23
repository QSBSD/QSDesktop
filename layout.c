#include "common.h"
#include "layout.h"

void calculate_position(int position, int *x, int *y) {
    int index = position - 1;
    int col = index % grid_cols;
    int row = index / grid_cols;

    *x = grid_start_x + col * icon_spacing;
    *y = grid_start_y + row * (icon_size + row_gap);
}

int find_free_position(void) {
    int used[MAX_ICONS] = {0};

    for (int i = 0; i < icon_count; i++) {
        if (icons[i].position > 0 && icons[i].position <= MAX_ICONS) {
            used[icons[i].position - 1] = 1;
        }
    }

    for (int i = 0; i < MAX_ICONS; i++) {
        if (!used[i]) {
            return i + 1;
        }
    }

    return icon_count + 1;
}

int get_position_from_coords(int x, int y) {
    int col = (x - grid_start_x + icon_spacing / 2) / icon_spacing;
    int row = (y - grid_start_y + (icon_size + row_gap) / 2) / (icon_size + row_gap);

    if (col < 0) col = 0;
    if (row < 0) row = 0;
    if (col >= grid_cols) col = grid_cols - 1;

    return row * grid_cols + col + 1;
}

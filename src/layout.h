#ifndef LAYOUT_H
#define LAYOUT_H

// Переводит логическую позицию иконки (1, 2, 3...) в пиксельные координаты.
void calculate_position(int position, int *x, int *y);

// Обратное преобразование: пиксельные координаты клика -> логическая позиция.
int get_position_from_coords(int x, int y);

// Первая свободная (не занятая другой иконкой) логическая позиция.
int find_free_position(void);

#endif

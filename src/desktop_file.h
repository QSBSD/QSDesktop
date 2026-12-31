#ifndef DESKTOP_FILE_H
#define DESKTOP_FILE_H

#include "common.h"

// Парсит один .desktop файл в структуру DesktopIcon. Возвращает 1 при успехе
// (найден непустой Exec=), иначе 0.
int parse_desktop_file(const char *filepath, DesktopIcon *icon);

// Перезаписывает (или добавляет) строку Position=N в .desktop файле.
void update_desktop_file_position(const char *filepath, int new_position);

// Сканирует ~/Desktop на .desktop файлы, заполняет глобальный массив icons[].
void load_icons_from_desktop(void);

#endif

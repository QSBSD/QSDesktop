#ifndef CONFIG_H
#define CONFIG_H

// Читает ~/.config/QSDesktop/config.conf (формат key=value, строки с #
// игнорируются). Если файла или директории нет - создаёт их и заполняет
// файл дефолтными значениями. Поддерживаемые ключи: icon_size,
// icon_padding, row_gap, grid_start_x, grid_start_y, icons_dir.
// Отсутствующие ключи оставляют дефолты из config.c.
void load_config(void);

#endif

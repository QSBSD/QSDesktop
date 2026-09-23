#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include "common.h"
#include "desktop_file.h"
#include "layout.h"
#include "render.h"

// Обрабатывает поле Exec= по Desktop Entry Specification:
// "%%" -> буквальный "%", коды подстановки (%f %F %u %U %i %c %k %v %d %D %n %N)
// вырезаются целиком (аргументы файлов не поддерживаются), остальной текст
// команды сохраняется (раньше строка просто обрубалась по первому '%').
static void strip_exec_field_codes(char *exec) {
    char *src = exec, *dst = exec;
    while (*src) {
        if (src[0] == '%' && src[1] == '%') {
            *dst++ = '%';
            src += 2;
        } else if (src[0] == '%' && src[1] != '\0') {
            src += 2; // код подстановки - вырезаем оба символа
        } else {
            *dst++ = *src++;
        }
    }
    *dst = '\0';
}

int parse_desktop_file(const char *filepath, DesktopIcon *icon) {
    FILE *file = fopen(filepath, "r");
    if (!file) return 0;

    char line[1024];
    int in_desktop_entry = 0;
    icon->position = -1;
    strncpy(icon->desktop_file, filepath, MAX_EXEC_LEN - 1);
    icon->desktop_file[MAX_EXEC_LEN - 1] = '\0';

    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\r\n")] = 0;

        if (strcmp(line, "[Desktop Entry]") == 0) {
            in_desktop_entry = 1;
            continue;
        }

        if (line[0] == '[') {
            in_desktop_entry = 0;
            continue;
        }

        if (!in_desktop_entry) continue;

        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';

        char *key = line;
        // Пробелы вокруг '=' игнорируются по Desktop Entry Specification.
        int klen = strlen(key);
        while (klen > 0 && (key[klen-1] == ' ' || key[klen-1] == '\t')) {
            key[--klen] = '\0';
        }
        char *value = eq + 1;
        while (*value == ' ' || *value == '\t') value++;

        if (strcmp(key, "Exec") == 0) {
            snprintf(icon->exec, MAX_EXEC_LEN, "%s", value);
            strip_exec_field_codes(icon->exec);
            int len = strlen(icon->exec);
            while (len > 0 && icon->exec[len-1] == ' ') {
                icon->exec[--len] = '\0';
            }
        } else if (strcmp(key, "Icon") == 0) {
            snprintf(icon->icon_path, MAX_EXEC_LEN, "%s", value);
        } else if (strcmp(key, "Position") == 0) {
            icon->position = atoi(value);
        }
    }

    fclose(file);
    return (strlen(icon->exec) > 0);
}

void update_desktop_file_position(const char *filepath, int new_position) {
    FILE *file = fopen(filepath, "r");
    if (!file) return;

    char temp_path[MAX_EXEC_LEN + 4];
    snprintf(temp_path, sizeof(temp_path), "%s.tmp", filepath);
    FILE *temp = fopen(temp_path, "w");
    if (!temp) {
        fclose(file);
        return;
    }

    char line[1024];
    int in_desktop_entry = 0;
    int position_written = 0;

    while (fgets(line, sizeof(line), file)) {
        int is_section_header = (line[0] == '[');

        // При выходе из [Desktop Entry] (или в конце файла) дописываем
        // Position=, если внутри секции его ещё не было.
        if (in_desktop_entry && is_section_header && !position_written) {
            fprintf(temp, "Position=%d\n", new_position);
            position_written = 1;
        }

        if (is_section_header) {
            char trimmed[1024];
            snprintf(trimmed, sizeof(trimmed), "%s", line);
            trimmed[strcspn(trimmed, "\r\n")] = '\0';
            in_desktop_entry = (strcmp(trimmed, "[Desktop Entry]") == 0);
        }

        if (in_desktop_entry && strncmp(line, "Position=", 9) == 0) {
            fprintf(temp, "Position=%d\n", new_position);
            position_written = 1;
        } else {
            fputs(line, temp);
        }
    }

    if (in_desktop_entry && !position_written) {
        fprintf(temp, "Position=%d\n", new_position);
    }

    fclose(file);
    fclose(temp);

    rename(temp_path, filepath);
}

void load_icons_from_desktop(void) {
    char desktop_path[512];
    snprintf(desktop_path, sizeof(desktop_path), "%s/Desktop", getenv("HOME"));

    // Директория для поиска .svg-иконок: icons_dir из конфига, иначе ~/Desktop.
    const char *img_dir = icons_dir[0] != '\0' ? icons_dir : desktop_path;

    DIR *dir = opendir(desktop_path);
    if (!dir) return;

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL && icon_count < MAX_ICONS) {
        if (!strstr(entry->d_name, ".desktop")) continue;

        char filepath[1024];
        snprintf(filepath, sizeof(filepath), "%s/%s", desktop_path, entry->d_name);

        DesktopIcon icon = {0};
        if (parse_desktop_file(filepath, &icon)) {
            // Если расширения нет - дописываем .svg (freedesktop-стиль Icon=имя).
            int ilen = strlen(icon.icon_path);
            if (ilen > 0 && !(ilen > 4 && strcmp(icon.icon_path + ilen - 4, ".svg") == 0)) {
                char with_ext[MAX_EXEC_LEN];
                int n = snprintf(with_ext, sizeof(with_ext), "%s.svg", icon.icon_path);
                if (n > 0 && (size_t)n < sizeof(with_ext)) {
                    memcpy(icon.icon_path, with_ext, sizeof(with_ext));
                }
            }

            // Если путь неабсолютный - ищем файл в img_dir.
            if (icon.icon_path[0] != '\0' && icon.icon_path[0] != '/') {
                char resolved[MAX_EXEC_LEN];
                int n = snprintf(resolved, sizeof(resolved), "%s/%s", img_dir, icon.icon_path);
                if (n > 0 && (size_t)n < sizeof(resolved)) {
                    memcpy(icon.icon_path, resolved, sizeof(resolved));
                } else {
                    icon.icon_path[0] = '\0';
                }
            }

            // Загружаем только .svg — остальные пути игнорируем.
            const char *icon_path = "";
            int plen = strlen(icon.icon_path);
            if (plen > 4 && strcmp(icon.icon_path + plen - 4, ".svg") == 0 &&
                access(icon.icon_path, F_OK) == 0) {
                icon_path = icon.icon_path;
            }

            icon.image = load_icon(icon_path);

            if (icon.position <= 0) {
                icon.position = find_free_position();
            }

            calculate_position(icon.position, &icon.x, &icon.y);

            icons[icon_count++] = icon;
        }
    }

    closedir(dir);
}

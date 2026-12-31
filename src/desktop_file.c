#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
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

    struct stat st;
    if (fstat(fileno(file), &st) == 0) fchmod(fileno(temp), st.st_mode);

    char line[1024];
    int in_desktop_entry = 0;
    int position_written = 0;
    int ends_with_newline = 1;

    while (fgets(line, sizeof(line), file)) {
        ends_with_newline = strchr(line, '\n') != NULL;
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
        fprintf(temp, "%sPosition=%d\n", ends_with_newline ? "" : "\n", new_position);
    }

    fclose(file);
    fclose(temp);

    rename(temp_path, filepath);
}

static int is_desktop_file(const struct dirent *e) {
    size_t n = strlen(e->d_name);
    return n > 8 && strcmp(e->d_name + n - 8, ".desktop") == 0;
}

// Следующий аргумент командной строки (кавычки снимаются), NULL в конце.
static char *next_arg(char **cmd) {
    char *p = *cmd;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '\0') return NULL;

    char *arg = p, *dst = p;
    char quote = 0;
    for (; *p != '\0'; p++) {
        if (quote != 0 && *p == quote) quote = 0;
        else if (quote == 0 && (*p == '"' || *p == '\'')) quote = *p;
        else if (quote == 0 && (*p == ' ' || *p == '\t')) break;
        else *dst++ = *p;
    }
    if (*p != '\0') p++;
    *dst = '\0';
    *cmd = p;
    return arg;
}

// Имя иконки для .desktop без Icon=: имя программы из Exec= без пути.
// env, опции и VAR=значение пропускаются; для flatpak и snap берётся имя приложения.
static void icon_name_from_exec(const char *exec, char *out, size_t size) {
    char buf[MAX_EXEC_LEN];
    snprintf(buf, sizeof(buf), "%s", exec);

    char *cmd = buf, *arg;
    int wrapper = 0;
    while ((arg = next_arg(&cmd)) != NULL) {
        if (arg[0] == '-' || strchr(arg, '=') != NULL) continue;

        const char *slash = strrchr(arg, '/');
        const char *name = slash ? slash + 1 : arg;
        if (strcmp(name, "env") == 0) continue;
        if (strcmp(name, "flatpak") == 0 || strcmp(name, "snap") == 0) {
            wrapper = 1;
            continue;
        }
        if (wrapper && strcmp(name, "run") == 0) continue;

        snprintf(out, size, "%s", name);
        return;
    }
}

// Icon=имя или путь -> путь к .svg; относительный путь ищется в dir.
static void resolve_icon(char *out, size_t size, const char *name, const char *dir) {
    size_t n = strlen(name);
    const char *ext = n > 4 && strcmp(name + n - 4, ".svg") == 0 ? "" : ".svg";
    if (name[0] == '/') snprintf(out, size, "%s%s", name, ext);
    else snprintf(out, size, "%s/%s%s", dir, name, ext);
}

void load_icons_from_desktop(void) {
    char desktop_path[512];
    snprintf(desktop_path, sizeof(desktop_path), "%s/Desktop", getenv("HOME"));
    const char *img_dir = icons_dir[0] != '\0' ? icons_dir : desktop_path;

    struct dirent **list;
    int n = scandir(desktop_path, &list, is_desktop_file, alphasort);
    if (n < 0) return;

    for (int i = 0; i < n; i++) {
        char filepath[1024];
        snprintf(filepath, sizeof(filepath), "%s/%s", desktop_path, list[i]->d_name);
        free(list[i]);

        DesktopIcon icon = {0};
        if (icon_count < MAX_ICONS && parse_desktop_file(filepath, &icon)) {
            if (icon.icon_path[0] == '\0') {
                icon_name_from_exec(icon.exec, icon.icon_path, sizeof(icon.icon_path));
            }
            if (icon.icon_path[0] != '\0') {
                char svg[2048];
                resolve_icon(svg, sizeof(svg), icon.icon_path, img_dir);
                icon.pixmap = load_icon(svg);
            }
            icons[icon_count++] = icon;
        }
    }
    free(list);

    // Свободные ячейки раздаются после того, как известны все явные Position=.
    for (int i = 0; i < icon_count; i++) {
        if (icons[i].position <= 0) icons[i].position = find_free_position();
        calculate_position(icons[i].position, &icons[i].x, &icons[i].y);
    }
}

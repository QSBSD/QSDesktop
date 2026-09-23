#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <xcb/xcb.h>
#include "common.h"
#include "config.h"
#include "layout.h"
#include "desktop_file.h"
#include "render.h"

// Запускает Exec= иконки в отдельном процессе.
static void launch_app(DesktopIcon *icon) {
    pid_t pid = fork();

    if (pid == 0) {
        setsid();
        close(xcb_get_file_descriptor(connection));

        int devnull = open("/dev/null", O_WRONLY);
        if (devnull != -1) {
            dup2(devnull, STDOUT_FILENO);
            dup2(devnull, STDERR_FILENO);
            close(devnull);
        }

        execlp("sh", "sh", "-c", icon->exec, NULL);

        _exit(1);
    }
}

// Снимает клип (полный экран) и перерисовывает всё окно целиком. Используется
// после клика, т.к. клик может менять произвольную пару иконок (снять
// выделение с одной, поставить на другую, сдвинуть третью) - считать
// bounding box дешевле не выйдет, поэтому просто просим весь экран.
static void redraw_all(void) {
    xcb_rectangle_t clip = {0, 0, (uint16_t)screen_width, (uint16_t)screen_height};
    xcb_set_clip_rectangles(connection, XCB_CLIP_ORDERING_UNSORTED,
                           gc, 0, 0, 1, &clip);
    render_to_buffer(&clip);
    xcb_flush(connection);
}

void handle_click(int x, int y, int button) {
    if (button == 1) { // Левая кнопка - запуск
        int idx = find_icon_at(x, y);
        if (idx >= 0) {
            launch_app(&icons[idx]);
        }
    } else if (button == 3) { // Правая кнопка - перемещение
        int idx = find_icon_at(x, y);

        if (idx >= 0) {
            // Клик по иконке - выбираем её
            selected_icon = idx;
            redraw_all();
        } else if (selected_icon >= 0) {
            // Клик по пустому месту - перемещаем выбранную иконку
            int new_position = get_position_from_coords(x, y);

            // Обновляем позицию
            icons[selected_icon].position = new_position;
            calculate_position(new_position, &icons[selected_icon].x, &icons[selected_icon].y);

            // Сохраняем в файл
            update_desktop_file_position(icons[selected_icon].desktop_file, new_position);

            // Снимаем выделение и перерисовываем
            selected_icon = -1;
            redraw_all();
        }
    }
}

// Интернирует атом по имени (блокирующе, синхронный round-trip - вызывается
// только дважды при старте, не в горячем пути).
static xcb_atom_t intern_atom(const char *name) {
    xcb_intern_atom_cookie_t cookie = xcb_intern_atom(connection, 0, strlen(name), name);
    xcb_intern_atom_reply_t *reply = xcb_intern_atom_reply(connection, cookie, NULL);
    if (!reply) return XCB_ATOM_NONE;
    xcb_atom_t atom = reply->atom;
    free(reply);
    return atom;
}

int main(void) {
    close(STDIN_FILENO);

    // Иначе завершившиеся launch_app()-процессы остаются зомби (никто их не wait()-ит).
    signal(SIGCHLD, SIG_IGN);

    int screen_num;
    connection = xcb_connect(NULL, &screen_num);
    if (xcb_connection_has_error(connection)) return 1;

    xcb_screen_iterator_t iter = xcb_setup_roots_iterator(xcb_get_setup(connection));
    for (int i = 0; i < screen_num; i++) xcb_screen_next(&iter);
    screen = iter.data;

    screen_width = screen->width_in_pixels;
    screen_height = screen->height_in_pixels;

    load_config();

    grid_cols = (screen_width - grid_start_x * 2) / icon_spacing;
    if (grid_cols < 1) grid_cols = 1;

    window = xcb_generate_id(connection);
    uint32_t value_mask = XCB_CW_BACK_PIXEL | XCB_CW_OVERRIDE_REDIRECT | XCB_CW_EVENT_MASK;
    uint32_t values[3] = {
        screen->black_pixel,
        1, // override_redirect
        XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_BUTTON_PRESS
    };
    xcb_create_window(connection, XCB_COPY_FROM_PARENT, window, screen->root,
                     0, 0, screen_width, screen_height, 0,
                     XCB_WINDOW_CLASS_INPUT_OUTPUT, screen->root_visual,
                     value_mask, values);

    xcb_atom_t window_type = intern_atom("_NET_WM_WINDOW_TYPE");
    xcb_atom_t desktop_type = intern_atom("_NET_WM_WINDOW_TYPE_DESKTOP");
    xcb_change_property(connection, XCB_PROP_MODE_REPLACE, window, window_type,
                       XCB_ATOM_ATOM, 32, 1, &desktop_type);

    gc = xcb_generate_id(connection);
    xcb_create_gc(connection, gc, window, 0, NULL);

    load_icons_from_desktop();
    render_to_buffer(NULL);

    xcb_map_window(connection, window);
    uint32_t stack_mode = XCB_STACK_MODE_BELOW;
    xcb_configure_window(connection, window, XCB_CONFIG_WINDOW_STACK_MODE, &stack_mode);
    xcb_flush(connection);

    xcb_generic_event_t *event;
    while ((event = xcb_wait_for_event(connection))) {
        uint8_t type = event->response_type & ~0x80;

        if (type == XCB_EXPOSE) {
            xcb_expose_event_t *ev = (xcb_expose_event_t *)event;
            xcb_rectangle_t clip = {(int16_t)ev->x, (int16_t)ev->y, ev->width, ev->height};
            xcb_set_clip_rectangles(connection, XCB_CLIP_ORDERING_UNSORTED,
                                   gc, 0, 0, 1, &clip);
            render_to_buffer(&clip);
            if (ev->count == 0) xcb_flush(connection);
        } else if (type == XCB_BUTTON_PRESS) {
            xcb_button_press_event_t *ev = (xcb_button_press_event_t *)event;
            handle_click(ev->event_x, ev->event_y, ev->detail);
        }

        free(event);
    }

    return 0;
}

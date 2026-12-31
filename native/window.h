// Included by Blood's Wayland backend only. This app has one top-level.
// The compositor needs the button serial, not the earlier pointer-enter serial.
static LinuxShell *nb_window;
static bool nb_server_frame, nb_maximized;
static uint32_t nb_last_press;
static double nb_last_x, nb_last_y;

int nb_titlebar(void) {
    return nb_window && nb_window->xdg_top && !nb_server_frame && !nb_window->acked_full;
}

void nb_window_action(int action) {
    if (!nb_titlebar()) return;
    struct xdg_toplevel *top = nb_window->xdg_top;
    if (action == 1) xdg_toplevel_set_minimized(top);
    if (action == 2) {
        if (nb_maximized) xdg_toplevel_unset_maximized(top);
        else xdg_toplevel_set_maximized(top);
    }
}

static bool nb_decoration_press(LinuxShell *s, uint32_t serial, uint32_t time, uint32_t button) {
    if (!nb_titlebar() || s != nb_window || !s->wl_seat || !s->ptr_inside) return false;
    double x = s->ptr_x, y = s->ptr_y;
    if (button == 0x110u && !nb_maximized) {
        uint32_t edge = y < 4 ? XDG_TOPLEVEL_RESIZE_EDGE_TOP : y >= s->h_pt - 4.0 ? XDG_TOPLEVEL_RESIZE_EDGE_BOTTOM : 0;
        if (x < 4) edge |= XDG_TOPLEVEL_RESIZE_EDGE_LEFT;
        if (x >= s->w_pt - 4.0) edge |= XDG_TOPLEVEL_RESIZE_EDGE_RIGHT;
        if (edge) {
            xdg_toplevel_resize(s->xdg_top, s->wl_seat, serial, edge);
            return true;
        }
    }
    // Matches the fixed 40pt title bar and its three 32pt buttons in window.blood.
    if (y >= 40 || x >= s->w_pt - 120.0) return false;
    if (button == 0x111u) {
        xdg_toplevel_show_window_menu(s->xdg_top, s->wl_seat, serial, x * ui_scale_of(s), y * ui_scale_of(s));
        return true;
    }
    if (button != 0x110u) return false;
    if (nb_last_press && time - nb_last_press < 350 && fabs(x - nb_last_x) < 6 && fabs(y - nb_last_y) < 6) {
        nb_last_press = 0;
        nb_window_action(2);
    } else {
        nb_last_press = time;
        nb_last_x = x;
        nb_last_y = y;
        xdg_toplevel_move(s->xdg_top, s->wl_seat, serial);
    }
    return true;
}

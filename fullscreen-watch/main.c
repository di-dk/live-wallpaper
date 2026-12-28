/* wallpaper-fullscreen-watch: prints one line per change,
 * "<fullscreen focused> <fullscreen any> <focus> <app_id>":
 * the first is 1 while a fullscreen window has the focus, the second while any window that is
 * not minimized is fullscreen, the third while any window has the focus; app_id names the
 * focused window ("-" for none). For compositors with zcosmic_toplevel_info_v1 (COSMIC).
 * --list prints every window once (F fullscreen, A focused, M minimized) and exits.
 * Exit status 2: the compositor lacks the protocols. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wayland-client.h>
#include "ext-foreign-toplevel-list-v1.h"
#include "cosmic-toplevel-info-unstable-v1.h"

struct toplevel {
    struct toplevel *next;
    struct ext_foreign_toplevel_handle_v1 *handle;
    struct zcosmic_toplevel_handle_v1 *cosmic;
    int fullscreen, activated, minimized;
    char app_id[96];
};

static struct ext_foreign_toplevel_list_v1 *list;
static struct zcosmic_toplevel_info_v1 *info;
static struct toplevel *toplevels;
static char last[128];

static void report(void) {
    int fullscreen = 0, fullscreen_any = 0;
    const char *focused = NULL;
    char line[128];
    for (struct toplevel *t = toplevels; t; t = t->next) {
        if (t->minimized)
            continue;
        if (t->fullscreen)
            fullscreen_any = 1;
        if (t->fullscreen && t->activated)
            fullscreen = 1;
        if (t->activated)
            focused = t->app_id[0] ? t->app_id : "?";
    }
    snprintf(line, sizeof line, "%d %d %d %s", fullscreen, fullscreen_any, focused != NULL,
             focused ? focused : "-");
    if (strcmp(line, last)) {
        strcpy(last, line);
        puts(line);
        fflush(stdout);
    }
}

/* zcosmic_toplevel_handle_v1 */
static void c_noop(void *d, struct zcosmic_toplevel_handle_v1 *h) { (void)d; (void)h; }
static void c_str(void *d, struct zcosmic_toplevel_handle_v1 *h, const char *s) { (void)d; (void)h; (void)s; }
static void c_output(void *d, struct zcosmic_toplevel_handle_v1 *h, struct wl_output *o) { (void)d; (void)h; (void)o; }
static void c_obj(void *d, struct zcosmic_toplevel_handle_v1 *h, void *o) { (void)d; (void)h; (void)o; }
static void c_geometry(void *d, struct zcosmic_toplevel_handle_v1 *h, struct wl_output *o,
                       int32_t x, int32_t y, int32_t w, int32_t hh) {
    (void)d; (void)h; (void)o; (void)x; (void)y; (void)w; (void)hh;
}
static void c_state(void *data, struct zcosmic_toplevel_handle_v1 *h, struct wl_array *states) {
    struct toplevel *t = data;
    uint32_t *s;
    (void)h;
    t->fullscreen = t->activated = t->minimized = 0;
    wl_array_for_each(s, states) {
        if (*s == ZCOSMIC_TOPLEVEL_HANDLE_V1_STATE_FULLSCREEN) t->fullscreen = 1;
        else if (*s == ZCOSMIC_TOPLEVEL_HANDLE_V1_STATE_ACTIVATED) t->activated = 1;
        else if (*s == ZCOSMIC_TOPLEVEL_HANDLE_V1_STATE_MINIMIZED) t->minimized = 1;
    }
}
static const struct zcosmic_toplevel_handle_v1_listener cosmic_listener = {
    .closed = c_noop, .done = c_noop, .title = c_str, .app_id = c_str,
    .output_enter = c_output, .output_leave = c_output,
    .workspace_enter = (void *)c_obj, .workspace_leave = (void *)c_obj,
    .state = c_state, .geometry = c_geometry,
    .ext_workspace_enter = (void *)c_obj, .ext_workspace_leave = (void *)c_obj,
};

/* ext_foreign_toplevel_handle_v1 */
static void e_str(void *d, struct ext_foreign_toplevel_handle_v1 *h, const char *s) { (void)d; (void)h; (void)s; }
static void e_app_id(void *data, struct ext_foreign_toplevel_handle_v1 *h, const char *s) {
    struct toplevel *t = data;
    (void)h;
    snprintf(t->app_id, sizeof t->app_id, "%s", s ? s : "");
}
static void e_done(void *d, struct ext_foreign_toplevel_handle_v1 *h) { (void)d; (void)h; }
static void e_closed(void *data, struct ext_foreign_toplevel_handle_v1 *h) {
    struct toplevel *t = data, **p;
    for (p = &toplevels; *p; p = &(*p)->next)
        if (*p == t) { *p = t->next; break; }
    if (t->cosmic) zcosmic_toplevel_handle_v1_destroy(t->cosmic);
    ext_foreign_toplevel_handle_v1_destroy(h);
    free(t);
}
static const struct ext_foreign_toplevel_handle_v1_listener ext_listener = {
    .closed = e_closed, .done = e_done, .title = e_str, .app_id = e_app_id, .identifier = e_str,
};

/* ext_foreign_toplevel_list_v1 */
static void l_toplevel(void *d, struct ext_foreign_toplevel_list_v1 *l, struct ext_foreign_toplevel_handle_v1 *h) {
    struct toplevel *t = calloc(1, sizeof *t);
    (void)d; (void)l;
    if (!t) exit(1);
    t->handle = h;
    t->next = toplevels;
    toplevels = t;
    ext_foreign_toplevel_handle_v1_add_listener(h, &ext_listener, t);
    t->cosmic = zcosmic_toplevel_info_v1_get_cosmic_toplevel(info, h);
    zcosmic_toplevel_handle_v1_add_listener(t->cosmic, &cosmic_listener, t);
}
static void l_finished(void *d, struct ext_foreign_toplevel_list_v1 *l) { (void)d; (void)l; exit(0); }
static const struct ext_foreign_toplevel_list_v1_listener list_listener = {
    .toplevel = l_toplevel, .finished = l_finished,
};

/* zcosmic_toplevel_info_v1: the deprecated events are never sent at version 2 */
static void i_toplevel(void *d, struct zcosmic_toplevel_info_v1 *i, struct zcosmic_toplevel_handle_v1 *h) { (void)d; (void)i; (void)h; }
static void i_noop(void *d, struct zcosmic_toplevel_info_v1 *i) { (void)d; (void)i; }
static const struct zcosmic_toplevel_info_v1_listener info_listener = {
    .toplevel = i_toplevel, .finished = i_noop, .done = i_noop,
};

static void global(void *d, struct wl_registry *r, uint32_t name, const char *iface, uint32_t version) {
    (void)d;
    if (!strcmp(iface, ext_foreign_toplevel_list_v1_interface.name))
        list = wl_registry_bind(r, name, &ext_foreign_toplevel_list_v1_interface, 1);
    else if (!strcmp(iface, zcosmic_toplevel_info_v1_interface.name) && version >= 2)
        info = wl_registry_bind(r, name, &zcosmic_toplevel_info_v1_interface, 2);
}
static void global_remove(void *d, struct wl_registry *r, uint32_t name) { (void)d; (void)r; (void)name; }
static const struct wl_registry_listener registry_listener = { global, global_remove };

int main(int argc, char **argv) {
    struct wl_display *dpy = wl_display_connect(NULL);
    if (!dpy) { fprintf(stderr, "no Wayland display\n"); return 1; }
    struct wl_registry *reg = wl_display_get_registry(dpy);
    wl_registry_add_listener(reg, &registry_listener, NULL);
    wl_display_roundtrip(dpy);
    if (!list || !info) { fprintf(stderr, "compositor lacks ext_foreign_toplevel_list_v1 / zcosmic_toplevel_info_v1 (v2)\n"); return 2; }
    zcosmic_toplevel_info_v1_add_listener(info, &info_listener, NULL);
    ext_foreign_toplevel_list_v1_add_listener(list, &list_listener, NULL);
    wl_display_roundtrip(dpy);
    wl_display_roundtrip(dpy);
    if (argc > 1 && !strcmp(argv[1], "--list")) {   /* one line per window, then exit */
        usleep(200000);                              /* COSMIC sends the states a moment later */
        wl_display_roundtrip(dpy);
        for (struct toplevel *t = toplevels; t; t = t->next)
            printf("%s%s%s %s\n", t->fullscreen ? "F" : "-", t->activated ? "A" : "-",
                   t->minimized ? "M" : "-", t->app_id);
        return 0;
    }
    report();
    while (wl_display_dispatch(dpy) != -1)
        report();
    return 1;
}

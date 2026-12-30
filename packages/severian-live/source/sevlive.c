/* sevlive — a living background made of characters.
 *
 *   sevlive SCENE BG TEXT BRIGHT MUTED MUTED2 ACCENT ACCENT_BRIGHT GOLD
 *   sevlive off
 *
 * SCENE is sev or galaxy, colours are RRGGBB. Sway starts it with the values
 * from sevconf; set look.live there instead of running this by hand.
 *
 * It moves only while a workspace is empty. As soon as a window opens it
 * comes to rest and then does nothing at all: no timer, no redraw. The same
 * happens after a few minutes without the pointer. The surface is transparent,
 * so whatever swaybg shows stays visible behind it.
 *
 * Where the pointer is he learns from Sway 1.11 or later without taking it:
 * the protocol for recording the screen reports the position, and we never
 * ask it for a picture. Taking the pointer has a price: Sway then sees us and
 * not the empty workspace, so a click does not focus it and a window cannot be
 * dropped there. We do it for the clicks on Sev while every visible workspace
 * is empty and there is nothing to drag, and while a recording keeps Sway from
 * reporting the position. Clicks are passed on.
 *
 * What Sev knows he knows from Sway: which screen somebody works on, and that
 * a window came or went. How the system is doing he asks "sev mood" for.
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>
#include <wayland-cursor.h>
#include "layer-shell.h"
#include "capture-source.h"
#include "copy-capture.h"
#include "scenes.h"

#define TICK 40              /* ms between pictures: 25 a second */
#define SLOWEST 100          /* and on a slow machine never fewer than 10 */
#define NAP_SEV 180          /* seconds without the pointer until it rests */
#define NAP_GALAXY 600
#define ASK 300              /* seconds between two looks at how the system is doing */
#define TILE 64              /* what moved is reported in squares of this size */

/* The protocols mention popups and single windows. We use neither, and with
   these the build needs no wayland-protocols. */
const struct wl_interface xdg_popup_interface = { "xdg_popup", 1, 0, NULL, 0, NULL };
const struct wl_interface ext_foreign_toplevel_handle_v1_interface = { "ext_foreign_toplevel_handle_v1", 1, 0, NULL, 0, NULL };

typedef struct { struct wl_buffer *buf; Pic pic; size_t size; int busy; } Page;

typedef struct Out {
    struct Out *next;
    uint32_t id;
    struct wl_output *wl;
    char name[64];
    int scale, w, h;         /* w, h: as Sway counts, before the scale */
    int x, y;                /* where the screen stands on the desk; only Sway's IPC knows */
    struct wl_surface *surf;
    struct zwlr_layer_surface_v1 *layer;
    struct wl_callback *frame;
    struct ext_image_copy_capture_cursor_session_v1 *eye;
    Page page[2];
    uint8_t *was;            /* the tiles the last picture touched */
    int cols, rows, ready, covered, still;
    int tick;                /* ms between pictures on this machine */
    float cost;              /* processor time one picture takes, in ms */
    double last, seen;       /* last picture, last sign of somebody */
    Scene scene;
} Out;

static struct wl_display *dpy;
static struct wl_compositor *comp;
static struct wl_shm *shm;
static struct zwlr_layer_shell_v1 *shell;
static struct wl_seat *seat;
static struct wl_pointer *mouse;
static struct ext_output_image_capture_source_manager_v1 *source;
static struct ext_image_copy_capture_manager_v1 *capture;
static struct wl_surface *arrow;
static struct wl_cursor_image *arrow_img;
static Out *outs, *under, *busy;     /* under the pointer; where somebody works */
static double moved = -99;           /* when the pointer last did */
static int kind;
static int ipc = -1;         /* Sway, for questions and events */
static int touch;            /* 1: we take the pointer */
static int windows = 1;      /* 1: a visible workspace has one, or we do not know yet */
static Out *seen_on;         /* the screen on which Sway last reported the pointer */
static double lost;          /* since when it reports none, 0: it does, or never did */
static Out *pressed_on;      /* the surface that has it then */
static volatile sig_atomic_t stop;

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

/* ── pictures ──────────────────────────────────────────────────────────── */
static void on_release(void *d, struct wl_buffer *b) { (void)b; ((Page *)d)->busy = 0; }
static const struct wl_buffer_listener buffer_l = { on_release };

static void page_free(Page *p) {
    if (p->buf) wl_buffer_destroy(p->buf);
    if (p->pic.px) munmap(p->pic.px, p->size);
    free(p->pic.r);
    *p = (Page){ 0 };
}

static int page_make(Page *p, int W, int H) {
    p->size = (size_t)W * H * 4;
    int fd = memfd_create("sevlive", MFD_CLOEXEC);
    if (fd < 0) return 0;
    void *m = ftruncate(fd, p->size) ? MAP_FAILED : mmap(NULL, p->size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (m == MAP_FAILED) { close(fd); return 0; }
    struct wl_shm_pool *pool = wl_shm_create_pool(shm, fd, p->size);
    p->buf = wl_shm_pool_create_buffer(pool, 0, W, H, W * 4, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    close(fd);
    wl_buffer_add_listener(p->buf, &buffer_l, p);
    p->pic.px = m;
    return 1;
}

static void on_frame(void *d, struct wl_callback *cb, uint32_t ms) {
    (void)ms;
    wl_callback_destroy(cb);
    ((Out *)d)->frame = NULL;
}
static const struct wl_callback_listener frame_l = { on_frame };

/* The pointer as seen from this screen, also when it is on another one. */
static int at_pointer(const Out *o, float *x, float *y) {
    if (!under || under->scene.mx < 0) return 0;
    *x = (under->x + under->scene.mx / under->scale - o->x) * o->scale;
    *y = (under->y + under->scene.my / under->scale - o->y) * o->scale;
    return 1;
}

static double worked(void) {
    struct timespec t;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

static void draw(Out *o) {
    double begun = worked();
    int W = o->scene.W, H = o->scene.H;
    /* Sway usually hands the first page back at once, and then the second one
       is never made: eight megabytes that a full HD screen does not need. */
    Page *p = !o->page[0].busy ? &o->page[0] : !o->page[1].busy ? &o->page[1] : NULL;
    if (!p || (!p->buf && !page_make(p, W, H))) return;

    double t = now();
    /* A busy machine draws fewer pictures. The springs need small steps, but
       falling asleep must not take three times as long because of that. */
    float real = o->last ? cl(t - o->last, .001f, .5f) : TICK / 1000.f, dt = fminf(real, .10f);
    o->last = t;

    int nap = kind == SEV ? NAP_SEV : NAP_GALAXY;
    int up = !o->covered && t - o->seen < nap;
    if (up && o->scene.wake < .05f) o->scene.start = 1;
    o->scene.wake = cl(o->scene.wake + (up ? real * 1.6f : -real * .8f), 0, 1);
    o->scene.tired = (t - o->seen) / nap;
    o->scene.gaze = at_pointer(o, &o->scene.gx, &o->scene.gy) && t - moved < 4;
    scene_draw(&o->scene, &p->pic, dt);
    /* a moment longer than the eyes need, so that everything has settled */
    o->still = up || o->scene.wake > 0 ? 0 : o->still + 1;

    int n = o->cols * o->rows;
    uint8_t is[n];
    memset(is, 0, n);
    for (int i = 0; i < p->pic.n; i++) {
        R r = p->pic.r[i];
        for (int y = r.y / TILE; y <= (r.y + r.h - 1) / TILE; y++)
            for (int x = r.x / TILE; x <= (r.x + r.w - 1) / TILE; x++) is[y * o->cols + x] = 1;
    }
    for (int y = 0; y < o->rows; y++)
        for (int x = 0; x < o->cols; x++) {
            int from = x;
            while (x < o->cols && (is[y * o->cols + x] || o->was[y * o->cols + x])) x++;
            if (x > from) wl_surface_damage_buffer(o->surf, from * TILE, y * TILE, (x - from) * TILE, TILE);
        }
    memcpy(o->was, is, n);

    wl_surface_attach(o->surf, p->buf, 0, 0);
    o->frame = wl_surface_frame(o->surf);
    wl_callback_add_listener(o->frame, &frame_l, o);
    p->busy = 1;
    wl_surface_commit(o->surf);

    /* An old processor gets fewer pictures rather than more work: he takes an
       eighth of one core at most, until ten pictures a second are the limit. */
    float ms = worked() - begun;
    o->cost += (ms - o->cost) * (o->cost > 0 ? .1f : 1);
    o->tick = cl(o->cost * 8, TICK, SLOWEST);
}

static int resting(const Out *o) { return o->still > 25; }

static void rouse(Out *o) {
    o->seen = now();
    if (resting(o)) {
        o->last = 0;
        /* do not wait for an answer to a picture nobody saw */
        if (o->frame) wl_callback_destroy(o->frame);
        o->frame = NULL;
    }
    o->still = 0;
}

/* ── screens ───────────────────────────────────────────────────────────── */
static void size_up(Out *o) {
    int W = o->w * o->scale, H = o->h * o->scale;
    if (W < 1 || H < 1 || (o->ready && W == o->scene.W && H == o->scene.H)) return;
    page_free(&o->page[0]); page_free(&o->page[1]);
    o->cols = (W + TILE - 1) / TILE; o->rows = (H + TILE - 1) / TILE;
    free(o->was);
    o->was = calloc(o->cols, o->rows);
    scene_open(&o->scene, kind, W, H);
    wl_surface_set_buffer_scale(o->surf, o->scale);
    o->ready = o->was != NULL;
    rouse(o);
}

static void on_configure(void *d, struct zwlr_layer_surface_v1 *l, uint32_t serial, uint32_t w, uint32_t h) {
    Out *o = d;
    zwlr_layer_surface_v1_ack_configure(l, serial);
    o->w = w; o->h = h;
    size_up(o);
}

/* An empty region lets the pointer through, NULL is the whole surface. */
static void set_touch(Out *o) {
    struct wl_region *none = touch ? NULL : wl_compositor_create_region(comp);
    wl_surface_set_input_region(o->surf, none);
    if (none) wl_region_destroy(none);
}

static void surface_free(Out *o) {
    if (o->frame) wl_callback_destroy(o->frame);
    if (o->eye) ext_image_copy_capture_cursor_session_v1_destroy(o->eye);
    o->eye = NULL;
    if (o->layer) zwlr_layer_surface_v1_destroy(o->layer);
    if (o->surf) wl_surface_destroy(o->surf);
    page_free(&o->page[0]); page_free(&o->page[1]);
    free(o->was); free(o->scene.p);
    o->frame = NULL; o->layer = NULL; o->surf = NULL; o->was = NULL; o->scene.p = NULL; o->ready = 0;
    if (under == o) under = NULL;
    if (busy == o) busy = NULL;
    if (seen_on == o) seen_on = NULL;
    if (pressed_on == o) pressed_on = NULL;
}
static void on_closed(void *d, struct zwlr_layer_surface_v1 *l) { (void)l; surface_free(d); }
static const struct zwlr_layer_surface_v1_listener layer_l = { on_configure, on_closed };

static void out_geometry(void *d, struct wl_output *w, int32_t a, int32_t b, int32_t c, int32_t e, int32_t f,
                         const char *m, const char *n, int32_t t) { (void)d; (void)a; (void)b; (void)w; (void)c; (void)e; (void)f; (void)m; (void)n; (void)t; }
static void out_mode(void *d, struct wl_output *w, uint32_t f, int32_t a, int32_t b, int32_t r) { (void)d; (void)w; (void)f; (void)a; (void)b; (void)r; }
static void out_scale(void *d, struct wl_output *w, int32_t s) { (void)w; ((Out *)d)->scale = s; }
static void out_name(void *d, struct wl_output *w, const char *n) { (void)w; snprintf(((Out *)d)->name, 64, "%s", n); }
static void out_text(void *d, struct wl_output *w, const char *n) { (void)d; (void)w; (void)n; }
static void out_done(void *d, struct wl_output *w) {
    Out *o = d;
    (void)w;
    if (o->surf) { size_up(o); return; }
    if (!comp || !shell) return;
    o->surf = wl_compositor_create_surface(comp);
    o->layer = zwlr_layer_shell_v1_get_layer_surface(shell, o->surf, o->wl, ZWLR_LAYER_SHELL_V1_LAYER_BOTTOM, "sevlive");
    zwlr_layer_surface_v1_set_anchor(o->layer, 15);
    zwlr_layer_surface_v1_set_exclusive_zone(o->layer, -1);
    zwlr_layer_surface_v1_add_listener(o->layer, &layer_l, o);
    set_touch(o);
    wl_surface_commit(o->surf);
}
static const struct wl_output_listener output_l = { out_geometry, out_mode, out_done, out_scale, out_name, out_text };

/* ── what Sev notices ──────────────────────────────────────────────────── */
/* Every other screen turns towards the one where something is going on. */
static void turn_heads(void) {
    Out *at = under ? under : busy;
    for (Out *o = outs; o; o = o->next) {
        o->scene.to_x = o->scene.to_y = 0;
        if (!at || at == o) continue;
        float dx = (at->x + at->w / 2.f) - (o->x + o->w / 2.f), dy = (at->y + at->h / 2.f) - (o->y + o->h / 2.f);
        float d = hypotf(dx, dy);
        if (d < 1) continue;
        o->scene.to_x = dx / d; o->scene.to_y = dy / d;
    }
}
static void startle(void) {
    for (Out *o = outs; o; o = o->next) if (o->ready && !o->covered) { o->scene.start = 1; rouse(o); }
}

/* "sev mood" runs next to us and is read when it has something to say. */
static int mood_fd = -1;
static pid_t mood_pid;
static double mood_at;
static void mood_ask(void) {
    int p[2];
    mood_at = now();
    if (mood_fd >= 0 || pipe2(p, O_CLOEXEC)) return;
    mood_pid = fork();
    if (!mood_pid) {
        signal(SIGTERM, SIG_DFL);
        dup2(p[1], 1);
        execlp("sev", "sev", "mood", (char *)NULL);
        _exit(127);
    }
    close(p[1]);
    if (mood_pid < 0) close(p[0]); else mood_fd = p[0];
}
static void mood_read(void) {
    char b[32] = "";
    ssize_t n = read(mood_fd, b, sizeof b - 1);
    if (n > 0) for (Out *o = outs; o; o = o->next) o->scene.worried = !strncmp(b, "worried", 7);
    close(mood_fd);
    mood_fd = -1;
    waitpid(mood_pid, NULL, 0);
}

/* ── the pointer ───────────────────────────────────────────────────────── */
/* Whoever is not behind a window is woken: somebody is here. */
static void pointer_to(Out *o, float x, float y) {
    if (under && under != o) under->scene.mx = -1;
    if (under != o) { under = o; turn_heads(); }
    o->scene.mx = x; o->scene.my = y;
    moved = now();
    for (Out *q = outs; q; q = q->next) if (q->ready && !q->covered) rouse(q);
}
static void pointer_off(Out *o) {
    o->scene.mx = -1;
    if (under == o) { under = NULL; turn_heads(); }
}

/* While something records the screen Sway paints the pointer into the picture
   itself, and then says it has left every screen, although it is still there.
   Afterwards it may take a while until it is reported again. */
static void eye_enter(void *d, struct ext_image_copy_capture_cursor_session_v1 *e) { (void)e; seen_on = d; lost = 0; }
static void eye_leave(void *d, struct ext_image_copy_capture_cursor_session_v1 *e) {
    (void)e;
    if (seen_on == d) { seen_on = NULL; lost = now(); }
    if (pressed_on != d) pointer_off(d);     /* else the surface goes on telling us */
}
static void eye_position(void *d, struct ext_image_copy_capture_cursor_session_v1 *e, int32_t x, int32_t y) { (void)e; pointer_to(d, x, y); }
static void eye_hotspot(void *d, struct ext_image_copy_capture_cursor_session_v1 *e, int32_t x, int32_t y) { (void)d; (void)e; (void)x; (void)y; }
static const struct ext_image_copy_capture_cursor_session_v1_listener eye_l = { eye_enter, eye_leave, eye_position, eye_hotspot };

/* He looks only while there is somebody to see him: with a window on every
   screen the eyes are closed, and Sway has nothing to tell us. */
static void eyes(void) {
    int open = 0;
    for (Out *o = outs; o; o = o->next) if (o->ready && !(o->covered && resting(o))) open = 1;
    if (!capture || !source || !mouse) open = 0;
    for (Out *o = outs; o; o = o->next) {
        if (open && o->ready && !o->eye) {
            struct ext_image_capture_source_v1 *s = ext_output_image_capture_source_manager_v1_create_source(source, o->wl);
            o->eye = ext_image_copy_capture_manager_v1_create_pointer_cursor_session(capture, s, mouse);
            ext_image_copy_capture_cursor_session_v1_add_listener(o->eye, &eye_l, o);
            ext_image_capture_source_v1_destroy(s);
        } else if (!open && o->eye) {
            ext_image_copy_capture_cursor_session_v1_destroy(o->eye);
            o->eye = NULL;
            pointer_off(o);
        }
    }
    if (!open) { seen_on = NULL; lost = 0; }
}

/* We take the pointer when there is nothing to click but us, and for as long
   as Sway cannot tell where it is: Sev should not go blind in a recording.
   Clicks are passed on either way. */
static void hold(void) {
    int take = ipc >= 0 && (!windows || (lost > 0 && now() - lost > .4));
    if (touch == take) return;
    touch = take;
    for (Out *o = outs; o; o = o->next) if (o->ready) { set_touch(o); wl_surface_commit(o->surf); }
}

/* What the surface itself is told, while it takes the pointer. On an older
   Sway this is all there is. */
static void look_at(wl_fixed_t x, wl_fixed_t y) {
    if (pressed_on && pressed_on != seen_on)
        pointer_to(pressed_on, wl_fixed_to_double(x) * pressed_on->scale, wl_fixed_to_double(y) * pressed_on->scale);
}
static void ptr_enter(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *s, wl_fixed_t x, wl_fixed_t y) {
    (void)d;
    for (pressed_on = outs; pressed_on && pressed_on->surf != s; pressed_on = pressed_on->next) ;
    if (arrow) wl_pointer_set_cursor(p, serial, arrow, arrow_img->hotspot_x, arrow_img->hotspot_y);
    look_at(x, y);
}
static void ptr_leave(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *s) {
    (void)d; (void)p; (void)serial; (void)s;
    if (pressed_on && pressed_on != seen_on) pointer_off(pressed_on);
    pressed_on = NULL;
}
static void ptr_motion(void *d, struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y) { (void)d; (void)p; (void)t; look_at(x, y); }
static int ipc_say(uint32_t type, const char *body);
static void ptr_button(void *d, struct wl_pointer *p, uint32_t s, uint32_t t, uint32_t b, uint32_t st) {
    (void)d; (void)p; (void)s; (void)t;
    char say[96];
    if (!pressed_on || !st) return;      /* what Sway does on an empty workspace */
    snprintf(say, sizeof say, "focus output \"%s\"", pressed_on->name);
    ipc_say(0, say);
    /* the same three clicks he has always had in the bar */
    if (kind == SEV && sev_at(&pressed_on->scene, pressed_on->scene.mx, pressed_on->scene.my))
        ipc_say(0, b == 0x110 ? "exec sevface" : b == 0x111 ? "exec sev menu" : b == 0x112 ? "exec sevsettings" : "nop");
}
static void ptr_axis(void *d, struct wl_pointer *p, uint32_t t, uint32_t a, wl_fixed_t v) { (void)d; (void)p; (void)t; (void)a; (void)v; }
static const struct wl_pointer_listener pointer_l = { .enter = ptr_enter, .leave = ptr_leave, .motion = ptr_motion, .button = ptr_button, .axis = ptr_axis };

static void seat_caps(void *d, struct wl_seat *s, uint32_t caps) {
    (void)d;
    if ((caps & WL_SEAT_CAPABILITY_POINTER) && !mouse) {
        mouse = wl_seat_get_pointer(s);
        wl_pointer_add_listener(mouse, &pointer_l, NULL);
    } else if (!(caps & WL_SEAT_CAPABILITY_POINTER) && mouse) {
        struct wl_pointer *gone = mouse;
        mouse = NULL;
        eyes();                          /* they were made with it */
        wl_pointer_destroy(gone);
        for (Out *o = outs; o; o = o->next) pointer_off(o);
        pressed_on = NULL;
    }
}
static const struct wl_seat_listener seat_l = { .capabilities = seat_caps };

/* ── what Sway offers ──────────────────────────────────────────────────── */
static void on_global(void *d, struct wl_registry *r, uint32_t id, const char *i, uint32_t v) {
    (void)d;
    if (!strcmp(i, wl_compositor_interface.name)) comp = wl_registry_bind(r, id, &wl_compositor_interface, 4);
    else if (!strcmp(i, wl_shm_interface.name)) shm = wl_registry_bind(r, id, &wl_shm_interface, 1);
    else if (!strcmp(i, zwlr_layer_shell_v1_interface.name)) shell = wl_registry_bind(r, id, &zwlr_layer_shell_v1_interface, 1);
    else if (!strcmp(i, ext_output_image_capture_source_manager_v1_interface.name)) source = wl_registry_bind(r, id, &ext_output_image_capture_source_manager_v1_interface, 1);
    else if (!strcmp(i, ext_image_copy_capture_manager_v1_interface.name)) capture = wl_registry_bind(r, id, &ext_image_copy_capture_manager_v1_interface, 1);
    else if (!strcmp(i, wl_seat_interface.name) && !seat) {
        seat = wl_registry_bind(r, id, &wl_seat_interface, 1);
        wl_seat_add_listener(seat, &seat_l, NULL);
    } else if (!strcmp(i, wl_output_interface.name) && v >= 4) {
        Out *o = calloc(1, sizeof *o);
        if (!o) return;
        o->id = id; o->scale = 1; o->next = outs; outs = o;
        o->wl = wl_registry_bind(r, id, &wl_output_interface, 4);
        wl_output_add_listener(o->wl, &output_l, o);
    }
}
static void on_gone(void *d, struct wl_registry *r, uint32_t id) {
    (void)d; (void)r;
    for (Out **p = &outs; *p; p = &(*p)->next)
        if ((*p)->id == id) {
            Out *o = *p;
            *p = o->next;
            surface_free(o);
            wl_output_release(o->wl);
            free(o);
            return;
        }
}
static const struct wl_registry_listener registry_l = { on_global, on_gone };

/* Sway writes "change" first in every event. */
static int change_is(const char *body, const char *what) {
    const char *c = strstr(body, "\"change\"");
    if (!c) return 0;
    for (c += 8; *c == ' ' || *c == ':' || *c == '"'; c++) ;
    size_t n = strlen(what);
    return !strncmp(c, what, n) && c[n] == '"';
}

/* ── asking Sway which workspaces are empty ────────────────────────────── */
static int asked;
static double again[2];      /* when to ask once more, 0: not at all */

static int ipc_say(uint32_t type, const char *body) {
    char m[256];
    uint32_t head[2] = { strlen(body), type };
    if (ipc < 0) return 0;
    memcpy(m, "i3-ipc", 6); memcpy(m + 6, head, 8); memcpy(m + 14, body, head[0]);
    return send(ipc, m, 14 + head[0], MSG_NOSIGNAL) == (ssize_t)(14 + head[0]);
}
static int ipc_get(void *to, size_t n) {
    for (char *p = to; n; ) {
        ssize_t k = recv(ipc, p, n, 0);
        if (k < 0 && errno == EINTR && !stop) continue;
        if (k <= 0) return 0;
        p += k; n -= k;
    }
    return 1;
}
static void ipc_open(void) {
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    const char *path = getenv("SWAYSOCK");
    if (!path || strlen(path) >= sizeof a.sun_path) return;
    strcpy(a.sun_path, path);
    ipc = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (ipc >= 0 && (connect(ipc, (void *)&a, sizeof a) || !ipc_say(2, "[\"workspace\",\"window\"]") || !ipc_say(1, ""))) {
        close(ipc);
        ipc = -1;
    }
    asked = 1;
}

/* Enough JSON for one question. In the list of workspaces every object at
   depth two has "output", "visible" and "focus"; the last one is the list of
   what is on it, and an empty workspace has an empty list. */
static void ipc_read(const char *s) {
    int depth = 0, visible = 0, full = 0, any = 0, focused = 0, rect = 0, x = 0, y = 0;
    char key[24] = "", out[64] = "";
    for (; *s; s++) {
        if (*s == '"') {
            char word[64];
            int n = 0;
            for (s++; *s && *s != '"'; s++) {
                if (*s == '\\' && s[1]) s++;
                if (n < 63) word[n++] = *s;
            }
            word[n] = 0;
            if (!*s) return;
            const char *c = s + 1;
            while (*c == ' ' || *c == '\n') c++;
            if (depth == 2 && *c == ':') {
                snprintf(key, sizeof key, "%.23s", word);
                for (c++; *c == ' ' || *c == '\n'; c++) ;
                if (!strcmp(key, "visible")) visible = *c == 't';
                if (!strcmp(key, "focused")) focused = *c == 't';
                if (!strcmp(key, "focus") && *c == '[') {
                    for (c++; *c == ' ' || *c == '\n'; c++) ;
                    full = *c != ']';
                }
            } else if (rect && *c == ':') {
                if (!strcmp(word, "x")) x = atoi(c + 1);
                if (!strcmp(word, "y")) y = atoi(c + 1);
            } else if (depth == 2 && !strcmp(key, "output")) { snprintf(out, sizeof out, "%s", word); key[0] = 0; }
        } else if (*s == '{' || *s == '[') {
            if (++depth == 2) { visible = full = focused = x = y = 0; out[0] = key[0] = 0; }
            rect = depth == 3 && !strcmp(key, "rect");
        } else if (*s == '}' || *s == ']') {
            rect = 0;
            if (depth-- == 2 && visible) {
                any |= full;
                for (Out *o = outs; o; o = o->next) if (!strcmp(o->name, out)) { o->x = x; o->y = y; }
                for (Out *o = outs; focused && o; o = o->next)
                    if (!strcmp(o->name, out) && busy != o) {
                        if (busy) for (Out *q = outs; q; q = q->next) q->scene.start = .8f;
                        busy = o;
                    }
                for (Out *o = outs; o; o = o->next)
                    if (!strcmp(o->name, out) && o->covered != full) { o->covered = full; rouse(o); }
            }
        }
    }
    turn_heads();
    windows = any;
}

static void ipc_event(void) {
    char head[14];
    uint32_t h[2];
    char *body = NULL;
    if (!ipc_get(head, 14)) goto gone;
    memcpy(h, head + 6, 8);
    if (h[0] > 64u << 20 || !(body = malloc(h[0] + 1)) || !ipc_get(body, h[0])) goto gone;
    body[h[0]] = 0;
    if (h[1] == 1) { asked = 0; ipc_read(body); }
    else if (h[1] & 0x80000000u) {
        /* titles change all the time and never empty a workspace */
        if (change_is(body, "new") || change_is(body, "close") || change_is(body, "urgent")) startle();
        if (!change_is(body, "title")) {
            /* Somebody is working, even if the pointer is on another screen. */
            for (Out *o = outs; o; o = o->next) if (o->ready && !o->covered) rouse(o);
            if (!asked) asked = ipc_say(1, "");
            /* An answer right after a window came or went is sometimes about
               the moment before, and then no other event corrects it. */
            again[0] = now() + .2; again[1] = now() + 1.2;
        }
    }
    free(body);
    return;
gone:
    free(body);
    close(ipc);
    ipc = -1;
}

/* ── one of us at a time ───────────────────────────────────────────────── */
static void pid_path(char *to, size_t n) {
    const char *d = getenv("XDG_RUNTIME_DIR"), *w = getenv("WAYLAND_DISPLAY");
    snprintf(to, n, "%s/sevlive-%s", d ? d : "/tmp", w ? w : "wayland-0");
}
/* Sway runs us again on every reload. If nothing changed the one that is
   already there stays, and the picture does not blink. */
static int take_over(const char *me) {
    char path[256], was[256] = "", comm[64] = "", p[64];
    int pid = 0;
    pid_path(path, sizeof path);
    FILE *f = fopen(path, "r");
    if (f) {
        if (fscanf(f, "%d %255[^\n]", &pid, was) < 1) pid = 0;
        fclose(f);
    }
    if (pid > 1) {
        snprintf(p, sizeof p, "/proc/%d/comm", pid);
        if ((f = fopen(p, "r"))) {
            if (!fgets(comm, sizeof comm, f)) comm[0] = 0;
            fclose(f);
        }
        if (!strcmp(comm, "sevlive\n")) {
            /* an update has replaced the program under its feet: then we go on */
            char exe[256] = "";
            snprintf(p, sizeof p, "/proc/%d/exe", pid);
            if (readlink(p, exe, sizeof exe - 1) < 0) exe[0] = 0;
            if (!strcmp(was, me) && !strstr(exe, " (deleted)")) return 0;
            kill(pid, SIGTERM);
        }
    }
    unlink(path);
    if (!strcmp(me, "off")) return 0;
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    if (fd >= 0) { dprintf(fd, "%d %s\n", getpid(), me); close(fd); }
    return 1;
}

static void on_signal(int s) { (void)s; stop = 1; }

static int colour(const char *s, C *c) {
    char *end;
    unsigned long v = strtoul(s, &end, 16);
    if (strlen(s) != 6 || *end) return 0;
    *c = (C){ v >> 16 & 255, v >> 8 & 255, v & 255 };
    return 1;
}

int main(int argc, char **argv) {
    char me[256] = "";
    C *slot[] = { &P.bg, &P.text, &P.bright, &P.muted, &P.muted2, &P.accent, &P.abright, &P.gold };
    int off = argc == 2 && !strcmp(argv[1], "off"), good = off;
    if (argc >= 10) {
        good = !strcmp(argv[1], "sev") || !strcmp(argv[1], "galaxy");
        kind = strcmp(argv[1], "sev") ? GALAXY : SEV;
        for (int i = 0; i < 8; i++) good = good && colour(argv[2 + i], slot[i]);
        /* "off" with colours behind it is what sevconf writes when it is off */
        if (!strcmp(argv[1], "off")) off = good = 1;
    }
    if (!good) {
        fputs("sevlive — a living background\n"
              "  switch it on:   sevconf set look.live sev      (or galaxy)\n"
              "  and off again:  sevconf set look.live off\n", argc == 2 && strstr(argv[1], "help") ? stdout : stderr);
        return argc == 2 && strstr(argv[1], "help") ? 0 : 2;
    }
    if (off) strcpy(me, "off");
    else for (int i = 1; i < 10; i++) { strncat(me, argv[i], 20); strcat(me, " "); }
    if (me[strlen(me) - 1] == ' ') me[strlen(me) - 1] = 0;
    if (!take_over(me)) return 0;

    struct sigaction sa = { .sa_handler = on_signal };
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
    if (!(dpy = wl_display_connect(NULL))) { fputs("sevlive: no Wayland here\n", stderr); return 1; }
    scene_setup();
    struct wl_registry *reg = wl_display_get_registry(dpy);
    wl_registry_add_listener(reg, &registry_l, NULL);
    wl_display_roundtrip(dpy);
    if (!comp || !shm || !shell) { fputs("sevlive: this compositor has no layer shell\n", stderr); return 1; }

    const char *size = getenv("XCURSOR_SIZE");
    struct wl_cursor_theme *theme = wl_cursor_theme_load(getenv("XCURSOR_THEME"), size && atoi(size) > 0 ? atoi(size) : 24, shm);
    struct wl_cursor *c = theme ? wl_cursor_theme_get_cursor(theme, "left_ptr") : NULL;
    if (c) {
        arrow_img = c->images[0];
        arrow = wl_compositor_create_surface(comp);
        wl_surface_attach(arrow, wl_cursor_image_get_buffer(arrow_img), 0, 0);
        wl_surface_commit(arrow);
    }
    /* outputs that were announced before the layer shell was */
    for (Out *o = outs; o; o = o->next) if (!o->surf) wl_display_roundtrip(dpy);
    for (Out *o = outs; o; o = o->next) if (!o->surf) out_done(o, o->wl);
    mood_at = -2 * ASK;
    ipc_open();

    while (!stop) {
        int wait = -1;
        double t = now();
        for (int i = 0; i < 2; i++) {
            if (!again[i]) continue;
            int left = (again[i] - t) * 1000 + 1;
            if (left <= 1) { again[i] = 0; if (!asked) asked = ipc_say(1, ""); }
            else if (wait < 0 || left < wait) wait = left;
        }
        eyes();
        hold();
        for (Out *o = outs; o; o = o->next) {
            if (!o->ready || resting(o) || o->frame) continue;   /* no frame back: nobody is looking */
            if (kind == SEV && t - mood_at > ASK) mood_ask();
            int tick = o->tick ? o->tick : TICK;
            int left = o->last ? tick - (int)((t - o->last) * 1000) : 0;
            if (left <= 0) {
                draw(o);
                left = tick;
            }
            if (wait < 0 || left < wait) wait = left;
        }
        while (wl_display_prepare_read(dpy)) wl_display_dispatch_pending(dpy);
        if (wl_display_flush(dpy) < 0 && errno != EAGAIN) { wl_display_cancel_read(dpy); break; }
        struct pollfd fd[3] = { { wl_display_get_fd(dpy), POLLIN, 0 }, { ipc, POLLIN, 0 }, { mood_fd, POLLIN, 0 } };
        if (poll(fd, 3, wait) < 0) { wl_display_cancel_read(dpy); if (errno == EINTR) continue; break; }
        if (fd[0].revents & POLLIN) { if (wl_display_read_events(dpy) < 0) break; }
        else wl_display_cancel_read(dpy);
        if (fd[0].revents & (POLLHUP | POLLERR)) break;          /* Sway is gone */
        if (wl_display_dispatch_pending(dpy) < 0) break;
        if (ipc >= 0 && fd[1].revents) ipc_event();
        if (mood_fd >= 0 && fd[2].revents) mood_read();
    }
    wl_display_disconnect(dpy);
    return 0;
}

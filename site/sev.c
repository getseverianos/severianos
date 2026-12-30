/* sev.c — Sev for the website. This is not a copy of him: it includes the file
 * sevlive draws with (packages/severian-live/source/scenes.h) and gives it what
 * a browser has instead of Wayland. scripts/sev-web.sh turns it into sev.wasm.
 */
#include <stddef.h>
#include <stdint.h>

/* the little of the C library that scenes.h uses; the script puts empty
   headers in place of the real ones */
#define JS(name) __attribute__((import_module("m"), import_name(#name)))
JS(sin) float sinf(float);
JS(cos) float cosf(float);
JS(exp) float expf(float);
JS(log) float logf(float);
JS(pow) float powf(float, float);
#define sqrtf __builtin_sqrtf
#define floorf __builtin_floorf
#define fabsf __builtin_fabsf
#define memset __builtin_memset
#define exit(n) __builtin_trap()
static inline float hypotf(float a, float b) { return sqrtf(a * a + b * b); }
static inline float fmodf(float a, float b) { return a - b * __builtin_truncf(a / b); }
static inline long lrintf(float v) { return (long)__builtin_rintf(v); }
static const char *strchr(const char *s, int c) { for (; *s; s++) if (*s == c) return s; return NULL; }

/* Everything is asked for once and kept, so nothing has to be given back. */
extern unsigned char __heap_base;
static uintptr_t top;
static void *take(size_t n) {
    if (!top) top = (uintptr_t)&__heap_base;
    uintptr_t at = (top + 15) & ~(uintptr_t)15;
    top = at + n;
    size_t have = __builtin_wasm_memory_size(0) << 16;
    if (top > have && __builtin_wasm_memory_grow(0, (top - have + 65535) >> 16) == (size_t)-1) __builtin_trap();
    return (void *)at;
}
static void *calloc(size_t n, size_t k) { return take(n * k); }      /* fresh memory is zero */
static void free(void *p) { (void)p; }
static void *realloc(void *p, size_t n) {      /* only ever doubles */
    void *q = take(n);
    if (p) __builtin_memcpy(q, p, n / 2);
    return q;
}

#include "scenes.h"

#define SCREENS 2
static Scene S[SCREENS];
static Pic pic[SCREENS];
static uint32_t *shown[SCREENS];
static uint8_t *was[SCREENS], *is;       /* the tiles the last picture touched, and this one */
static uint32_t part[256];               /* 255 / a, times 65536 */
static int cols, rows;
#define TILE 16

#define API(name) __attribute__((export_name(#name)))

/* closer: how much larger he is than on a real screen, where he has more room */
API(setup) void setup(int W, int H, float closer) {
    scene_setup();
    cols = (W + TILE - 1) / TILE; rows = (H + TILE - 1) / TILE;
    is = calloc(cols, rows);
    for (int a = 1; a < 256; a++) part[a] = 255 * 65536 / a;
    for (int i = 0; i < SCREENS; i++) {
        pic[i].px = calloc((size_t)W * H, 4);
        shown[i] = calloc((size_t)W * H, 4);
        was[i] = calloc(cols, rows);
        scene_open(&S[i], SEV, W, H);
        S[i].Z *= closer;
    }
}
API(picture) uint32_t *picture(int i) { return shown[i]; }

/* the eight colours, in the order sevlive takes them */
API(colour) void colour(int n, int v) {
    C *slot[] = { &P.bg, &P.text, &P.bright, &P.muted, &P.muted2, &P.accent, &P.abright, &P.gold };
    *slot[n] = (C){ v >> 16 & 255, v >> 8 & 255, v & 255 };
}

API(startle) void startle(int i) { S[i].start = 1; }
API(worry) void worry(int on) { for (int i = 0; i < SCREENS; i++) S[i].worried = on; }
static int glad;
API(pet) void pet(int on) { glad = on; }
API(pointer) void pointer(int i, int on, float x, float y, int gaze) {
    Scene *s = &S[i];
    s->mx = on ? x : -1; s->my = y;
    s->gx = x; s->gy = y; s->gaze = gaze;
}
API(towards) void towards(int i, float x, float y) { S[i].to_x = x; S[i].to_y = y; }

/* One picture, as sevlive's draw() does it. Gives back how awake he is. */
API(frame) float frame(int i, float real, int up, float tired) {
    Scene *s = &S[i];
    int W = s->W;
    if (up && s->wake < .05f) s->start = 1;
    s->wake = cl(s->wake + (up ? real * 1.6f : -real * .8f), 0, 1);
    s->tired = tired;
    if (glad) s->stroke = 2;              /* as if somebody stroked him all the time */
    scene_draw(s, &pic[i], real < .1f ? real : .1f);

    /* A canvas wants red first and colours that are not multiplied yet. Many
       characters overlap, so this goes by tiles and not by characters. */
    memset(is, 0, cols * rows);
    for (int k = 0; k < pic[i].n; k++) {
        R r = pic[i].r[k];
        for (int y = r.y / TILE; y <= (r.y + r.h - 1) / TILE; y++)
            for (int x = r.x / TILE; x <= (r.x + r.w - 1) / TILE; x++) is[y * cols + x] = 1;
    }
    for (int n = 0; n < cols * rows; n++) {
        if (!is[n] && !was[i][n]) continue;
        was[i][n] = is[n];
        int x0 = n % cols * TILE, y0 = n / cols * TILE;
        int x1 = x0 + TILE < W ? x0 + TILE : W, y1 = y0 + TILE < s->H ? y0 + TILE : s->H;
        for (int y = y0; y < y1; y++)
            for (int x = x0; x < x1; x++) {
                uint32_t v = pic[i].px[y * W + x], a = v >> 24, m = part[a];
                uint32_t r = (v >> 16 & 255) * m >> 16, g = (v >> 8 & 255) * m >> 16, b = (v & 255) * m >> 16;
                shown[i][y * W + x] = a << 24 | (b > 255 ? 255 : b) << 16 | (g > 255 ? 255 : g) << 8 | (r > 255 ? 255 : r);
            }
    }
    return s->wake;
}

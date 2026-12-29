/* scenes.h — what sevlive draws. No Wayland in here: a scene gets a picture,
 * a time and a pointer, and puts characters on the picture.
 *
 * The picture is transparent (premultiplied ARGB), so the gradient or the
 * wallpaper stays what it is. Only what moved is cleared and drawn again.
 */
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "atlas.h"

typedef struct { float r, g, b; } C;
typedef struct { C bg, text, bright, muted, muted2, accent, abright, gold; } Pal;
typedef struct { short x, y, w, h; } R;
typedef struct { uint32_t *px; R *r; int n, cap; } Pic;

enum { SEV, GALAXY };

typedef struct {
    float hx, hy;            /* where it belongs, from the middle of the screen */
    float x, y, vx, vy, ph;
    uint8_t part;            /* sev: 0 cheek, 1 left eye, 2 right eye, 3 dust */
} Pt;

typedef struct {
    int kind, W, H;
    float Z;                 /* size against a screen 1080 pixels high */
    float t, wake;           /* wake: 1 awake, 0 asleep; in between while changing */
    float mx, my;            /* the pointer, mx < 0 when it is elsewhere */
    float lx, ly;            /* where Sev looks, smoothed */
    Pt *p; int n;
    Pic *to;
} Scene;

static Pal P;
static uint32_t rs = 0x9e3779b9;
static inline uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static inline float rf(void) { return (rnd() >> 8) * (1.f / 16777216.f); }
static inline float rr(float a, float b) { return a + (b - a) * rf(); }
static inline float cl(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float sm(float a, float b, float x) { x = cl((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
static inline C mix(C a, C b, float t) {
    t = cl(t, 0, 1);
    return (C){ a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t };
}
static inline float h2(int x, int y) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xffff) / 65535.f;
}
static float ns(float x, float y) {      /* smooth noise, 0..1 */
    int i = floorf(x), j = floorf(y);
    float u = x - i, v = y - j;
    u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
    float a = h2(i, j), b = h2(i + 1, j), c = h2(i, j + 1), d = h2(i + 1, j + 1);
    return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}

/* ── putting things on the picture ─────────────────────────────────────── */
static void mark(Pic *q, int x, int y, int w, int h) {
    if (q->n == q->cap) {
        int cap = q->cap ? q->cap * 2 : 2048;
        R *r = realloc(q->r, cap * sizeof *r);
        if (!r) return;
        q->r = r; q->cap = cap;
    }
    q->r[q->n++] = (R){ x, y, w, h };
}

static void wipe(Pic *q, int W) {
    for (int i = 0; i < q->n; i++)
        for (int y = 0; y < q->r[i].h; y++)
            memset(q->px + (q->r[i].y + y) * W + q->r[i].x, 0, q->r[i].w * 4);
    q->n = 0;
}

/* light on light gets brighter but never clips to a flat white */
static inline uint32_t lay(uint32_t d, int a, int r, int g, int b) {
    int A = d >> 24, R_ = d >> 16 & 255, G = d >> 8 & 255, B = d & 255, k = 255 - a;
    A = a + A * k / 255; R_ = r + R_ * k / 255; G = g + G * k / 255; B = b + B * k / 255;
    return (uint32_t)A << 24 | R_ << 16 | G << 8 | B;
}

static void stamp(Scene *s, const uint8_t *g, int w, int h, float fx, float fy, C c, float k) {
    int x = lrintf(fx) - w / 2, y = lrintf(fy) - h / 2;
    if (x < 0 || y < 0 || x + w > s->W || y + h > s->H) return;
    k *= .30f + .70f * s->wake;          /* asleep it is dim: a terminal may be on top */
    float over = k > 1 ? k : 1;          /* above 1 the colour itself gets brighter */
    int K = 256 * (k > 1 ? 1 : k);
    int r = cl(c.r * over, 0, 255), gg = cl(c.g * over, 0, 255), b = cl(c.b * over, 0, 255);
    for (int j = 0; j < h; j++) {
        uint32_t *d = s->to->px + (y + j) * s->W + x;
        for (int i = 0; i < w; i++) {
            int a = *g++ * K >> 8;
            if (a > 3) d[i] = lay(d[i], a, r * a / 255, gg * a / 255, b * a / 255);
        }
    }
    mark(s->to, x, y, w, h);
}

static const uint8_t *const GLYPH[4] = { G0[0], G1[0], G2[0], G3[0] };
static int step(const Scene *s, int size) {      /* small screens small type, 4K large */
    int n = size + (s->Z > 1.7f ? 2 : s->Z > 1.2f ? 1 : 0);
    return n > 3 ? 3 : n;
}
static void put(Scene *s, float x, float y, int size, char ch, C c, float k) {
    if (k < .02f) return;
    const char *at = strchr(CHARS, ch);
    size = step(s, size);
    stamp(s, GLYPH[size] + (at ? at - CHARS : 0) * GW[size] * GH[size], GW[size], GH[size], x, y, c, k);
}

static uint8_t HALO[3][72 * 72];
static const int HS[3] = { 24, 42, 72 };
static void halo(Scene *s, float x, float y, int size, C c, float k) {
    if (k > .015f) stamp(s, HALO[size], HS[size], HS[size], x, y, c, k);
}

/* ── Sev ───────────────────────────────────────────────────────────────── */
static void sev_point(Scene *s, float x, float y, int part) {
    s->p[s->n++] = (Pt){ x, y, rr(-s->W * .5f, s->W * .5f), rr(-s->H * .5f, s->H * .5f),
                         0, 0, rf() * 6.28f, part };
}

static void sev_init(Scene *s) {
    float Z = s->Z, st = 8.6f * Z;
    s->p = calloc(4000, sizeof *s->p);
    if (!s->p) exit(1);
    for (int side = -1; side <= 1; side += 2)
        for (float u = -1; u <= 1; u += st / (235 * Z)) {
            float th = (1 - .72f * u * u) * 46 * Z;
            for (float w = -th / 2; w <= th / 2; w += st)
                sev_point(s, side * ((300 + 118 * (1 - u * u)) * Z + w) + rr(-1, 1), u * 235 * Z + rr(-1, 1), 0);
        }
    for (int e = 0; e < 2; e++)
        for (int q = 0; q < 3; q++) {
            float rad = (50 + q * 8.4f) * Z;
            int n = 6.283f * rad / st;
            for (int i = 0; i < n; i++) {
                float a = i * 6.283f / n + q * .3f;
                sev_point(s, (e ? 138 : -138) * Z + cosf(a) * rad, sinf(a) * rad, 1 + e);
            }
        }
    for (int i = 0; i < 260; i++) {
        sev_point(s, rr(-s->W / 2, s->W / 2), rr(-s->H / 2, s->H / 2), 3);
        s->p[s->n - 1].x = s->p[s->n - 1].hx;
        s->p[s->n - 1].y = s->p[s->n - 1].hy;
    }
}

static void sev_draw(Scene *s, float dt) {
    float Z = s->Z, t = s->t, cx = s->W / 2, cy = s->H * .5f, lx, ly;
    if (s->mx >= 0) {
        lx = cl((s->mx - cx) / (s->W * .4f), -1, 1);
        ly = cl((s->my - cy) / (s->H * .4f), -1, 1);
    } else {                             /* a new place to look at every few seconds */
        float slot = floorf(t / 2.6f), now = ns(slot * 3.1f, 7) * 2 - 1, was = ns(slot * 3.1f - 3.1f, 7) * 2 - 1;
        lx = (was + (now - was) * sm(0, .13f, fmodf(t / 2.6f, 1))) * 1.25f;
        ly = (ns(t * .25f, 3) - .5f) * 1.2f;
    }
    lx *= s->wake; ly = ly * s->wake + .25f * (1 - s->wake);
    s->lx += (lx - s->lx) * cl(dt * 9, 0, 1);
    s->ly += (ly - s->ly) * cl(dt * 9, 0, 1);

    float bt = fmodf(t + 1.4f, 4.3f);
    float open = (1 - sm(0, .07f, bt) * (1 - sm(.13f, .24f, bt))) * sm(0, 1, s->wake);
    if (open < .07f) open = .07f;

    /* now and then the wind takes him apart; he puts himself together again.
       Not while he falls asleep: he should be whole when the picture stops. */
    float g = fmodf(t, 40.f) - 26.f, front = -s->W * .62f + g * s->W * .62f;
    if (s->wake < 1) g = -1;
    int loose = g > 0 && g < 4.2f;
    float breathe = 1 + .012f * sinf(t * 1.1f);

    for (int i = 0; i < s->n; i++) {
        Pt *p = &s->p[i];
        if (p->part == 3) {
            p->x += (ns(p->hy * .01f, t * .1f) - .35f) * 22 * dt * Z;
            p->y += sinf(t * .3f + p->ph) * 5 * dt;
            if (p->x > s->W / 2) p->x = -s->W / 2;
            put(s, cx + p->x, cy + p->y, 0, ".,:;-+*'"[i & 7], P.muted, .22f + .2f * sinf(t * .8f + p->ph));
            continue;
        }
        float hx = p->hx * breathe, hy = p->hy * breathe;
        if (p->part) {
            float c = (p->part == 2 ? 138 : -138) * Z;
            hx = c + (p->hx - c) * (1 + .10f * (1 - open)) + s->lx * 46 * Z;
            hy = p->hy * open + s->ly * 30 * Z;
        } else {
            hx += s->lx * 13 * Z; hy += s->ly * 9 * Z;
        }
        float d = p->hx - front, wind = loose && g < 2.6f ? expf(-d * d / (64800 * Z * Z)) : 0;
        float a = ns(p->x * .006f / Z + t * .5f, p->y * .006f / Z) * 8.8f;
        float pull = (loose ? 9 : 26) * (1 - wind), drag = loose ? 3.2f : 7.5f;
        p->vx += ((hx - p->x) * pull - p->vx * drag + wind * (3400 + 2600 * h2(i, 1) + cosf(a) * 2600) * Z) * dt;
        p->vy += ((hy - p->y) * pull - p->vy * drag + wind * (sinf(a) - .25f) * 3600 * Z) * dt;
        if (s->mx >= 0) {                /* he makes room for the pointer */
            float qx = cx + p->x - s->mx, qy = cy + p->y - s->my, q = sqrtf(qx * qx + qy * qy), rad = 90 * Z;
            if (q < rad && q > 1) {
                float f = (1 - q / rad) * 5200 * Z / q;
                p->vx += qx * f * dt; p->vy += qy * f * dt;
            }
        }
        p->x += p->vx * dt; p->y += p->vy * dt;

        float off = cl(hypotf(p->x - hx, p->y - hy) / (260 * Z), 0, 1);
        float sh = ns(p->hx * .012f / Z - t * .55f, p->hy * .012f / Z + t * .12f);
        char ch = off > .25f ? ".:;+*'"[i % 6] : "#%@*x+=o"[(int)(h2(i, (int)(t * 1.6f + p->ph)) * 7.99f)];
        C c = p->part ? mix(P.gold, P.bright, sh * .9f) : mix(P.accent, P.abright, sh * 1.5f - .2f);
        c = mix(c, P.gold, off * .8f);
        float k = (p->part ? 1.1f : .5f + sh * .95f) * (1 - .55f * off);
        put(s, cx + p->x, cy + p->y, 1, ch, c, k);
        if (i % 5 == 0) halo(s, cx + p->x, cy + p->y, 1, c, k * .13f);
    }
}

/* ── a galaxy ──────────────────────────────────────────────────────────── */
static void galaxy_init(Scene *s) {
    s->n = 4600;
    s->p = calloc(s->n, sizeof *s->p);
    if (!s->p) exit(1);
    for (int i = 0; i < s->n; i++) {     /* hx radius, hy angle, vx height above the plane */
        Pt *p = &s->p[i];
        float g = rf() + rf() + rf() - 1.5f;
        if (i < 1000) {                  /* the core: round, not a disc */
            p->hx = .19f * sqrtf(rf()) * rf(); p->hy = rf() * 6.283f; p->vx = g * .55f * p->hx; p->part = 0;
        } else if (i < 1700) {           /* a thin veil between the arms */
            p->hx = .10f + .72f * rf(); p->hy = rf() * 6.283f; p->vx = g * .03f; p->part = 3;
        } else {
            float r = .07f + .90f * powf(rf(), .80f);
            p->hx = r; p->hy = (i & 1) * 3.1416f + 2.75f * logf(r / .07f) + g * (.80f - .22f * r);
            p->vx = g * .035f; p->part = i % 21 == 0 ? 2 : 1;
        }
        p->ph = rf() * 6.283f;
    }
}

static void galaxy_draw(Scene *s, float dt) {
    float Z = s->Z, t = s->t, cx = s->W * .5f, cy = s->H * .5f, size = 760 * Z;
    (void)dt;
    for (int i = 0; i < 240; i++)
        put(s, h2(i, 51) * s->W, h2(i, 52) * s->H, 0, ".'+"[i % 3], i % 7 ? P.muted : P.text,
            .22f + .24f * sinf(t * (.4f + h2(i, 53)) + i));
    halo(s, cx, cy, 2, P.gold, .35f);
    float ca = cosf(-.36f), sa = sinf(-.36f);
    int flare = (int)(t / 9), star = 1700 + (int)(h2(flare, 61) * (s->n - 1701));
    for (int i = 0; i < s->n; i++) {
        Pt *p = &s->p[i];
        float r = p->hx, a = p->hy - t * .055f;
        float x = cosf(a) * r * size, y = sinf(a) * r * size * .50f - p->vx * size;
        float X = cx + x * ca - y * sa, Y = cy + x * sa + y * ca;
        if (s->mx >= 0) {                /* light bends around the pointer */
            float qx = X - s->mx, qy = Y - s->my, q = sqrtf(qx * qx + qy * qy) + 1, rad = 170 * Z;
            if (q < rad) { float f = (1 - q / rad); f *= f * 78 * Z / q; X += qx * f; Y += qy * f; }
        }
        float tw = .75f + .25f * sinf(t * (1 + h2(i, 5) * 1.6f) + p->ph), k;
        C c;
        if (p->part == 0) { c = mix(P.bright, P.gold, r * 7); k = (1.0f - r * 2.4f) * tw; }
        else {
            c = r < .42f ? mix(P.gold, P.abright, (r - .10f) / .32f) : mix(P.abright, P.accent, (r - .42f) / .25f);
            c = mix(c, P.muted, (r - .72f) * 2.2f);
            k = (1.12f - r * .70f) * tw * (p->part == 3 ? .5f : 1);
        }
        if (i % 13 == 0) c = P.bright;
        int near = p->part == 2 || (p->part == 0 && i % 5 == 0) || (p->part == 1 && i % 9 == 0);
        put(s, X, Y, near, p->part == 0 ? "*+x:%o"[i % 6] : p->part == 2 ? '*' : ".:+;*,"[i % 6], c, k);
        if (p->part == 2) halo(s, X, Y, 1, c, k * .30f);
        if (p->part == 0 && i % 14 == 0) halo(s, X, Y, 2, P.gold, .14f);
        if (i == star) {                 /* every few seconds one of them flares up */
            float f = fmodf(t, 9), b = sm(1, 1.5f, f) * (1 - sm(1.8f, 4.2f, f));
            halo(s, X, Y, 2, P.bright, b * .8f);
            put(s, X, Y, 1, '*', P.bright, b * 1.4f);
        }
    }
}

/* ── the four calls the rest of the program knows ──────────────────────── */
static void scene_setup(void) {
    for (int k = 0; k < 3; k++)
        for (int n = HS[k], j = 0; j < n; j++)
            for (int i = 0; i < n; i++) {
                float d = hypotf(i - n / 2.f + .5f, j - n / 2.f + .5f) / (n / 2.f);
                HALO[k][j * n + i] = d < 1 ? 255 * powf(1 - d, 2.2f) : 0;
            }
}

static void scene_open(Scene *s, int kind, int W, int H) {
    free(s->p);
    *s = (Scene){ .kind = kind, .W = W, .H = H, .Z = (W < H ? W * .8f : H) / 1080.f, .mx = -1, .my = -1, .wake = 1 };
    if (kind == SEV) sev_init(s); else galaxy_init(s);
}

static void scene_draw(Scene *s, Pic *to, float dt) {
    s->to = to;
    wipe(to, s->W);
    s->t += s->kind == GALAXY ? dt * s->wake : dt;
    if (s->kind == SEV) sev_draw(s, dt); else galaxy_draw(s, dt);
}

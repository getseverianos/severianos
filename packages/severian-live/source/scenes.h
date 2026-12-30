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
    float z, a, rad;         /* sev: depth, and for an eye the place on its ring */
    uint8_t part;            /* sev: 0 cheek, 1 left eye, 2 right eye, 3 dust, 4 back of the head */
} Pt;

typedef struct {
    int kind, W, H;
    float Z;                 /* size against a screen 1080 pixels high */
    float t, wake;           /* wake: 1 awake, 0 asleep; in between while changing */
    float mx, my;            /* the pointer, mx < 0 when it is elsewhere */
    float lx, ly;            /* where Sev looks, smoothed */
    /* what goes on around him; the program sets these, he does the rest */
    float to_x, to_y;        /* the direction of the screen somebody works on, 0 0: this one */
    int gaze;                /* 1: the pointer moved a moment ago, at gx gy, maybe on another screen */
    float gx, gy;
    float start;             /* 1 when something just happened, fades by itself */
    int worried;
    float tired;             /* 0..1, the longer nobody moved the pointer */
    float worry, joy, stroke, px_, py_, speed, look_x, look_y;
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

/* light on light gets brighter but never clips to a flat white. Two channels at
   a time in one number: this runs a million times for every picture. */
static inline uint32_t lay(uint32_t d, uint32_t a, uint32_t ag, uint32_t rb) {
    a += a >> 7;                         /* 0..256, so that >> 8 divides exactly */
    return ((ag * a + (d >> 8 & 0xff00ff) * (256 - a)) & 0xff00ff00)
         | ((rb * a + (d & 0xff00ff) * (256 - a)) >> 8 & 0xff00ff);
}

static void stamp(Scene *s, const uint8_t *g, int w, int h, float fx, float fy, C c, float k) {
    int x = lrintf(fx) - w / 2, y = lrintf(fy) - h / 2;
    if (x < 0 || y < 0 || x + w > s->W || y + h > s->H) return;
    k *= .30f + .70f * s->wake;          /* asleep it is dim: a terminal may be on top */
    float over = k > 1 ? k : 1;          /* above 1 the colour itself gets brighter */
    int K = 256 * (k > 1 ? 1 : k);
    uint32_t ag = 255u << 16 | (uint32_t)cl(c.g * over, 0, 255);
    uint32_t rb = (uint32_t)cl(c.r * over, 0, 255) << 16 | (uint32_t)cl(c.b * over, 0, 255);
    for (int j = 0; j < h; j++) {
        uint32_t *d = s->to->px + (y + j) * s->W + x;
        for (int i = 0; i < w; i++) {
            int a = *g++ * K >> 8;
            if (a > 3) d[i] = lay(d[i], a, ag, rb);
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

/* ── Sev ───────────────────────────────────────────────────────────────────
 * A head, not a drawing of one: two cheeks that curve away to the back, a hint
 * of the back itself, and eyes one can see into. He turns it to look at things.
 * x to the right, y down, z towards the one in front of the screen.
 */
#define EYE_X 112.f
#define EYE_Z 330.f
#define FAR 1500.f           /* how far away the viewer is: smaller, more depth */

static Pt *sev_point(Scene *s, float x, float y, float z, int part) {
    Pt *p = &s->p[s->n++];
    *p = (Pt){ .hx = x, .hy = y, .z = z, .x = rr(-s->W * .5f, s->W * .5f), .y = rr(-s->H * .5f, s->H * .5f),
               .ph = rf() * 6.28f, .part = part };
    return p;
}

static void sev_init(Scene *s) {
    s->p = calloc(6000, sizeof *s->p);
    if (!s->p) exit(1);
    for (int i = 0; i < 300; i++) {      /* first what is behind everything else */
        float z = rr(-900, 620);
        Pt *p = sev_point(s, rr(-.62f, .62f) * s->W / s->Z, rr(-.62f, .62f) * 1080, z, 3);
        p->x = p->hx; p->y = p->hy;
    }
    for (int i = 0; i < 300; i++) {
        float a = rf() * 6.283f, c = rr(-1, .1f), q = sqrtf(1 - c * c);
        if (fabsf(sinf(a) * q) > .93f) continue;
        sev_point(s, cosf(a) * q * 404, sinf(a) * q * 235, c * 350, 4);
    }
    for (int side = -1; side <= 1; side += 2)
        for (float u = -1; u <= 1; u += .043f) {
            float R_ = 300 + 118 * (1 - u * u), w = 1 - .74f * u * u;
            for (float f = -.60f * w; f <= .66f * w; f += 11.f / R_)
                sev_point(s, side * R_ * cosf(f) + rr(-1.5f, 1.5f), u * 235 + rr(-2, 2), R_ * .85f * sinf(f), 0)->a = f;
        }
    static const float ring[6][2] = { { 26, -118 }, { 33, -78 }, { 40, -38 }, { 47, 0 }, { 54, 4 }, { 61, 0 } };
    for (int e = 0; e < 2; e++)
        for (int q = 0; q < 6; q++) {
            int n = 6.283f * ring[q][0] / (q < 3 ? 9.5f : 7.2f);
            for (int i = 0; i < n; i++) {
                Pt *p = sev_point(s, e ? EYE_X : -EYE_X, 0, ring[q][1], 1 + e);
                p->a = i * 6.283f / n + q * .3f; p->rad = ring[q][0];
            }
        }
}

/* Is this place on him? For the pointer, and for clicks. */
static int sev_at(const Scene *s, float x, float y) {
    x = (x - s->W / 2) / (430 * s->Z); y = (y - s->H / 2) / (270 * s->Z);
    return x * x + y * y < 1;
}

static void sev_draw(Scene *s, float dt) {
    float Z = s->Z, t = s->t, cx = s->W / 2, cy = s->H * .5f, lx, ly;

    /* ── what he feels ── */
    s->start = cl(s->start - dt * 1.1f, 0, 1);
    s->worry += ((s->worried ? 1 : 0) - s->worry) * cl(dt * 2, 0, 1);
    if (s->mx >= 0) {
        float v = s->px_ >= 0 ? hypotf(s->mx - s->px_, s->my - s->py_) / dt / Z : 0;
        s->speed += (v - s->speed) * cl(dt * 6, 0, 1);
        s->px_ = s->mx; s->py_ = s->my;
        /* a slow hand on him is a caress, a fast one is something to avoid */
        int kind_ = sev_at(s, s->mx, s->my) && s->speed > 25 && s->speed < 750;
        s->stroke = cl(s->stroke + (kind_ ? dt : -dt * .45f), 0, 2.1f);
    } else {
        s->px_ = -1; s->speed = 0;
        s->stroke = cl(s->stroke - dt * .45f, 0, 2.1f);
    }
    s->joy += (sm(1.0f, 1.5f, s->stroke) * (1 - s->worry) - s->joy) * cl(dt * 5, 0, 1);

    /* ── where he looks ── */
    float slot = floorf(t / 2.6f), into = sm(0, .16f, fmodf(t / 2.6f, 1));
    float now = ns(slot * 3.1f, 7) * 2 - 1, was = ns(slot * 3.1f - 3.1f, 7) * 2 - 1;
    float ix = (was + (now - was) * into) * .95f, iy = (ns(t * .25f, 3) - .5f) * 1.1f;
    if (s->gaze) {
        lx = cl((s->gx - cx) / (s->W * .40f), -1.1f, 1.1f);
        ly = cl((s->gy - cy) / (s->H * .42f), -1, 1);
    } else if (s->to_x != 0 || s->to_y != 0) {
        /* somebody works over there: he watches, and now and then looks at you */
        float glance = ((int)slot & 3) == 3 ? .12f : 1;
        lx = s->to_x * glance + ix * .10f; ly = s->to_y * .8f * glance + iy * .3f;
    } else { lx = ix; ly = iy; }
    ly -= s->worry * .35f;
    lx *= s->wake; ly = ly * s->wake + .55f * (1 - s->wake);
    /* the eyes are quick, the head follows */
    s->look_x += (lx - s->look_x) * cl(dt * 13, 0, 1);
    s->look_y += (ly - s->look_y) * cl(dt * 13, 0, 1);
    s->lx += (lx - s->lx) * cl(dt * 4.2f, 0, 1);
    s->ly += (ly - s->ly) * cl(dt * 4.2f, 0, 1);

    float yaw = s->lx * .42f + sinf(t * .41f) * .035f * s->wake;
    float pitch = s->ly * .30f + sinf(t * .53f + 1) * .025f * s->wake;
    float roll = sinf(t * .29f) * .018f + s->joy * sinf(t * 2.1f) * .045f + s->start * .05f * (s->lx < 0 ? -1 : 1);
    float sy = sinf(yaw), cy_ = cosf(yaw), sp = sinf(pitch), cp = cosf(pitch), sr = sinf(roll), cr = cosf(roll);
    float bob = sinf(t * .9f) * 5 * s->wake + (1 - s->wake) * 10, size = 1 + .010f * sinf(t * 1.1f) + .02f * s->start;

    /* ── the eyes ── */
    float bt = fmodf(t + 1.4f, 4.3f);
    float open = 1 - sm(0, .07f, bt) * (1 - sm(.13f, .24f, bt));
    if (s->start > .86f) open *= .1f;                      /* something happened: a blink ... */
    open *= 1 + .20f * s->start;                          /* ... and then he looks properly */
    open *= 1 - .50f * sm(.55f, .95f, s->tired) * (1 - s->start);
    open *= sm(0, 1, s->wake);
    if (open < .07f) open = .07f;
    float iris = (1 - .30f * s->worry) * (1 + .07f * s->start), lift = -30 * s->worry;

    /* now and then the wind takes him apart; he puts himself together again.
       Not while he falls asleep: he should be whole when the picture stops. */
    float g = fmodf(t, 75.f) - 52.f, front = -s->W * .62f + g * s->W * .62f;
    if (s->wake < 1) g = -1;
    int loose = g > 0 && g < 4.2f;

    for (int i = 0; i < s->n; i++) {
        Pt *p = &s->p[i];
        float X = p->hx, Y = p->hy, D = p->z;
        if (p->part == 3) {
            /* dust in the whole room: what is near moves more when he turns */
            p->x += (ns(p->hy * .01f, t * .1f) - .35f) * 20 * dt * (1 + D / 900);
            if (p->x > s->W * .62f / Z) p->x = -s->W * .62f / Z;
            float q = FAR / (FAR - D), nx = (p->x - s->lx * D * .16f) * q, ny = (p->y + sinf(t * .3f + p->ph) * 8 - s->ly * D * .10f) * q;
            float k = .20f + .16f * sinf(t * .8f + p->ph);
            if (D > 330) { halo(s, cx + nx * Z, cy + ny * Z, 1, P.gold, k * .34f); put(s, cx + nx * Z, cy + ny * Z, 1, ".:+"[i % 3], P.gold, k * 1.1f); }
            else put(s, cx + nx * Z, cy + ny * Z, 0, ".,:;-+*'"[i & 7], P.muted, k * (1.2f + D / 1100));
            continue;
        }
        float lit = 1;
        if (p->part == 1 || p->part == 2) {
            /* the ring, squeezed by the lid; or, when he is happy, an arch */
            float ex = cosf(p->a) * p->rad * iris * (1 + .10f * (1 - cl(open, 0, 1))), ey = sinf(p->a) * p->rad * iris * open;
            float arch = (fabsf(cosf(p->a)) * 58 - 34) * .95f + (p->rad - 47) * .55f;
            ex += (cosf(p->a) * 58 - ex) * s->joy; ey += (arch - ey) * s->joy;
            /* inside the head the eye turns a little further than the head did */
            float lead = p->z < 0 ? 0 : 1;
            X += ex + (s->look_x - s->lx) * 26 * lead; Y = ey + lift + (s->look_y - s->ly) * 18 * lead;
            D = EYE_Z + p->z * (1 - s->joy) * cl(open * 1.4f, 0, 1);
            lit = p->z < -20 ? .16f + .50f * (1 + p->z / 118) : 1;
            if (p->z < -20) lit *= (1 - s->joy) * sm(.25f, .8f, open);
        }
        X *= size; Y *= size;
        float x1 = X * cy_ + D * sy, z1 = D * cy_ - X * sy, y1 = Y * cp + z1 * sp, z2 = z1 * cp - Y * sp;
        float q = FAR / (FAR - z2), hx = (x1 * cr - y1 * sr) * q * Z, hy = ((x1 * sr + y1 * cr) * q + bob) * Z;

        float d = p->hx * Z - front, wind = loose && g < 2.6f ? expf(-d * d / (64800 * Z * Z)) : 0;
        float a = ns(p->x * .006f / Z + t * .5f, p->y * .006f / Z) * 8.8f;
        float pull = (loose ? 9 : 60) * (1 - wind), drag = loose ? 3.2f : 12.f;
        p->vx += ((hx - p->x) * pull - p->vx * drag + wind * (3400 + 2600 * h2(i, 1) + cosf(a) * 2600) * Z) * dt;
        p->vy += ((hy - p->y) * pull - p->vy * drag + wind * (sinf(a) - .25f) * 3600 * Z) * dt;
        if (s->mx >= 0) {                /* he makes room for the pointer, unless he likes it */
            float qx = cx + p->x - s->mx, qy = cy + p->y - s->my, h = sqrtf(qx * qx + qy * qy), rad = 88 * Z;
            if (h < rad && h > 1) {
                float f = (1 - h / rad) * 8600 * Z / h * (1 - .93f * s->joy);
                p->vx += qx * f * dt; p->vy += qy * f * dt;
            }
        }
        p->x += p->vx * dt; p->y += p->vy * dt;

        float off = cl((hypotf(p->x - hx, p->y - hy) / Z - 12) / 250, 0, 1);
        float sh = ns(p->hx * .012f - t * .55f, p->hy * .012f + t * .12f);
        char ch = off > .25f ? ".:;+*'"[i % 6] : "#%@*x+=o"[(int)(h2(i, (int)(t * 1.6f + p->ph)) * 7.99f)];
        float near = (z2 + 380) / 760, k;                /* 0 at the back of the head, 1 at the front */
        int large = 1;
        C c;
        if (p->part == 4) { c = P.muted; k = .10f + .16f * near; ch = ".:'"[i % 3]; large = 0; }
        else if (p->part == 0) {
            /* light from the lower left, where the backdrop glows */
            float side = p->hx < 0 ? -1 : 1, nx = side * cosf(p->a), nz = sinf(p->a), ny = p->hy / 330;
            float wx = nx * cy_ + nz * sy, wz = nz * cy_ - nx * sy, l = -.50f * wx + .34f * ny + .74f * wz;
            l = cl(l, 0, 1);
            c = mix(mix(P.muted2, P.accent, .45f + near), P.abright, l * 1.25f - .15f);
            c = mix(c, P.gold, sm(.80f, 1, l) * .5f);
            k = (.16f + .34f * near + .95f * l) * (.80f + .40f * sh);
            large = z2 > -60; if (!large) ch = ".:;+x"[i % 5];
        } else {
            c = mix(P.gold, P.bright, .15f + sh * .75f);
            if (p->z < -20) c = mix(P.accent, c, .35f + .5f * (1 + p->z / 118));
            k = 1.18f * lit; large = p->z < -60 ? 0 : 1;
        }
        c = mix(c, P.gold, off * .8f); k *= 1 - .55f * off;
        put(s, cx + p->x, cy + p->y, large, ch, c, k);
        if ((p->part == 0 ? i % 9 == 0 && large : p->part < 3 && p->z >= 0 && i % 4 == 0)) halo(s, cx + p->x, cy + p->y, 1, c, k * .15f);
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
    *s = (Scene){ .kind = kind, .W = W, .H = H, .Z = (W < H ? W * .8f : H) / 1080.f, .mx = -1, .my = -1, .px_ = -1, .wake = 1 };
    if (kind == SEV) sev_init(s); else galaxy_init(s);
}

static void scene_draw(Scene *s, Pic *to, float dt) {
    s->to = to;
    wipe(to, s->W);
    s->t += s->kind == GALAXY ? dt * s->wake : dt;
    if (s->kind == SEV) sev_draw(s, dt); else galaxy_draw(s, dt);
}

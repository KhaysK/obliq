// Draws the wallpapers that come with the program. Everything is computed here:
// no photos, no third-party pictures.
//
// Build: gcc -O3 -march=native -ffast-math -fopenmp wallpapers.c -o wallpapers -lm
// Use:   ./wallpapers <scene> <width> <height> <first frame> <count> <loop frames> > frames.rgb
// Output is rgb24, frame after frame. A video scene repeats exactly after <loop frames>.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { float r, g, b; } C3;
typedef struct { float v, dx, dy; } N3;
#define TAU 6.28318530718f
static int W, H;

static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float sat(float x) { return clampf(x, 0, 1); }
static inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { x = sat((x - a) / (b - a)); return x * x * (3 - 2 * x); }
static inline C3 c3(float r, float g, float b) { C3 c = {r, g, b}; return c; }
static inline C3 add(C3 a, C3 b) { return c3(a.r + b.r, a.g + b.g, a.b + b.b); }
static inline C3 mul(C3 a, float k) { return c3(a.r * k, a.g * k, a.b * k); }
static inline C3 mulc(C3 a, C3 b) { return c3(a.r * b.r, a.g * b.g, a.b * b.b); }
static inline C3 mix3(C3 a, C3 b, float t) { return c3(mixf(a.r, b.r, t), mixf(a.g, b.g, t), mixf(a.b, b.b, t)); }
static inline C3 hex(uint32_t v) { // sRGB to linear light
    return c3(powf((v >> 16) / 255.f, 2.2f), powf(((v >> 8) & 255) / 255.f, 2.2f), powf((v & 255) / 255.f, 2.2f));
}
static inline uint32_t hash1(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
static inline uint32_t hash3(int x, int y, int z) { return hash1((uint32_t)x * 0x9E3779B1u ^ hash1((uint32_t)y * 0x85EBCA77u ^ (uint32_t)z * 0xC2B2AE3Du)); }
static inline float unit(uint32_t h) { return (h >> 8) * (1.f / 16777216.f); }

// Value noise with its slope, for the terrain.
static inline N3 slope(float x, float y, int seed) {
    float fx = floorf(x), fy = floorf(y), u = x - fx, v = y - fy;
    int i = (int)fx, j = (int)fy;
    float a = unit(hash3(i, j, seed)), b = unit(hash3(i + 1, j, seed)), c = unit(hash3(i, j + 1, seed)), d = unit(hash3(i + 1, j + 1, seed));
    float su = u * u * u * (u * (u * 6 - 15) + 10), sv = v * v * v * (v * (v * 6 - 15) + 10);
    float du = 30 * u * u * (u * (u - 2) + 1), dv = 30 * v * v * (v * (v - 2) + 1);
    float k1 = b - a, k2 = c - a, k3 = a - b - c + d;
    N3 n = {a + k1 * su + k2 * sv + k3 * su * sv, du * (k1 + k3 * sv), dv * (k2 + k3 * su)};
    return n;
}
// Gradient noise, about -1..1. In the third direction it repeats after pz cells,
// which makes the videos loop without a seam.
static inline float grad(uint32_t h, float x, float y, float z) {
    return ((int)(h & 1023) - 511.5f) * (1.f / 512) * x + ((int)((h >> 10) & 1023) - 511.5f) * (1.f / 512) * y + ((int)((h >> 20) & 1023) - 511.5f) * (1.f / 512) * z;
}
static inline float noise3(float x, float y, float z, int pz, int seed) {
    float fx = floorf(x), fy = floorf(y), fz = floorf(z), u = x - fx, v = y - fy, w = z - fz;
    int i = (int)fx, j = (int)fy, k = (int)fz, k0 = ((k % pz) + pz) % pz, k1 = (k0 + 1) % pz;
    k0 += seed * 1009; k1 += seed * 1009;
    float su = u * u * u * (u * (u * 6 - 15) + 10), sv = v * v * v * (v * (v * 6 - 15) + 10), sw = w * w * w * (w * (w * 6 - 15) + 10);
    float a = mixf(mixf(grad(hash3(i, j, k0), u, v, w), grad(hash3(i + 1, j, k0), u - 1, v, w), su),
                   mixf(grad(hash3(i, j + 1, k0), u, v - 1, w), grad(hash3(i + 1, j + 1, k0), u - 1, v - 1, w), su), sv);
    float b = mixf(mixf(grad(hash3(i, j, k1), u, v, w - 1), grad(hash3(i + 1, j, k1), u - 1, v, w - 1), su),
                   mixf(grad(hash3(i, j + 1, k1), u, v - 1, w - 1), grad(hash3(i + 1, j + 1, k1), u - 1, v - 1, w - 1), su), sv);
    return mixf(a, b, sw) * 1.25f;
}
static inline float fbm3(float x, float y, float z, int pz, int oct, int seed) {
    float s = 0, a = .5f;
    for (int o = 0; o < oct; o++) { s += a * noise3(x, y, z, pz, seed + o); x = x * 2 + 17.1f; y = y * 2 + 9.3f; z *= 2; pz *= 2; a *= .5f; }
    return s;
}
static inline float n2(float x, float y, int seed) { return noise3(x, y, .5f, 1, seed); }
static inline float fbm2(float x, float y, int oct, int seed) { return fbm3(x, y, .5f, 1, oct, seed); }

// Pictures: linear light, three floats per pixel.
typedef struct { int w, h; C3* p; } Img;
static Img img(int w, int h) { Img i = {w, h, calloc((size_t)w * h, sizeof(C3))}; if (!i.p) exit(3); return i; }
static inline C3 sample(const Img* m, float x, float y) { // x, y in pixels of m
    x = clampf(x - .5f, 0, m->w - 1.001f); y = clampf(y - .5f, 0, m->h - 1.001f);
    int i = (int)x, j = (int)y; float u = x - i, v = y - j;
    const C3* a = m->p + (size_t)j * m->w + i; const C3* b = a + (j + 1 < m->h ? m->w : 0); int e = i + 1 < m->w;
    return mix3(mix3(a[0], a[e], u), mix3(b[0], b[e], u), v);
}
// Same, with smooth weights: hides the grid of a small picture.
static inline C3 sampleSoft(const Img* m, float x, float y) {
    x = clampf(x - .5f, 0, m->w - 1.001f); y = clampf(y - .5f, 0, m->h - 1.001f);
    int i = (int)x, j = (int)y; float u = x - i, v = y - j;
    float wu[4] = {(1-u)*(1-u)*(1-u)/6, (3*u*u*u-6*u*u+4)/6, (-3*u*u*u+3*u*u+3*u+1)/6, u*u*u/6};
    float wv[4] = {(1-v)*(1-v)*(1-v)/6, (3*v*v*v-6*v*v+4)/6, (-3*v*v*v+3*v*v+3*v+1)/6, v*v*v/6};
    C3 s = {0, 0, 0};
    for (int b = 0; b < 4; b++) for (int a = 0; a < 4; a++) {
        int xx = i + a - 1, yy = j + b - 1; xx = xx < 0 ? 0 : xx >= m->w ? m->w - 1 : xx; yy = yy < 0 ? 0 : yy >= m->h ? m->h - 1 : yy;
        s = add(s, mul(m->p[(size_t)yy * m->w + xx], wu[a] * wv[b]));
    }
    return s;
}
static uint8_t* outRow;
static inline float film(float x) { x = x < 0 ? 0 : x; return (x * (2.51f * x + .03f)) / (x * (2.43f * x + .59f) + .14f); }
static void emit(const Img* m, int useFilm) {
    #pragma omp parallel for
    for (int y = 0; y < m->h; y++) for (int x = 0; x < m->w; x++) {
        C3 c = m->p[(size_t)y * m->w + x]; float v[3] = {c.r, c.g, c.b};
        uint32_t h = hash3(x, y, 77);
        // A little fixed noise keeps smooth gradients from showing bands.
        float d = (unit(h) + unit(hash1(h + 5)) - 1) * .9f;
        for (int k = 0; k < 3; k++) {
            float q = useFilm ? sat(film(v[k])) : sat(v[k]);
            outRow[((size_t)y * m->w + x) * 3 + k] = (uint8_t)clampf(powf(q, 1 / 2.2f) * 255 + d + .5f, 0, 255);
        }
    }
    fwrite(outRow, 3, (size_t)m->w * m->h, stdout);
}
static Img half(const Img* m) {
    Img o = img(m->w / 2, m->h / 2);
    #pragma omp parallel for
    for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) {
        const C3 *a = m->p + (size_t)(2 * y) * m->w + 2 * x, *b = a + m->w;
        // Averaging after a soft limit keeps bright edges smooth.
        C3 s = {0, 0, 0}; const C3 q[4] = {a[0], a[1], b[0], b[1]}; float t = 0;
        for (int k = 0; k < 4; k++) { float w = 1 / (1 + q[k].r + q[k].g + q[k].b); s = add(s, mul(q[k], w)); t += w; }
        o.p[(size_t)y * o.w + x] = mul(s, 1 / t);
    }
    return o;
}

// ---------------------------------------------------------------- terrain
typedef struct { float (*height)(float, float, int); float cam, horizon, focal, nearD, farD; } View;
typedef struct { float* depth; int w, h; } Depth; // 0 = sky

static Depth march(const View* v, int w, int h) {
    Depth d = {calloc((size_t)w * h, 4), w, h};
    #pragma omp parallel for schedule(dynamic, 16)
    for (int x = 0; x < w; x++) {
        float sx = (x + .5f - w * .5f) / h / v->focal; // tangent of the horizontal angle
        float last = h, lastD = v->nearD;
        for (float t = v->nearD; t < v->farD; ) {
            float y = v->height(sx * t, t, t < 6 ? 11 : t < 16 ? 9 : 8);
            float py = (v->horizon - v->focal * (y - v->cam) / t) * h;
            if (py < last) {
                int from = (int)ceilf(py - .5f), to = (int)ceilf(last - .5f) - 1;
                if (from < 0) from = 0;
                for (int q = to; q >= from; q--) {
                    float k = last - py > 1e-3f ? (last - (q + .5f)) / (last - py) : 1;
                    d.depth[(size_t)q * w + x] = mixf(lastD, t, sat(k));
                }
                last = py;
                if (last <= 0) break;
            }
            lastD = t; t += t * .0011f + .0006f;
        }
    }
    return d;
}

// Alpine range: steep places get less small detail, like worn rock.
static float seedX = 0, seedZ = 0;
static float alps(float x, float z, int oct) {
    float valley = 1 - .80f * expf(-(x * x) / (1.1f + z * z * .035f)) * smooth(19, 3, z); // open the middle
    float px = (x + seedX) * .36f, pz = (z + seedZ) * .36f, a = 0, b = 1, dx = 0, dz = 0;
    for (int o = 0; o < oct; o++) {
        N3 n = slope(px, pz, 11 + o); dx += n.dx; dz += n.dy;
        a += b * n.v / (1 + dx * dx + dz * dz); b *= .5f;
        float qx = 1.6f * px - 1.2f * pz, qz = 1.2f * px + 1.6f * pz; px = qx; pz = qz;
    }
    return (a - .28f) * 2.9f * valley;
}
static C3 normalOf(const View* v, float x, float z, float e, int oct) {
    float hx = v->height(x - e, z, oct) - v->height(x + e, z, oct), hz = v->height(x, z - e, oct) - v->height(x, z + e, oct);
    float ny = 2 * e, l = 1 / sqrtf(hx * hx + hz * hz + ny * ny);
    return c3(hx * l, ny * l, hz * l);
}
static float shadow(const View* v, float x, float y, float z, C3 sun, int oct, float reach) {
    float s = 1, t = .02f;
    for (int i = 0; i < 44 && s > .01f && t < reach; i++) {
        float d = y + sun.g * t - v->height(x + sun.r * t, z + sun.b * t, oct);
        s = fminf(s, 9 * d / t); t += clampf(d * .6f, .02f, .5f);
    }
    s = sat(s); return s * s * (3 - 2 * s);
}
static C3 unitv(float x, float y, float z) { float l = 1 / sqrtf(x * x + y * y + z * z); return c3(x * l, y * l, z * l); }
static inline float dot3(C3 a, C3 b) { return a.r * b.r + a.g * b.g + a.b * b.b; }

typedef struct { C3 sun, sunCol, sky, rock, rock2, grass, snow; float snowLine, snowSoft; } Look;
static C3 shadeRock(const View* v, const Look* l, float x, float z, float t, int h) {
    float e = fmaxf(.0012f, .9f * t / (v->focal * h)); int oct = t < 5 ? 11 : t < 14 ? 10 : 9;
    float y = v->height(x, z, oct); C3 n = normalOf(v, x, z, e, oct), big = normalOf(v, x, z, .03f, 6);
    float grain = fbm2(x * 7, z * 7, 4, 40), band = n2(y * 9 + grain * 1.2f, x * .6f, 41);
    C3 c = mix3(l->rock, l->rock2, sat(.5f + .9f * band + .4f * grain));
    float flat = smooth(.60f, .86f, n.g);
    c = mix3(c, l->grass, flat * smooth(l->snowLine - .1f, l->snowLine - .75f, y + grain * .4f));
    float s = smooth(l->snowLine - l->snowSoft, l->snowLine + l->snowSoft, y + grain * .55f + (big.g - .7f) * .5f) * smooth(.42f, .66f, n.g + .15f * grain);
    c = mix3(c, l->snow, s);
    float sh = shadow(v, x, y + .004f, z, l->sun, 6, 7);
    float dif = sat(dot3(n, l->sun)) * sh, amb = .45f + .55f * n.g, bounce = sat(-n.r * l->sun.r - n.b * l->sun.b) * .25f;
    float occ = sat(.55f + 2.2f * (y - v->height(x, z, 3)) + .25f);
    C3 light = add(mul(l->sunCol, dif), mul(l->sky, (amb + bounce) * occ));
    return mulc(c, light);
}

// ---------------------------------------------------------------- still: mountains at sunset
static float cloudCover(float dx, float dy, float t, int pz, int seed) { // sky dome to a flat layer
    float k = 1 / (dy + .09f), x = dx * k, z = k;
    float w = fbm3(x * .7f + 3, z * .5f, t, pz, 3, seed + 9);
    return fbm3(x * .9f + w * .9f, z * .55f + w * .5f, t, pz, 6, seed);
}
static C3 sunsetSky(float dx, float dy, C3 sun, float clouds) {
    C3 d = unitv(dx, dy, 1); float s = sat(dot3(d, sun)), h = sat(dy * 1.55f);
    C3 low = hex(0xffb072), mid = hex(0xcf7089), top = hex(0x2f3f78);
    C3 c = h < .33f ? mix3(low, mid, smooth(0, .33f, h)) : mix3(mid, top, smooth(.33f, 1, h));
    c = add(c, mul(hex(0xffd9a0), .55f * powf(s, 14))); c = add(c, mul(hex(0xfff0cf), 1.8f * powf(s, 260)));
    c = add(c, mul(hex(0xfff6e4), 26 * smooth(.99982f, .99992f, s)));
    float cover = smooth(.02f, .34f, clouds) * smooth(-.01f, .09f, dy);
    C3 lit = add(mul(hex(0xff8f6b), .75f + 1.4f * powf(s, 5)), mul(hex(0x6b4a78), .25f));
    C3 dark = mix3(hex(0x5a4a7a), hex(0x3a3d6d), h);
    return mix3(c, mix3(lit, dark, smooth(.12f, .5f, clouds)), cover * .82f);
}
static void mountainsSunset(Img* o) {
    seedX = 41.3f; seedZ = 7.9f;
    View v = {alps, 1.05f, .56f, 1.25f, .5f, 34};
    Look l = {unitv(-.46f, .17f, .72f), mul(hex(0xffa266), 7.5f), mul(hex(0x7f86c4), .85f), hex(0x6d6064), hex(0x8b7a74), hex(0x5b6343), hex(0xf4f6ff), 1.10f, .22f};
    Depth d = march(&v, o->w, o->h);
    #pragma omp parallel for schedule(dynamic, 4)
    for (int y = 0; y < o->h; y++) for (int x = 0; x < o->w; x++) {
        float dx = (x + .5f - o->w * .5f) / o->h / v.focal, dy = (v.horizon - (y + .5f) / o->h) / v.focal, t = d.depth[(size_t)y * o->w + x];
        C3 c;
        if (t > 0) {
            c = shadeRock(&v, &l, dx * t, t, t, o->h);
            float s = sat(dot3(unitv(dx, dy, 1), l.sun)), up = v.cam + dy * t;
            C3 haze = mix3(mul(hex(0x9a86b4), .8f), hex(0xffb98a), sat(.25f + powf(s, 5)));
            float f = 1 - expf(-powf(t * .058f, 1.45f) * (1.1f + 1.2f * smooth(1.4f, -.2f, up)));
            c = mix3(c, haze, sat(f));
        } else c = sunsetSky(dx, dy, l.sun, cloudCover(dx, dy, .5f, 1, 60));
        o->p[(size_t)y * o->w + x] = c;
    }
    free(d.depth);
}

// ---------------------------------------------------------------- stars
static float starAt(float u, float v, float cell, float px, int seed, float keep, float* tint, float* phase) {
    int i = (int)floorf(u / cell), j = (int)floorf(v / cell); uint32_t h = hash3(i, j, seed);
    if (unit(h) > keep) return 0;
    float mag = powf(unit(hash1(h + 1)), 11), r = px * (.62f + 1.05f * mag);
    float cx = (i + .15f + .7f * unit(hash1(h + 2))) * cell - u, cy = (j + .15f + .7f * unit(hash1(h + 3))) * cell - v;
    *tint = unit(hash1(h + 4)); *phase = unit(hash1(h + 6));
    return (.09f + 2.8f * mag) * expf(-(cx * cx + cy * cy) / (r * r));
}
static C3 starColor(float tint) { return tint < .5f ? mix3(c3(.72f, .82f, 1.15f), c3(1, 1, 1), tint * 2) : mix3(c3(1, 1, 1), c3(1.15f, .86f, .66f), tint * 2 - 1); }

static void milkyWay(Img* o) {
    seedX = 116; seedZ = 93.1f;
    View v = {alps, .92f, .74f, 1.05f, .5f, 30};
    Look l = {unitv(.5f, .45f, .55f), mul(hex(0x8fa4d6), .22f), mul(hex(0x4a5f9b), .17f), hex(0x5a5a66), hex(0x74737c), hex(0x3c4436), hex(0xe8efff), 1.0f, .25f};
    Depth d = march(&v, o->w, o->h); float px = 1.35f / (o->h / (o->h >= 4000 ? 2.f : 1.f)) * (o->h >= 4000 ? 1 : 1);
    #pragma omp parallel for schedule(dynamic, 4)
    for (int y = 0; y < o->h; y++) for (int x = 0; x < o->w; x++) {
        float u = (x + .5f - o->w * .5f) / o->h, w = (y + .5f) / o->h, dy = v.horizon - w, t = d.depth[(size_t)y * o->w + x];
        // The band runs from the lower left to the upper right.
        float a = u * .56f + (.36f - w) * -.83f, b = u * .83f + (.36f - w) * .56f;
        float bend = a + .10f * b * b - .02f, n = fbm2(b * 2.2f, bend * 4.5f, 6, 70), n1 = fbm2(b * 5 + 4, bend * 9, 6, 80);
        float core = expf(-powf((bend + .05f * n) / .17f, 2)), dust = smooth(.02f, .42f, .55f * n1 + .62f * fbm2(b * 3.1f + 8, bend * 11, 6, 90) + .42f * expf(-powf((bend + .012f + .06f * n) / .042f, 2)) - .04f);
        C3 sky = mix3(hex(0x070b1c), hex(0x1b2c55), smooth(.62f, -.04f, dy)); sky = add(sky, mul(hex(0x5f86b8), .22f * expf(-dy * 9)));
        sky = add(sky, mul(hex(0xffb27a), .20f * expf(-sat(dy) * 13) * expf(-powf((u + .42f) / .45f, 2))));
        C3 glow = mix3(hex(0x7d8fd0), hex(0xf0c4a2), sat(expf(-powf(bend / .08f, 2)) * (.55f + .6f * expf(-powf((b + .18f) / .45f, 2)))));
        sky = add(sky, mul(glow, core * (.30f + .75f * sat(n + .35f)) * (1 - .86f * dust) * .72f));
        sky = add(sky, mul(hex(0xc05a86), .10f * core * sat(fbm2(b * 7, bend * 7, 4, 95) * 2 - .25f)));
        float tint, ph; C3 st = {0, 0, 0}; float dim = 1 - .75f * dust * core;
        float cells[4] = {.0065f, .011f, .019f, .055f}, keep[4] = {.22f + .60f * core, .42f + .35f * core, .5f, .42f}, gain[4] = {.55f, .8f, 1.1f, 2.6f};
        for (int k = 0; k < 4; k++) { float s = starAt(u + k * 3.7f, w + k * 1.3f, cells[k], px * (k == 3 ? 1.35f : 1), 200 + k, keep[k], &tint, &ph) * gain[k]; st = add(st, mul(starColor(tint), s)); }
        sky = add(sky, mul(st, dim * smooth(-.02f, .16f, dy)));
        C3 c = sky;
        if (t > 0) {
            c = shadeRock(&v, &l, u / v.focal * t, t, t, o->h);
            float f = 1 - expf(-powf(t * .075f, 1.5f)); C3 haze = add(mul(hex(0x3d5a8c), .42f), mul(hex(0xffb27a), .10f * expf(-powf((u + .42f) / .45f, 2))));
            c = mix3(c, haze, sat(f) * .8f);
        }
        o->p[(size_t)y * o->w + x] = c;
    }
    free(d.depth);
}

// ---------------------------------------------------------------- still: dunes
static float dunes(float x, float z, int oct) {
    float w = n2(x * .16f + 5, z * .16f, 301), q = n2(x * .30f, z * .22f + 7, 302);
    float s = 0, amp = .62f, f = .34f;
    for (int k = 0; k < 3; k++) {
        float p = (z * .93f + x * (k == 1 ? -.32f : .36f) + w * 2.1f + q * .55f + k * 3.7f) * f; p -= floorf(p);
        float up = p < .72f ? smooth(0, .72f, p) : 1 - smooth(.72f, 1, p) * .999f; // long windward side, short lee side
        s += amp * up * (.62f + .55f * n2(x * f * .5f + k * 9, z * f * .45f, 310 + k)); amp *= .40f; f *= 2.15f;
    }
    if (oct > 8) s += .0012f * sinf((z * 1.2f + x * .35f + n2(x * 1.1f, z * 1.1f, 320) * .55f) * 95);
    return s;
}
static void dunesStill(Img* o) {
    View v = {dunes, 1.55f, .40f, 1.35f, .9f, 46};
    C3 sun = unitv(-.80f, .30f, .42f);
    Depth d = march(&v, o->w, o->h);
    #pragma omp parallel for schedule(dynamic, 4)
    for (int y = 0; y < o->h; y++) for (int x = 0; x < o->w; x++) {
        float dx = (x + .5f - o->w * .5f) / o->h / v.focal, dy = (v.horizon - (y + .5f) / o->h) / v.focal, t = d.depth[(size_t)y * o->w + x];
        C3 dir = unitv(dx, dy, 1); float s = sat(dot3(dir, sun)), h = sat(dy * 2.6f);
        C3 sky = mix3(hex(0xf7d2a6), hex(0x6fa3c7), smooth(0, .9f, h)); sky = mix3(sky, hex(0x3f7fb0), smooth(.6f, 1.6f, dy * 2.6f));
        sky = add(sky, mul(hex(0xffd7a0), .5f * powf(s, 8)));
        C3 c = sky;
        if (t > 0) {
            float X = dx * t, e = fmaxf(.0022f, .9f * t / (v.focal * o->h)); int oct = t < 9 ? 11 : 8;
            C3 n = normalOf(&v, X, t, e, oct); float Y = dunes(X, t, 8), sh = shadow(&v, X, Y + .004f, t, sun, 8, 6);
            float grain = (unit(hash3((int)(X * 900), (int)(t * 900), 5)) - .5f) * .05f * smooth(5, 1, t);
            C3 sand = mix3(hex(0xd99a5b), hex(0xe9b67c), sat(.5f + .7f * n2(X * .7f, t * .7f, 330)));
            float dif = powf(sat(dot3(n, sun)), .85f) * sh;
            C3 light = add(mul(hex(0xffd3a0), 2.5f * dif), mul(hex(0x8fa6d8), .30f * (.4f + .6f * n.g))); light = add(light, mul(hex(0xffb380), .16f));
            c = mul(mulc(sand, light), 1 + grain);
            float f = 1 - expf(-powf(t * .040f, 1.6f)); c = mix3(c, mix3(hex(0xf4cfa8), hex(0xffe0b4), powf(s, 4)), sat(f) * .93f);
        }
        o->p[(size_t)y * o->w + x] = c;
    }
    free(d.depth);
}

// ---------------------------------------------------------------- waves: soft overlapping sheets
typedef struct { uint32_t back, back2, a[7], b[7]; float shade, light; } Palette;
static const Palette Dark = {0x060814, 0x0d1230, {0x141a4a, 0x1f2a78, 0x3a2f9c, 0x6a35b0, 0xa93aa4, 0xe0567f, 0xff9a62}, {0x0b1030, 0x101b56, 0x1a1c66, 0x2e1b72, 0x571f78, 0x8a2a6c, 0xc4485e}, .80f, .55f};
static const Palette Light = {0xf6f1ea, 0xe9eef7, {0xe3ecfa, 0xcfe0f8, 0xc4d2f7, 0xd6cbf3, 0xf0cfe4, 0xfcd9d0, 0xfff0d8}, {0xc7d9f2, 0xadc8ee, 0xa3b3ea, 0xb7a6e2, 0xdca9cb, 0xf2b7ab, 0xfbd6ad}, .30f, .35f};
static void waves(Img* o, const Palette* p, float t, int moving) {
    #pragma omp parallel for schedule(dynamic, 8)
    for (int y = 0; y < o->h; y++) {
        float v = (y + .5f) / o->h;
        for (int x = 0; x < o->w; x++) {
            float u = (x + .5f) / o->h; C3 c = mix3(hex(p->back), hex(p->back2), sat(v * .8f + u * .2f));
            for (int k = 0; k < 7; k++) {
                // An edge is a sum of slow sines; every one makes whole turns per loop.
                float q = k * 1.7f, base = .20f + .115f * k, T = moving ? t * TAU : 1.3f;
                float e = base + .115f * sinf(u * (1.55f + .13f * k) + q + T * (k & 1 ? 1 : -1)) + .062f * sinf(u * (2.9f - .16f * k) - q * 2.1f + T * (k % 3 == 0 ? 2 : -1)) + .022f * sinf(u * 5.3f + q * 3.3f + T * (k & 1 ? -2 : 1)) - .13f * (u - .9f) * (1 - k * .09f);
                float d = v - e, aa = 1.2f / o->h;
                float shadow = p->shade * expf(-sat(-d * 9) * 4.2f) * smooth(.0f, -.004f, d); // what the sheet throws on the ones behind
                c = mul(c, 1 - .62f * shadow);
                float in = smooth(-aa, aa, d); if (in <= 0) continue;
                float depth = 1 - expf(-d * 5.2f), side = .5f + .5f * sinf(u * 1.9f + q * 1.3f + T * (k & 1 ? 1 : -1));
                C3 s = mix3(hex(p->a[k]), hex(p->b[k]), sat(depth * (.75f + .45f * side)));
                s = add(s, mul(hex(p->a[k]), p->light * expf(-d * 60) * (.35f + .65f * side)));
                c = mix3(c, s, in);
            }
            o->p[(size_t)y * o->w + x] = c;
        }
    }
}

#include "scenes_live.h"

int main(int argc, char** argv) {
    if (argc < 7) { fprintf(stderr, "wallpapers <scene> <width> <height> <first> <count> <loop>\n"); return 2; }
    const char* s = argv[1]; W = atoi(argv[2]); H = atoi(argv[3]);
    int first = atoi(argv[4]), count = atoi(argv[5]), loop = atoi(argv[6]);
    outRow = malloc((size_t)W * H * 3);
    int still = !strcmp(s, "mountains") || !strcmp(s, "milkyway") || !strcmp(s, "dunes") || !strcmp(s, "waves-dark") || !strcmp(s, "waves-light") || !strcmp(s, "forest");
    if (still) { // drawn at double size, then halved
        Img big = img(W * 2, H * 2);
        if (!strcmp(s, "mountains")) mountainsSunset(&big);
        else if (!strcmp(s, "milkyway")) milkyWay(&big);
        else if (!strcmp(s, "dunes")) dunesStill(&big);
        else if (!strcmp(s, "waves-dark")) waves(&big, &Dark, 0, 0);
        else if (!strcmp(s, "waves-light")) waves(&big, &Light, 0, 0);
        else forestStill(&big);
        Img o = half(&big); emit(&o, strncmp(s, "waves", 5) != 0); return 0;
    }
    int twice = 0;
    Img o = img(W << twice, H << twice);
    for (int f = first; f < first + count; f++) { live(s, &o, (float)(f % loop) / loop); if (twice) { Img e = half(&o); emit(&e, 1); free(e.p); } else emit(&o, strcmp(s, "silk") != 0); }
    return 0;
}

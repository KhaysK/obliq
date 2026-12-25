// ---------------------------------------------------------------- pines
// Adds one tree to a coverage map (0..1). Sizes are in pixels.
static void pine(float* a, int w, int h, float x0, float base, float tall, uint32_t seed) {
    int top = (int)(base - tall * 1.02f), left = (int)(x0 - tall * .30f), right = (int)(x0 + tall * .30f), bottom = (int)(base + tall * .05f);
    float tiers = 9 + 7 * unit(hash1(seed + 1)), fat = .145f + .055f * unit(hash1(seed + 2)), lean = (unit(hash1(seed + 3)) - .5f) * .03f;
    for (int y = top < 0 ? 0 : top; y <= bottom && y < h; y++) for (int x = left < 0 ? 0 : left; x <= right && x < w; x++) {
        float v = (y - (base - tall)) / tall, dx = x + .5f - x0 - lean * tall * (1 - v), ax = fabsf(dx) / tall, side = dx > 0 ? 31.f : 0.f;
        float jag = n2(v * 34 + side, ax * 9, (int)(seed & 1023)) * .5f + n2(v * 90 + side, ax * 60, (int)(seed & 511) + 3) * .42f;
        float s = v - ax * .42f; // branches hang down
        float q = powf(sat(s), .55f) * tiers, saw = q - floorf(q);
        float half = fat * powf(sat(s), .86f) * (.42f + .58f * saw) * (1 + .62f * jag) + .0015f;
        if (v > .955f) half = fminf(half, .0f);
        float trunk = v > .02f && v < 1.05f ? .0065f + .009f * v : 0;
        float d = (fmaxf(half, trunk) - ax) * tall, c = sat(d + .5f);
        if (v < 0) c = 0;
        float* p = a + (size_t)y * w + x; if (c > *p) *p = c;
    }
}
typedef struct { float base, slopeA, freq, phase, size, vary, gap; int seed; } Row; // in picture heights
static float rowLine(const Row* r, float u) { return r->base + r->slopeA * (sinf(u * r->freq + r->phase) + .45f * sinf(u * r->freq * 2.3f + r->phase * 1.7f) + .5f * n2(u * 3.1f, r->phase, r->seed)); }
static float openFrom = 1, openTo = 0; // no trees between these two places
static float* pineRow(const Row* r, int w, int h) { // trees on a hill, with the ground below them
    float* a = calloc((size_t)w * h, 4); float step = r->gap * h; int n = (int)(w / step) + 4;
    // Trees go in bands so that the threads never write to one column.
    #pragma omp parallel for schedule(dynamic, 1)
    for (int part = 0; part < 16; part++) {
        int lo = w * part / 16, hi = w * (part + 1) / 16, pw = hi - lo; float* s = calloc((size_t)pw * h, 4);
        for (int i = -2; i < n; i++) {
            uint32_t k = hash3(i, r->seed, 9); float x = (i + .5f + .8f * (unit(k) - .5f)) * step, tall = r->size * h * (1 - r->vary + 2 * r->vary * powf(unit(hash1(k + 1)), 1.4f)) * (.72f + .5f * sat(.5f + n2(x / h * 2.2f, 3, r->seed + 5)));
            if (x / h > openFrom && x / h < openTo) continue;
            if (x + tall * .32f < lo || x - tall * .32f > hi) continue;
            pine(s, pw, h, x - lo, (rowLine(r, x / h) + .006f) * h, tall, hash1(k + 2));
        }
        for (int x = 0; x < pw; x++) { float g = rowLine(r, (lo + x + .5f) / h) * h; for (int y = 0; y < h; y++) { float c = fmaxf(s[(size_t)y * pw + x], sat(y + 1 - g)); a[(size_t)y * w + lo + x] = c; } }
        free(s);
    }
    return a;
}
static void forestStill(Img* o) {
    static const Row rows[8] = {{.40f, .035f, 1.7f, .3f, .060f, .35f, .0115f, 1}, {.47f, .040f, 1.5f, 2.1f, .085f, .35f, .016f, 2}, {.545f, .045f, 1.3f, 4.0f, .115f, .36f, .021f, 3}, {.63f, .045f, 1.25f, 5.3f, .155f, .38f, .028f, 4},
        {.73f, .045f, 1.1f, .9f, .21f, .40f, .038f, 5}, {.86f, .045f, 1.0f, 2.9f, .29f, .42f, .046f, 6}, {1.02f, .040f, .9f, 4.7f, .41f, .42f, .062f, 7}, {1.20f, .03f, .9f, 1.2f, .58f, .40f, .10f, 8}};
    C3 fogTop = hex(0xdfe6e4), fogLow = hex(0xb9c9c6), near = hex(0x0d1f1e), warm = hex(0xffe9c8);
    #pragma omp parallel for
    for (int y = 0; y < o->h; y++) for (int x = 0; x < o->w; x++) {
        float u = (x + .5f) / o->h, v = (y + .5f) / o->h; C3 c = mix3(hex(0xc3d3d6), fogTop, smooth(-.05f, .42f, v));
        c = mix3(c, warm, .75f * expf(-(powf((u - 1.28f) / .55f, 2) + powf((v - .20f) / .30f, 2)))); o->p[(size_t)y * o->w + x] = mul(c, .92f);
    }
    for (int k = 0; k < 8; k++) {
        float* a = pineRow(rows + k, o->w, o->h); float depth = powf(k / 7.f, .85f);
        #pragma omp parallel for
        for (int y = 0; y < o->h; y++) for (int x = 0; x < o->w; x++) {
            float u = (x + .5f) / o->h, v = (y + .5f) / o->h; size_t i = (size_t)y * o->w + x; C3 bg = o->p[i];
            float line = rowLine(rows + k, u), n = fbm2(u * 1.6f + k * 5, v * 4.2f + k * 3, 5, 500 + k);
            C3 fog = mix3(fogLow, warm, .55f * expf(-(powf((u - 1.28f) / .7f, 2) + powf((v - .30f) / .5f, 2))));
            float f = sat(.80f - .74f * depth + (1 - .55f * depth) * smooth(line - rows[k].size * .85f, line + .05f, v + .06f * n) * .72f);
            C3 tree = mix3(mix3(hex(0x2f5450), near, depth), fog, f);
            bg = mix3(bg, tree, a[i]);
            // Mist lies in front of the row, thicker near its feet.
            float m = (1 - .55f * depth) * .80f * smooth(line - rows[k].size * .55f, line + .03f, v) * sat(.55f + 1.1f * n);
            o->p[i] = mix3(bg, fog, m);
        }
        free(a);
    }
}

// ---------------------------------------------------------------- live: northern lights over a lake
static float lakeAlps(float x, float z, int oct) {
    float shore = smooth(3.2f, 9.5f, z + .10f * x * x + .9f * n2(x * .5f, z * .3f, 610)); // the near part is a basin
    return mixf(-.25f, alps(x, z, oct) * .82f + .10f, shore);
}
typedef struct { Img up, down, sky; float *upSky, *downSky, *trees; } Night;
static void auroraSky(Img* s, float focal, float t) { // directions: x across, y up from the horizon
    #pragma omp parallel for schedule(dynamic, 4)
    for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w; x++) {
        float dy = (y + .5f) / s->h * .62f, dx = ((x + .5f) / s->w - .5f) * 1.9f / focal; C3 c = {0, 0, 0}; float jitter = unit(hash3(x, y, 3));
        for (int i = 0; i < 46; i++) {
            float a = (i + jitter) / 46, d = (1.0f + .62f * a) / (dy + .20f), px = dx * d, pz = d;
            float w = noise3(px * .55f + 3, pz * .42f, t * 2, 2, 700), w2 = noise3(px * 1.3f, pz * .9f + 5, t * 3, 3, 701);
            float f = noise3(px * .52f + w * 1.05f, pz * .95f + w * .7f + w2 * .22f, t * 2, 2, 702);
            float line = expf(-powf(f / .046f, 2)) + .07f * expf(-powf(f / .16f, 2)), rays = .42f + .95f * noise3(px * 7.5f + w * 5, pz * 7.5f, t * 5, 5, 703) + .4f * w2;
            float body = smooth(0, .05f, a) * expf(-a * 3.1f), amount = line * sat(rays) * body * smooth(.0f, .13f, dy) * sat(.74f + 1.1f * noise3(px * .42f + 8, pz * .35f, t * 2, 2, 704) + .35f * w);
            C3 col = mix3(hex(0x35ff9a), hex(0x2fd6d0), smooth(.05f, .35f, a)); col = mix3(col, hex(0xa04cff), smooth(.30f, .85f, a));
            c = add(c, mul(col, amount));
        }
        s->p[(size_t)y * s->w + x] = mul(c, .36f);
    }
}
static C3 auroraAt(const Img* s, float focal, float dx, float dy) { return dy <= 0 ? c3(0, 0, 0) : sampleSoft(s, (dx * focal / 1.9f + .5f) * s->w, dy / .62f * s->h); }
static C3 nightSky(float dx, float dy, float t, float px, int stars) {
    C3 c = mix3(hex(0x14324a), hex(0x050a1c), smooth(0, .42f, dy)); c = add(c, mul(hex(0x2f7a78), .16f * expf(-sat(dy) * 11)));
    if (!stars || dy < 0) return c;
    float tint, ph; const float cells[3] = {.0105f, .021f, .060f}, keep[3] = {.33f, .40f, .40f}, gain[3] = {.55f, 1.0f, 2.2f};
    for (int k = 0; k < 3; k++) {
        float s = starAt(dx + k * 3.7f, dy + k * 1.3f, cells[k], px * (k == 2 ? 1.25f : 1), 800 + k, keep[k], &tint, &ph) * gain[k];
        s *= 1 + .38f * sinf(TAU * (t * (2 + (int)(ph * 5)) + ph)); c = add(c, mul(starColor(tint), s * smooth(0, .14f, dy)));
    }
    return c;
}
static C3 landLight(const Night* n, size_t i, float dx, float focal, const C3* land) { // the lights also colour the snow
    C3 a = auroraAt(&n->sky, focal, dx * .6f, .30f); return add(land[i], mul(mulc(land[i], add(a, c3(.05f, .12f, .13f))), 1.7f));
}
static void auroraLive(Img* o, float t) {
    static Night n; static View v = {lakeAlps, .30f, .635f, 1.0f, .6f, 40}; const float water = 0; int w = o->w, h = o->h;
    if (!n.up.p) {
        seedX = 63.7f; seedZ = 21.4f; n.up = img(w, h); n.down = img(w, h); n.sky = img(480, 150); n.upSky = calloc((size_t)w * h, 4); n.downSky = calloc((size_t)w * h, 4);
        Look l = {unitv(-.5f, .55f, -.25f), mul(hex(0x9fd8e0), .36f), mul(hex(0x4f9aa0), .24f), hex(0x4c525c), hex(0x686e78), hex(0x2b3a34), hex(0xf0f8ff), .42f, .30f};
        int S = 2; View vu = v, vd = v; vd.cam = 2 * water - v.cam; // the mirror image is seen from under the water
        for (int pass = 0; pass < 2; pass++) {
            View q = pass ? vd : vu; Depth d = march(&q, w * S, h * S); Img* out = pass ? &n.down : &n.up; float* sk = pass ? n.downSky : n.upSky;
            #pragma omp parallel for schedule(dynamic, 4)
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
                C3 sum = {0, 0, 0}; float open = 0;
                for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) {
                    float fx = (x * S + i + .5f) / S, fy = (y * S + j + .5f) / S, dx = (fx - w * .5f) / h / v.focal, dy = (v.horizon - fy / h) / v.focal, z = d.depth[(size_t)(y * S + j) * w * S + x * S + i];
                    if (z <= 0 || q.cam + dy * z < water - .002f) { open += 1; continue; }
                    C3 c = shadeRock(&q, &l, dx * z, z, z, h * S); float f = 1 - expf(-powf(z * .055f, 1.6f)); sum = add(sum, mix3(c, mul(hex(0x2b6470), .34f), sat(f) * .85f));
                }
                float k = 1.f / (S * S); out->p[(size_t)y * w + x] = mul(sum, k); sk[(size_t)y * w + x] = open * k;
            }
            free(d.depth);
        }
        static const Row shore = {1.045f, .030f, 1.9f, 2.6f, .36f, .42f, .060f, 71}; openFrom = .46f; openTo = 1.36f; n.trees = pineRow(&shore, w, h); openTo = 0;
    }
    auroraSky(&n.sky, v.focal, t);
    static Img top; if (!top.p) top = img(w, h);
    #pragma omp parallel for schedule(dynamic, 8)
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float dx = (x + .5f - w * .5f) / h / v.focal, dy = (v.horizon - (y + .5f) / h) / v.focal; size_t i = (size_t)y * w + x;
        C3 c;
        if (dy > -.004f) {
            C3 a = auroraAt(&n.sky, v.focal, dx, dy), s = add(nightSky(dx, dy, t, .95f / h, 1), a);
            c = add(mul(s, n.upSky[i]), landLight(&n, i, dx, v.focal, n.up.p));
        } else {
            float d = (v.cam - water) / -dy, X = dx * d, Z = d, far = smooth(14, 1.2f, d);
            float r1 = noise3(X * 5, Z * 2.6f, t * 6, 6, 900), r2 = noise3(X * 13 + r1, Z * 7, t * 12, 12, 901), r3 = noise3(X * .9f, Z * .5f, t * 2, 2, 902);
            float calm = .35f + .65f * smooth(-.25f, .35f, r3), k = (.0045f + .020f * far) * calm;
            float ry = -dy + k * (r1 + .5f * r2) + .004f, rx = dx + k * .45f * (r2 + .4f * r1);
            float sx = rx * v.focal * h + w * .5f, sy = (v.horizon - ry * v.focal) * h;
            int ix = (int)clampf(sx, 0, w - 1), iy = (int)clampf(sy, 0, h - 1); size_t q = (size_t)iy * w + ix;
            C3 m = sample(&n.down, sx, sy); C3 s = add(nightSky(rx, ry, t, 1.6f / h, 0), auroraAt(&n.sky, v.focal, rx, ry));
            c = add(mul(s, n.downSky[q]), mul(m, 1.25f)); float fres = .30f + .62f * powf(1 - sat(-dy * 1.15f), 3);
            c = add(mul(c, fres), mul(hex(0x06202a), .55f));
            if (n.upSky[i] < 1) c = add(mul(c, n.upSky[i]), landLight(&n, i, dx, v.focal, n.up.p));
        }
        o->p[i] = mix3(c, hex(0x03090d), n.trees[i]);
    }
}

// ---------------------------------------------------------------- live: mountains in the mist
static void mistLive(Img* o, float t) {
    static View v = {alps, 1.32f, .40f, 1.30f, .5f, 34}; static Img base; static float* depth; int w = o->w, h = o->h; enum { S = 40 };
    static Look l; static C3* vol; static const int fw = 240, fh = 135;
    if (!base.p) {
        seedX = 17.8f; seedZ = 53.1f; base = img(w, h); vol = malloc(sizeof(C3) * fw * fh * S);
        Look k = {unitv(.52f, .20f, .60f), mul(hex(0xffc58a), 5.0f), mul(hex(0x8fb0d6), .80f), hex(0x5d6068), hex(0x7b7a78), hex(0x4e6444), hex(0xf6f9ff), 1.35f, .25f}; l = k;
        Depth d = march(&v, w * 2, h * 2); depth = calloc((size_t)w * h * 4, 4);
        #pragma omp parallel for schedule(dynamic, 4)
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            C3 s = {0, 0, 0}; float cover = 0;
            for (int q = 0; q < 4; q++) {
                int X = x * 2 + (q & 1), Y = y * 2 + (q >> 1); float z = d.depth[(size_t)Y * w * 2 + X], dx = (X + .5f - w) / (2 * h) / v.focal; depth[((size_t)y * w + x) * 4 + q] = z;
                if (z > 0) { s = add(s, shadeRock(&v, &l, dx * z, z, z, h * 2)); cover++; }
            }
            base.p[(size_t)y * w + x] = cover ? mul(s, 1 / cover) : s;
        }
        free(d.depth);
    }
    // The mist: light and cover gathered along each ray, kept for S distances.
    #pragma omp parallel for schedule(dynamic, 2)
    for (int y = 0; y < fh; y++) for (int x = 0; x < fw; x++) {
        float dx = ((x + .5f) / fw - .5f) * w / h / v.focal, dy = (v.horizon - (y + .5f) / fh) / v.focal, sun = sat(dot3(unitv(dx, dy, 1), l.sun)); float tr = 1, lit = 0, last = 0;
        for (int i = 0; i < S; i++) {
            float z = .5f * powf(60.f, (i + 1.f) / S), m = (z + last) * .5f, step = z - last; last = z;
            float X = dx * m, Y = v.cam + dy * m, Z = m;
            float n = fbm3(X * .75f + 2, Z * .55f, t * 2 + Y * 1.4f, 2, 4, 1000) + .5f * noise3(X * .22f, Z * .20f + 4, t, 1, 1010);
            float top = .70f + .42f * n + .012f * Z, body = smooth(top + .22f, top - .25f, Y) * sat(.80f + 1.2f * n), thin = .020f * expf(-sat(Y) * .7f);
            float k = expf(-(body * 1.9f + thin) * step), glow = .55f + .45f * smooth(-.2f, .55f, Y + .5f * n); lit += tr * (1 - k) * glow; tr *= k;
            vol[((size_t)y * fw + x) * S + i] = c3(lit, tr, powf(sun, 6));
        }
    }
    #pragma omp parallel for schedule(dynamic, 4)
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float dx = (x + .5f - w * .5f) / h / v.focal, dy = (v.horizon - (y + .5f) / h) / v.focal; size_t p = (size_t)y * w + x; C3 out = {0, 0, 0};
        float gx = clampf((x + .5f) / w * fw - .5f, 0, fw - 1.001f), gy = clampf((y + .5f) / h * fh - .5f, 0, fh - 1.001f); int ix = (int)gx, iy = (int)gy; gx -= ix; gy -= iy;
        const C3 *A = vol + ((size_t)iy * fw + ix) * S, *B = A + S, *C = A + (size_t)fw * S, *D = C + S; C3 sky = {0, 0, 0}; int skyDone = 0;
        for (int q = 0; q < 4; q++) {
            float z = depth[p * 4 + q]; C3 c;
            if (q && z == depth[p * 4]) { out = add(out, mul(out, 1.f / q)); continue; }
            if (z > 0) c = base.p[p];
            else {
                if (!skyDone) {
                    float s = sat(dot3(unitv(dx, dy, 1), l.sun)), a = sat(dy * 2.3f); sky = mix3(hex(0xffd9ae), hex(0x9cbcd8), smooth(0, .45f, a)); sky = mix3(sky, hex(0x5f8fc0), smooth(.4f, 1, a));
                    float cl = cloudCover(dx, dy, t, 1, 1040); sky = mix3(sky, mix3(hex(0xfff0dc), hex(0xd6b8b4), smooth(.1f, .5f, cl)), .62f * smooth(.02f, .36f, cl) * smooth(0, .12f, dy));
                    sky = add(sky, mul(hex(0xffd294), .75f * powf(s, 10))); sky = add(sky, mul(hex(0xfff1d6), 2.6f * powf(s, 420))); skyDone = 1;
                }
                c = sky;
            }
            float zz = z > 0 ? z : 29.9f, f = clampf(logf(fmaxf(zz, .5f) / .5f) / logf(60.f) * S - 1, 0, S - 1.001f); int k = (int)f; f -= k;
            #define PICK(m) mix3(mix3(mix3(A[k], A[k + 1], f), mix3(B[k], B[k + 1], f), gx), mix3(mix3(C[k], C[k + 1], f), mix3(D[k], D[k + 1], f), gx), gy)
            C3 g = PICK(0); C3 col = mix3(hex(0xb9cbe2), hex(0xffd7a8), sat(.22f + .95f * g.b)); c = add(mul(c, g.g), mul(col, g.r * 1.02f));
            out = add(out, c);
        }
        o->p[p] = mul(out, .25f);
    }
}

// ---------------------------------------------------------------- live: sea at sunset
static void seaLive(Img* o, float t) {
    enum { N = 34 }; static float kx[N], kz[N], amp[N], ph[N]; static int turns[N]; static Img up; int w = o->w, h = o->h;
    const float cam = 1.7f, horizon = .45f, focal = 1.15f, seconds = 14; C3 sun = unitv(.20f, .055f, 1);
    if (!amp[0]) for (int i = 0; i < N; i++) {
        float len = 7.5f * powf(.880f, i), k = TAU / len, a = (unit(hash1(i * 7 + 1)) - .5f) * (1.5f + i * .06f) + .45f; ph[i] = TAU * unit(hash1(i * 7 + 2));
        kx[i] = k * sinf(a); kz[i] = k * cosf(a); amp[i] = .0082f * len * (.7f + .6f * unit(hash1(i * 7 + 3))) * (i < 8 ? 1 : 1 - .024f * (i - 8));
        turns[i] = (int)(sqrtf(9.8f * k * .55f) * seconds / TAU + .5f); if (turns[i] < 1) turns[i] = 1;
    }
    if (!up.p) up = img(w / 2, (int)(h * horizon / 2) + 2);
    #pragma omp parallel for schedule(dynamic, 4)
    for (int y = 0; y < up.h; y++) for (int x = 0; x < up.w; x++) {
        float dx = (x * 2 + 1 - w * .5f) / h / focal, dy = (horizon - (y * 2 + 1.f) / h) / focal; up.p[(size_t)y * up.w + x] = sunsetSky(dx, dy, sun, cloudCover(dx, dy, t, 1, 60) + .03f);
    }
    #pragma omp parallel for schedule(dynamic, 4)
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float dx = (x + .5f - w * .5f) / h / focal, dy = (horizon - (y + .5f) / h) / focal; C3 c;
        C3 sky = sampleSoft(&up, (x + .5f) * .5f, (y + .5f) * .5f);
        { float s = dot3(unitv(dx, dy, 1), sun); if (s > .9994f) sky = add(sky, mul(hex(0xfff6e4), 20 * smooth(.99968f, .99980f, s) * smooth(-.002f, .002f, dy))); }
        if (dy > .0005f) c = sky;
        else {
            float d = cam / fmaxf(-dy, .0016f), X = dx * d, Z = d, foot = d / (focal * h), long_ = foot * d / cam, sx = 0, sz = 0, lost = 0, crest = 0;
            for (int i = 0; i < N; i++) {
                float g = kz[i] * long_, g2 = kx[i] * foot, keep = expf(-.60f * (g * g + g2 * g2)), a = kx[i] * X + kz[i] * Z + ph[i] - TAU * turns[i] * t, s = sinf(a), e = cosf(a);
                float q = amp[i] * keep * (1 + .55f * s); sx += q * kx[i] * e; sz += q * kz[i] * e; crest += q * s; float r = amp[i] * (1 - keep); lost += r * r * (kx[i] * kx[i] + kz[i] * kz[i]);
            }
            float rough = sqrtf(lost) * .5f; C3 n = unitv(-sx, 1, -sz), e = unitv(dx, dy, 1); float en = dot3(e, n); if (en > -.01f) en = -.01f;
            C3 r = unitv(e.r - 2 * en * n.r, sqrtf(powf(e.g - 2 * en * n.g, 2) + .0016f) + rough * .55f, e.b - 2 * en * n.b); float fr = .025f + .80f * powf(1 - sat(sqrtf(en * en + .006f) + rough * .35f), 5);
            float ry = r.g / r.b, rx = r.r / r.b, sd = sat(dot3(r, sun)); float hh = sat(ry * 1.2f);
            C3 rs = hh < .33f ? mix3(hex(0xf7a271), hex(0xa8688c), smooth(0, .26f, hh)) : mix3(hex(0xa8688c), hex(0x3b4a86), smooth(.30f, .9f, hh)); (void)rx;
            rs = add(rs, mul(hex(0xffd9a0), .30f * powf(sd, 20))); float pw = 1400 / (1 + 220 * rough);
            rs = add(rs, mul(hex(0xffd096), 15.f / (1 + 30 * rough) * powf(sd, pw)));
            C3 deep = add(hex(0x141f3d), mul(hex(0x2b5f78), .40f * sat(.3f + crest * 5))); c = mix3(deep, rs, fr);
            float haze = 1 - expf(-powf(d * .012f, 1.3f)); C3 hz = sampleSoft(&up, (x + .5f) * .5f, (horizon - .012f) * h * .5f); c = mix3(c, mul(hz, .92f), haze * .8f);
        }
        o->p[(size_t)y * w + x] = c;
    }
}

// ---------------------------------------------------------------- live: a warm house in the snow
static float boxIn(float x, float y, float x0, float y0, float x1, float y1) { return x > x0 && x < x1 && y > y0 && y < y1; }
static C3 cabin(float x, float y, float* cover, float* glow) { // local units: the wall is 1 wide, ground at y = 0, up is positive
    C3 c = {0, 0, 0}; *cover = 0; *glow = 0; C3 wood = hex(0x7a4f3a), roofSnow = hex(0xc9d8f2);
    float roof = .98f - fabsf(x - .5f) * .92f, thick = .085f + .018f * sinf(x * 9 + 1);
    if (boxIn(x, y, .73f, .62f, .85f, 1.02f)) { c = mix3(hex(0x2c2023), hex(0x4a3430), .5f + .5f * sinf(y * 90)); *cover = 1; }
    if (boxIn(x, y, .70f, 1.02f, .88f, 1.07f + .012f * sinf(x * 40))) { c = roofSnow; *cover = 1; }
    if (x > 0 && x < 1 && y > -.05f && y < roof) { float log_ = y * 11 - floorf(y * 11); c = mul(wood, .55f + .55f * smooth(0, .35f, log_) - .25f * smooth(.75f, 1, log_)); *cover = 1; }
    if (x > -.16f && x < 1.16f && y > roof - .02f && y < roof + thick) { c = mix3(mul(roofSnow, .55f), roofSnow, smooth(roof, roof + thick, y)); *cover = 1; }
    const float win[3][4] = {{.10f, .17f, .32f, .40f}, {.68f, .17f, .90f, .40f}, {.42f, .60f, .58f, .75f}};
    for (int k = 0; k < 3; k++) if (boxIn(x, y, win[k][0] - .02f, win[k][1] - .025f, win[k][2] + .02f, win[k][3] + .02f)) {
        float u = (x - win[k][0]) / (win[k][2] - win[k][0]), v = (y - win[k][1]) / (win[k][3] - win[k][1]); int bar = fabsf(u - .5f) < .045f || fabsf(v - .5f) < .045f || u < 0 || u > 1 || v < 0 || v > 1;
        if (bar) { c = hex(0x241816); if (v < 0) c = roofSnow; } else { *glow = .75f + .5f * (1 - v) * (1 - .5f * fabsf(u - .5f)); c = c3(0, 0, 0); }
        *cover = 1;
    }
    if (boxIn(x, y, .42f, -.05f, .58f, .36f)) { float p = (x - .42f) / .16f; c = mul(hex(0x5a2f22), .7f + .3f * sinf(p * 25)); if (boxIn(x, y, .46f, .22f, .54f, .31f)) { *glow = .8f; c = c3(0, 0, 0); } *cover = 1; }
    return c;
}
static void snowLive(Img* o, float t) {
    static Img base, warm; int w = o->w, h = o->h; const float cx = 1.12f, cw = .215f, ground = .765f; // in picture heights
    if (!base.p) {
        int W2 = w * 2, H2 = h * 2; Img b = img(W2, H2), g = img(W2, H2);
        #pragma omp parallel for schedule(dynamic, 8)
        for (int y = 0; y < H2; y++) for (int x = 0; x < W2; x++) {
            float u = (x + .5f) / H2, v = (y + .5f) / H2, mx = u - .40f, my = v - .205f, m = sqrtf(mx * mx + my * my), tint, ph; C3 c = mix3(hex(0x0b1533), hex(0x4a6697), smooth(-.05f, .62f, v));
            c = add(c, mul(hex(0x9db8e8), .34f * expf(-m * 5.5f) + .22f * expf(-m * 18)));
            float s = starAt(u, v, .024f, 1.7f / H2, 1100, .5f, &tint, &ph) + 1.2f * starAt(u + 3, v, .075f, 2.2f / H2, 1101, .5f, &tint, &ph); c = add(c, mul(starColor(tint), s * smooth(.42f, .10f, v) * smooth(.04f, .16f, m)));
            float disc = smooth(.0425f + .8f / H2, .0425f - .8f / H2, m); c = mix3(c, mul(hex(0xfff6e0), 1.25f * (.86f + .2f * fbm2(mx * 30, my * 30, 4, 1102))), disc); b.p[(size_t)y * W2 + x] = c;
        }
        static const Row rows[5] = {{.545f, .038f, 1.9f, .4f, .070f, .35f, .0125f, 21}, {.61f, .036f, 1.6f, 2.4f, .110f, .38f, .019f, 22}, {.675f, .030f, 1.4f, 4.4f, .165f, .40f, .029f, 23}, {.735f, .020f, 1.3f, .7f, .25f, .42f, .058f, 24}, {.83f, .028f, 1.15f, 3.3f, .0f, .0f, .5f, 25}};
        const uint32_t col[5] = {0x45608f, 0x304a78, 0x1f3560, 0x142549, 0}, snow[5] = {0x6d89b8, 0x7391c4, 0x7c9bd0, 0x86a6dc, 0x92b0e4};
        for (int k = 0; k < 5; k++) {
            if (k == 4) // the house stands behind the last drift
                #pragma omp parallel for schedule(dynamic, 8)
                for (int y = 0; y < H2; y++) for (int x = 0; x < W2; x++) {
                    float u = (x + .5f) / H2, v = (y + .5f) / H2, lx = (u - cx) / cw, ly = (ground + .045f - v) / cw, cover, glow; if (lx < -.3f || lx > 1.3f || ly < -.4f || ly > 1.3f) continue;
                    C3 c = cabin(lx, ly, &cover, &glow); if (cover > 0) { b.p[(size_t)y * W2 + x] = mul(c, .62f); g.p[(size_t)y * W2 + x] = mul(hex(0xffb04a), glow * 2.6f); }
                }
            Row r = rows[k]; float* a;
            if (k == 4) { a = calloc((size_t)W2 * H2, 4);
                #pragma omp parallel for
                for (int y = 0; y < H2; y++) for (int x = 0; x < W2; x++) a[(size_t)y * W2 + x] = sat(y + 1 - rowLine(&r, (x + .5f) / H2) * H2);
            } else a = pineRow(&r, W2, H2);
            #pragma omp parallel for schedule(dynamic, 8)
            for (int y = 0; y < H2; y++) for (int x = 0; x < W2; x++) {
                float u = (x + .5f) / H2, v = (y + .5f) / H2, line = rowLine(&r, u), d = v - line, n = fbm2(u * 4, v * 9, 4, 1110 + k); size_t i = (size_t)y * W2 + x;
                C3 land = mix3(hex(snow[k]), mul(hex(snow[k]), .50f), smooth(0, .16f, d + .03f * n)); land = add(land, mul(hex(0xb8d0ff), .20f * expf(-sat(d) * 70)));
                C3 tree = k < 4 ? hex(col[k]) : land; if (k < 4) { float cap = sat(n2(u * 260, v * 200, 1120 + k) * 2.0f - .25f + .2f * n); tree = mix3(tree, hex(snow[k]), cap * (.22f + .10f * k)); }
                float isLand = smooth(-.5f / H2, .5f / H2, d); C3 c = mix3(tree, land, isLand);
                if (k == 4) { float lx = (u - cx) / cw, below = sat(d / .16f); float spill = 0; const float px[2] = {.21f, .79f}; for (int q = 0; q < 2; q++) spill += expf(-powf((lx - px[q] - (px[q] - .5f) * below * 1.1f) / (.17f + .75f * below), 2)); g.p[i] = add(mul(g.p[i], 1 - a[i]), mul(hex(0xff9a3c), a[i] * spill * .50f * expf(-below * 3.4f) * smooth(-.002f, .012f, d))); }
                b.p[i] = mix3(b.p[i], c, a[i]); float mist = (.42f - .08f * k) * smooth(line - r.size * .7f - .02f, line + .02f, v) * sat(.6f + n); if (k < 4) b.p[i] = mix3(b.p[i], hex(0x5f7cae), mist);
            }
            free(a);
        }
        static const Row front = {1.10f, .03f, 1.5f, 4.9f, .52f, .35f, .13f, 27}; openFrom = .30f; openTo = 1.60f; float* f = pineRow(&front, W2, H2); openTo = 0;
        #pragma omp parallel for
        for (int y = 0; y < H2; y++) for (int x = 0; x < W2; x++) { // frame the view: tall trees at the sides only
            float u = (x + .5f) / H2, v = (y + .5f) / H2; size_t i = (size_t)y * W2 + x; float a = f[i];
            float cap = sat(n2(u * 120, v * 90, 1130) * 2.1f - .35f); C3 c = mix3(hex(0x0a1430), hex(0x6f8cc4), cap * .42f); b.p[i] = mix3(b.p[i], c, a); g.p[i] = mul(g.p[i], 1 - a);
        }
        free(f); base = half(&b); Img g1 = half(&g); free(b.p); free(g.p);
        // Glow around the windows, blurred at a quarter of the size.
        Img q = img(w / 4, h / 4), z = img(w / 4, h / 4); for (int y = 0; y < q.h; y++) for (int x = 0; x < q.w; x++) { C3 s = {0, 0, 0}; for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) s = add(s, g1.p[(size_t)(y * 4 + j) * w + x * 4 + i]); q.p[(size_t)y * q.w + x] = mul(s, 1 / 16.f); }
        for (int pass = 0; pass < 6; pass++) { int R = (pass / 2 + 1) * h / 170; Img *a = pass & 1 ? &z : &q, *b2 = pass & 1 ? &q : &z; int horizontal = !(pass & 1);
            #pragma omp parallel for
            for (int y = 0; y < q.h; y++) for (int x = 0; x < q.w; x++) { C3 s = {0, 0, 0}; for (int k = -R; k <= R; k++) { int X = horizontal ? x + k : x, Y = horizontal ? y : y + k; X = X < 0 ? 0 : X >= q.w ? q.w - 1 : X; Y = Y < 0 ? 0 : Y >= q.h ? q.h - 1 : Y; s = add(s, a->p[(size_t)Y * q.w + X]); } b2->p[(size_t)y * q.w + x] = mul(s, 1.f / (2 * R + 1)); } }
        warm = img(w, h);
        #pragma omp parallel for
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) warm.p[(size_t)y * w + x] = add(g1.p[(size_t)y * w + x], mul(sampleSoft(&q, (x + .5f) / 4, (y + .5f) / 4), .55f));
        free(g1.p); free(q.p); free(z.p);
    }
    float fire = 1 + .045f * sinf(TAU * t * 7) + .035f * sinf(TAU * t * 11 + 1) + .03f * sinf(TAU * t * 17 + 2);
    float sx = cx + .79f * cw, sy = ground + .045f - 1.08f * cw; // the chimney
    #pragma omp parallel for schedule(dynamic, 8)
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        size_t i = (size_t)y * w + x; float u = (x + .5f) / h, v = (y + .5f) / h; C3 c = add(base.p[i], mul(warm.p[i], fire));
        float up = sy - v; if (up > -.004f && up < .42f) {
            float bend = sx + .30f * up * up * 3 + .035f * sinf(up * 14 - TAU * t * 3) * smooth(0, .2f, up), wide = .0075f + .16f * up, a = (u - bend) / wide;
            if (fabsf(a) < 2.4f) { float n = fbm3(a * 1.1f + 4, up * 11, 0, 1, 1, 1139) * 0 + fbm3((u - bend) * 24, up * 15 - t * 16, .5f, 1, 1, 1140) * 0 + .5f * noise3((u - bend) * 22, .5f, (up * 11 - t * 6) + 60, 6, 1141) + .3f * noise3((u - bend) * 46, .5f, (up * 23 - t * 12) + 120, 12, 1142);
                float s = expf(-a * a * 1.6f) * sat(.62f + 1.5f * n) * smooth(-.004f, .012f, up) * smooth(.42f, .10f, up) * .62f; c = mix3(c, hex(0xa9bde4), s); } }
        o->p[i] = c;
    }
    // Snowflakes: each falls a whole number of screens per loop.
    #pragma omp parallel for schedule(static)
    for (int part = 0; part < 32; part++) {
        int lo = h * part / 32, hi = h * (part + 1) / 32;
        for (int k = 0; k < 5; k++) {
            static const int count[5] = {900, 520, 260, 90, 26}, falls[5] = {1, 1, 2, 3, 4}; static const float size[5] = {.00085f, .00125f, .0019f, .0036f, .0085f}, bright[5] = {.34f, .5f, .66f, .52f, .20f};
            for (int i = 0; i < count[k]; i++) {
                uint32_t q = hash3(i, k, 1200); float tall = 1.10f, y0 = unit(q) * tall + falls[k] * t * tall; y0 = fmodf(y0, tall) - .05f; int turns = 1 + (int)(unit(hash1(q + 4)) * 3);
                float across = (float)w / h + .16f, drift = (k >= 2 ? 1 : 0) * t * across, x0 = fmodf(unit(hash1(q + 1)) * across + drift, across) - .08f + (.006f + .003f * k) * sinf(TAU * (turns * t + unit(hash1(q + 2))));
                float r = size[k] * (.7f + .6f * unit(hash1(q + 3))) * h, px = x0 * h, py = y0 * h, soft = k >= 3 ? r * .75f : .7f; int a = (int)(py - r - soft - 1), b = (int)(py + r + soft + 2); if (a < lo) a = lo; if (b > hi) b = hi;
                for (int y = a; y < b; y++) for (int x = (int)fmaxf(px - r - soft - 1, 0); x < px + r + soft + 2 && x < w; x++) { float dx = x + .5f - px, dy = y + .5f - py, d = sqrtf(dx * dx + dy * dy), c = smooth(r + soft, r - soft, d) * bright[k]; o->p[(size_t)y * w + x] = mix3(o->p[(size_t)y * w + x], hex(0xe6eeff), c); }
            }
        }
    }
}

// ---------------------------------------------------------------- live: the same waves, moving
static void silkLive(Img* o, float t) {
    const Palette* p = &Dark; int w = o->w, h = o->h; static C3 A[7], B[7], back, back2; static float *edge, *side; float T = t * TAU;
    if (!edge) { edge = malloc(sizeof(float) * w * 7); side = malloc(sizeof(float) * w * 7); for (int k = 0; k < 7; k++) { A[k] = hex(p->a[k]); B[k] = hex(p->b[k]); } back = hex(p->back); back2 = hex(p->back2); }
    for (int k = 0; k < 7; k++) for (int x = 0; x < w; x++) {
        float u = (x + .5f) / h, q = k * 1.7f, base = .20f + .115f * k; int s = k & 1 ? 1 : -1;
        edge[k * w + x] = base + .115f * sinf(u * (1.55f + .13f * k) + q + 1.3f + .55f * s * sinf(T + k)) + .062f * sinf(u * (2.9f - .16f * k) - q * 2.1f + 1.3f + T * -s) + .022f * sinf(u * 5.3f + q * 3.3f + 1.3f + T * s) - .13f * (u - .9f) * (1 - k * .09f);
        side[k * w + x] = .5f + .5f * sinf(u * 1.9f + q * 1.3f + 1.3f + T * s);
    }
    #pragma omp parallel for schedule(dynamic, 8)
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float v = (y + .5f) / h, u = (x + .5f) / h; C3 c = mix3(back, back2, sat(v * .8f + u * .2f));
        for (int k = 0; k < 7; k++) {
            float d = v - edge[k * w + x], aa = 1.0f / h; if (d < -.16f) continue;
            if (d < 0) c = mul(c, 1 - .62f * p->shade * expf(-sat(-d * 9) * 4.2f) * smooth(0, -.004f, d));
            float in = smooth(-aa, aa, d); if (in <= 0) continue; float sd = side[k * w + x], depth = 1 - expf(-d * 5.2f);
            C3 s = mix3(A[k], B[k], sat(depth * (.75f + .45f * sd))); if (d < .12f) s = add(s, mul(A[k], p->light * expf(-d * 60) * (.35f + .65f * sd))); c = mix3(c, s, in);
        }
        o->p[(size_t)y * w + x] = c;
    }
}

static void live(const char* s, Img* o, float t) {
    if (!strcmp(s, "aurora")) auroraLive(o, t);
    else if (!strcmp(s, "mist")) mistLive(o, t);
    else if (!strcmp(s, "sea")) seaLive(o, t);
    else if (!strcmp(s, "snow")) snowLive(o, t);
    else if (!strcmp(s, "silk")) silkLive(o, t);
    else { fprintf(stderr, "unknown scene %s\n", s); exit(2); }
}

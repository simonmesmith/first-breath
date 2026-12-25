// Each bell and its suspended filaments share a pulse.
// The other animals are offset in depth and phase to preserve parallax.

namespace sea {
float rises, turn;
V light;
const V amber(1, .234, .054), silk(.97, .75, .52), marine(.08, .5, .79);

void medusa(V pos, Mat mat, float size, int detail, int seed, V tint) {
    RNG r{U(327183 + seed * 6131)};
    float ph = TAU * (t * .6f + .075) + seed * 13.1f;
    float breathe = .5 + .5 * cosf(ph), spread = .92 - .195 * breathe;
    float h = .68f + .16 * breathe;
    float lean = .028 * sinf(ph);
    auto world = [&](V v) { return pos + mat * (v * size); };
    auto cap = [&](float x, float y, V &tex) {
        float a = x * TAU;
        float top = y * (PI * .565f);
        float folds = .5 - .5 * cosf(16 * a);
        float wave = .044f * cosf(a * 8 + .24 * sinf(ph)) * sq(y) + .039f * cosf(32 * a) * p8(y);
        float z = sinf(top) * (spread + .038f * sq(y) * cosf(ph - 3 * y)) *
                  (1 + .02 * sinf(5 * a + ph) + .026f * folds + .035f * p8(y) * cosf(32 * a));
        float f = h * cosf(top) + wave + .042 * sin(3 * a + ph) * y * y +
                  .054f * p4(y) * sinf(ph - PI * .6f);
        tex = V(cosf(a), y, sinf(a));
        return world(V(z * cosf(a) + lean * y, f, z * sinf(a)));
    };
    int n = detail == 2 ? 288 : detail ? 128 : 56;
    mesh.grid(n, n / 5, cap, {JELLY, tint, breathe, float(detail)});
    for (int k = 0; k < (detail == 2 ? 32 : 16); k++) {
        int steps = detail ? 29 : 12;
        V tmp;
        V prev = cap(k / 32.f, .13, tmp);
        for (int j = 1; j <= steps; j++) {
            float f = float(j) / steps;
            float a = k / (detail == 2 ? 32.f : 16.f) + .004 * sinf(f * 9 + ph + k);
            V p = cap(a, .13 + .87 * f, tmp);
            if (j > 1)
                line(prev, p, size * (k % 4 ? .00145 : .0035),
                     {VEIN, tint, (k % 4 ? .38f : 1.f) * f, 0});
            prev = p;
        }
    }
    for (int k = 0; k < (detail ? 8 : 4); k++) {
        float a = TAU * k / (detail ? 8 : 4);
        V tmp, prev;
        for (int j = 0; j <= 32; j++) {
            float f = TAU * j / 32;
            float rr = .284 + .16 * sinf(f);
            float b = a + .254 * cosf(f);
            V p = world(V(rr * cosf(b), h * .78f - .29f * rr, rr * sinf(b)));
            if (j > 0)
                line(p, prev, size * .013, {VEIN, tint, 1.35, 1});
            prev = p;
        }
    }
    if (detail)
        for (int i = 0; i < 680; i++) {
            float x = r(), y = r();
            V q;
            V p = cap(x, y, q);
            float d = r();
            ball(p, size * (.0015 + .009 * p4(d)), {VEIN, silk, .3f + .88f * d, 0});
        }
    float wave = t * .9 + seed;
    for (int k = 0; k < (detail ? 6 : 4); k++) {
        float a = k * TAU / (detail ? 6 : 4);
        float length = 1.04 + .78 * r();
        int rows = detail ? 100 : 36;
        mesh.grid(
            detail ? 9 : 4, rows,
            [&](float x, float y, V &uv) {
                float b = a + y * 3 + .27 * sinf(y * 9 - t * 1.7 + a);
                float span = (.084 + .084 * sinf(PI * y)) * (1 - .68 * p4(y));
                float curl = x * 2 - 1;
                float w = sin(44 * y + 5 * x + wave * 2) + .41 * sin(123 * y - 6 * x + wave);
                float radius =
                    .13 + .16 * y + (.054 + .087 * y) * sinf(11 * y + wave + a) + span * curl;
                b += .24 * w * sq(curl) + .13 * cosf(y * 18 - wave);
                float sway = .45 * y * y + .17 * y * sinf(y * 7 - wave);
                uv = V(x, y, w);
                return world(V(cosf(b) * radius + sway,
                               -.015 - y * length + .044 * curl * w + .055 * sinf(ph - y * 5),
                               sinf(b) * radius + .18 * y * y * cosf(y * 6 - wave)));
            },
            {LACE, tint, 0}, false);
    }
    int count = detail == 2 ? 112 : detail ? 46 : 16;
    for (int k = 0; k < count; k++) {
        float a = (k + .5f) / count;
        V tmp;
        V start = cap(a, .993, tmp), d = mat.inv(start - pos) / size;
        float length = .32f + 3.9f * sq(r());
        float rad = (.0023f + .0036f * p4(r())) * (detail ? 1 : 1.29);
        V last = start;
        float flow = .88 + .28 * r(), alpha = .42 + .63 * r();
        int steps = detail ? 64 : 23;
        for (int j = 1; j <= steps; j++) {
            float f = float(j) / steps, y = f * length;
            V p = d * (1 - .36 * S(.0, 1.5, y));
            p.y -= y;
            p += V(.26 * y + .29 * sinf(y * 2.72f - wave + 2.5 * a) + .069 * cosf(y * 8 + 24 * a + t),
                   .03 * cosf(7 * y - wave),
                   .16 * cosf(y * 3 - wave + 2 * a) + .2f * y * cosf(y * .7 - wave)) *
                 (S(0, 1.05, y) * flow);
            p += .044f * nv(V(a * 38, y * 3, t * .7)) * S(.0, .6, y);
            p = world(p);
            line(last, p, size * rad * (1 - .71 * f), {TENDRIL, tint, alpha * (1 - .84f * f), f});
            last = p;
        }
    }
}

void init() {
    float y = t;
    float ph = TAU * (t * .6f + .075);
    float z = -8.92 + 1.1 * t + 1.24 * S(2.81, 4.73, t) + 2.98 * S(5.08, 6.97, t);
    rises = S(4.1, 6.7, t);
    turn = S(2, 6.42, t);
    V eye(-1.23 * cosf(.69 * t), -.72 + .27 * sinf(t * .86) - .67 * rises, z);
    V center(.49 - .16 * t, .15 + .16 * t + .061 * sin(ph), .48 * t - .24 * S(3, 6, t));
    V look = center + V(.43 * sinf(.72 * t), -.69 + .38 * turn, .44 * rises);
    cam.aim(eye, look, 1.39 - .41f * turn, .18 - .26 * sinf(.63 * t),
            max(1.f, len(eye - center) - .4f), 8);
    velocity = V(.44 * sinf(.69 * t), .076, 1.06 + 1.36 * rises);
    light = norm(V(-.34, .84, .35));
    bloom = .164;
    fringe = .58;
    vignette = .59;
    exposure = .93 + .127 * snare;
    zoomBlur = .074 * max(S(.6, -.31, t), S(5.77, 6.67, t));
    medusa(center, rot(-.23 - .28 * turn, .28 * t, .29 + .109 * sinf(ph * .47)), 1.53, 2, 0, amber);
    medusa(V(-4.2, 1.65 + .36 * t, -2.39 + .14 * t), rot(.21, .25, -.3), 1.56, 1, 1,
           mix(marine, silk, .31) * .48);
    medusa(V(2.56, -1.36 + .38 * t, -3.88 + .22 * t), rot(-.14, 1, .45), 1.27, 1, 3,
           mix(amber, silk, .41) * .61);
    medusa(V(-2.78, -2.56 + .33 * t, 2.1), rot(-.33, .16, -.28), 1.38, 1, 4,
           mix(amber, silk, .34) * .48);
    for (int i = 0; i < 33; i++) {
        V p(R.b() * 14, R.b() * 6, 4 + R() * 20);
        float r = R() * .87 + .34f;
        if (abs(p.x) < 2 && abs(p.y) < 3)
            continue;
        p.y += .25 * t * r + .07 * sinf(ph + i);
        medusa(p, rot(R.b() * .37, R() * 5, R.b() * .55), r, 0, i + 16,
               mix(marine, silk, .6f + .4f * R.b()));
    }
    motes(24000, 11, 8, -9, 17, .017, ice * .85, .135);
    motes(5900, 6, 4, -8, 7, .01, pearl * 2, .12);
}

V ocean(V d) {
    V q = cam.pos * .08 + d * 2;
    float light = sat(d.y + .42f);
    float streak = fb(V((d.x + .36) / (d.y + 1.26) * 12, .055 * t, .16 * t), 5, .5);
    float cloud = fb(q * 1.54 + t * .074, 4);
    V bg = V(.0018, .006, .013) + V(.022, .137, .213) * sq(light) * (.46 + .25 * cloud + .7 * streak);
    bg += V(.016, .089, .12) * gauss(len(d - norm(V(-.45, .81, 1))) * 2) * (.71 + streak);
    bg += V(.006, .027, .039) * sat(.31 + cloud);
    return bg;
}

Pixel shade(V d) {
    V bg = ocean(d), c = 0;
    float trans = 1, z = 38, start = .025;
    Hit b;
    for (int i = 0; i < 7; i++) {
        if (!trace(cam.pos, d, start, b, 33))
            break;
        start = b.z + .0004;
        if (i == 0)
            z = b.z;
        V n = b.n, q = b.tex, base = b.a.col;
        float f = 1 - sat(-dot(d, n)), l = sat(dot(n, light)), a = b.a.a;
        V col;
        float opacity;
        if (b.a.id == JELLY) {
            float angle = atan2f(q.z, q.x);
            float y = q.y, phi = angle * 16 + .17 * sinf(y * 12 + t);
            float ridge = p8(.5 + .5 * cosf(phi));
            float folds = pw(.5f + .5f * cosf(4 * phi + .56 * sinf(y * 8)), 7);
            float noise1 = fb(q * V(14, 9, 14) + t * .18, 4);
            float micro = noise(q * V(37, 39, 37));
            float e = pw(f, 2.5f);
            float lip = S(.88, 1, y), flash = gauss((y - frac(t * .6)) / .142);
            float pattern = .065 + .14 * sq(noise1) + .12 * ridge + .068 * folds + .047 * micro;
            col = base *
                  (pattern * (.71 + .56 * l + .62 * a + .78 * flash) + e * .74 + lip * (.46 + folds));
            col += pearl * (.57 * spec(refl(d, norm(n + .084 * nv(q * 24))), light, 56) + .28 * e +
                            .46 * gauss((y - .976) * 120));
            col += V(.21, .39, .48) * (.47 * e + .14 * l);
            opacity = .27 + .28 * e + .33 * lip;
        } else if (b.a.id == VEIN) {
            col = base * (.64 + .71 * l + .61f * kick) * a + .35 * pearl * f;
            opacity = .49;
        } else if (b.a.id == LACE) {
            float edge = sq(q.x * 2 - 1), w = fb(q * V(11, 17, 1) + t * .083, 3);
            col = base * (.043 + .27 * edge + .21 * l + .14 * abs(w) + .1 * sq(f)) * (1 - .69 * q.y);
            col += pearl * .16 * spec(refl(d, n), light, 19);
            opacity = .47;
        } else {
            col = mix(base, silk, .46) * (.66 + .62 * l + .24 * sq(f)) * a;
            opacity = .56;
        }
        float att = expf(-.17f * max(0.f, b.z - cam.focus - 1.87f));
        c += trans * (col * att + bg * (1 - att) * opacity);
        trans *= 1 - opacity;
        if (trans < .08f || att < .04f)
            break;
    }
    return {c + bg * trans, z};
}
} // namespace sea

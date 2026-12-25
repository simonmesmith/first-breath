// Particles move toward points sampled on the human mesh and then scatter on the breath.
// The camera sees the point field twice, directly in the sky and reflected in the water.

namespace breath {
float emerge, inhale, dawn, scatter, glimmer, unfold, world;
V sun;
Img field(0, 0);
float pix;

void splat(V pos, V col, float size) {
    V p = pos - cam.pos;
    if (p.z < .3)
        return;
    float k = pix / p.z;
    float r = max(.65f, k * size);
    float x = field.w * .5f + p.x * k - .5f, y = p.y * k - .5f;
    if (x < 2 || x > field.w - 3 || y < 0 || y > field.h - 4)
        return;
    int ix = x, iy = y;
    float intensity = sq(k * size / r);
    if (r < .75) {
        float u = x - ix, v = y - iy;
        V e = col * (intensity * 1.3);
        field.at(ix, iy) += e * ((1 - u) * (1 - v));
        field.at(ix + 1, iy) += e * (u * (1 - v));
        field.at(ix, iy + 1) += e * ((1 - u) * v);
        field.at(ix + 1, iy + 1) += e * (u * v);
    } else {
        int rad = int(r) + 1;
        float f = 1.f / (r * r);
        for (int j = max(0, iy - rad); j <= min(field.h - 1, iy + rad); j++)
            for (int i = max(0, ix - rad); i <= min(field.w - 1, ix + rad); i++) {
                float d = (sq(i - x) + sq(j - y)) * f;
                if (d < 1)
                    field.at(i, j) += col * (sq(1 - d) * intensity);
            }
    }
}

V center;
Mat orient;

void portrait() {
    human::awake = 0;
    human::head();
    R.seed = 837165;
    float lift = 1.75 + .09 * inhale + .04 * sinf(t * 1.14);
    center = V(0, lift, 0);
    orient = rot(.022 + .25 * inhale + .066 * emerge, 1.29 - .61 * S(1.22, 6.5, t), -.083);
    for (auto &a : mesh.n)
        a = -norm(a);
    vector<float> zf(field.w * field.h, 1e3f);
    vector<V> projected;
    for (auto &v : mesh.v) {
        V point = orient * (v.p - V(0, 0, .58)) + center - cam.pos;
        projected.push_back(
            V(field.w * .5f + pix * point.x / point.z, pix * point.y / point.z, point.z));
    }
    for (auto tri : mesh.tr) {
        V a = projected[tri.a], b = projected[tri.b], c = projected[tri.c];
        V lo = vmin(a, vmin(b, c)), hi = vmax(a, vmax(b, c));
        b = b - a;
        c = c - a;
        float det = b.x * c.y - c.x * b.y;
        if (abs(det) < .000001f)
            continue;
        for (int j = max(0, int(lo.y)); j <= min(field.h - 1, int(hi.y)); j++)
            for (int i = max(0, int(lo.x)); i <= min(field.w - 1, int(hi.x)); i++) {
                float u = ((i + .5 - a.x) * c.y - (j + .5 - a.y) * c.x) / det;
                float v = (-(i + .5 - a.x) * b.y + (j + .5 - a.y) * b.x) / det;
                if (min(u, v) < 0 || u + v > 1)
                    continue;
                float &v1 = zf[j * field.w + i];
                v1 = min(v1, a.z + b.z * u + c.z * v);
            }
    }
    int ix = 0;
    for (auto [a, b, c] : mesh.tr) {
        ix++;
        V p0 = mesh.v[a].p, p1 = mesh.v[b].p, p2 = mesh.v[c].p;
        float area = .5f * len(cross(p1 - p0, p2 - p0));
        int num = min(68, int(64700 * area + R()));
        for (int i = 0; i < num; i++) {
            float f = R(), g = R();
            if (f + g > 1) {
                f = 1 - f;
                g = 1 - g;
            }
            V p = p0 * (1 - f - g) + p1 * f + p2 * g;
            V n = orient * norm(mesh.n[a] * (1 - f - g) + mesh.n[b] * f + mesh.n[c] * g);
            V pos = orient * (p - V(0, 0, .58));
            float seed = R(), br = R(), a1 = R();
            V stray = R.v();
            float tail = S(.23, 1.47, p.z);
            float cut = S(-1.24, -.64, p.y) * S(1.68, .31, p.z);
            if (cut <= 0)
                continue;
            V coord = pos + center - cam.pos;
            int iw = clamp(int(field.w * .5f + pix * coord.x / coord.z), 0, field.w - 1);
            int ih = clamp(int(pix * coord.y / coord.z), 0, field.h - 1);
            float vis = 1 - S(.014, .086, coord.z - zf[iw + ih * field.w]);
            float extra = .007 + .57 * powf(seed, 16) + .63 * tail;
            float release = S(5.9 + br * .79, 7.42 + .84 * br, t - .22 * p.y);
            float disorder = 1 - S(-.02f + seed * .89f, 2.08f + 1.44f * seed, t);
            V wind = nv(p * 2.07 + .166 * t);
            pos += (.36 * wind + .23 * stray) * extra;
            pos += (stray * .83 + wind * 2.4) * disorder;
            pos = ry(pos, disorder * 3.1f);
            pos += V(1.8 + .72 * wind.x, .4 + .53 * wind.y, .49) * extra;
            pos +=
                (norm(pos) * (.44 + 2.19 * seed) + wind * 1.8 + stray * .68 + V(1, .67, 0)) * release;
            float fac = sat(-n.z);
            float light = sat(dot(n, norm(V(-.48, .83, -.32))));
            float rim = pw(1 - abs(n.z), 3.2);
            float power = (.026 + .86 * sq(light) + .31 * rim + .09 * inhale) * S(-.14, .32, -n.z);
            float flux = gauss((frac(p.y * 6 + .74 * noise(p * 4) + t * .14) - .5) * 14);
            float wink = .75 + .25 * cosf(25 * seed + t * (2 + 4 * br));
            power *= cut * (.15 + .6 * sq(br) + 1.96 * p8(a1)) * (.42 + flux * 1.24 + .32 * glimmer) *
                     wink;
            V color =
                mix(V(.056, .38, .66), pearl, S(-.74, .66, light + .68 * wind.x - .28 + dawn * .48));
            color = mix(color, gold, .67 * release);
            float sz = .0034 + .0037 * powf(br, 12);
            splat(pos + center, color * (power * .334 * (.018 + .982 * vis)), sz);
        }
    }
    mesh.clear();
    lines.clear();
    balls.clear();
}

void aurora() {
    R.seed = 86002;
    for (int k = 0; k < 820; k++) {
        float a = R(), b = R(), c = R(), d = R(), e = R();
        float dir = k % 2 ? -1 : 1;
        V co = mix(V(.032, .36, .72), gold, c * dawn);
        float rand = R();
        for (int j = 0; j < 265; j++) {
            float x = (j + R()) / 265.f;
            float len = (x * .99 + .15);
            float y = sin(len * 4.6f + e * .66 + t * .47 + a * .89) * .61 + .77 * a +
                      .14 * sinf(x * 18 + 3 * c + t) + .14 * R.b() * e;
            V p(dir * len * (3 + 2.64 * e), 1.21 + y + 1.23f * x * b, .19 + x * 4.1 * b + 1.14 * c);
            p.y += .39 * noise(V(len * 5, e * 3, t * .32));
            p.x += .14 * R.b() * d;
            p = ry(p, .13 * sinf(.5 * t + e));
            splat(p, co * (sq(1 - x) * .19 * (.23 + 1.47 * p8(d)) * (.38 + unfold + .77 * glimmer)),
                  .004 + .006 * rand);
        }
    }
    for (int i = 0; i < 45000; i++) {
        V p = V(12 * R.b(), 8 * R(), R() * 8 - 2);
        float d = R();
        splat(p, mix(ice, pearl, R()) * (.22 + 1.18 * p8(d)), .001 + .006 * p4(d));
    }
}

void init() {
    emerge = S(-.3, 3.25, t);
    inhale = S(2.62, 6.34, t);
    scatter = S(6.22, 8.36, t);
    dawn = S(1.6, 7.63, t);
    unfold = S(4.74, 7.04, t);
    glimmer = bell(t, 6.65, .48);
    float z = -9.2f + .39 * t + 1.18 * S(-.52, 1.67, t);
    cam.aim(V(.42 * sinf(t * .74), .48 - .2f * emerge, z), V(0, 1.38 + .16 * inhale, .11),
            1.44 - .19 * inhale, .045 * S(1.83, -.21, t), abs(z), 0);
    sun = norm(V(-.1 + .16 * dawn, -.078 + .128 * dawn, 1));
    bloom = .245;
    exposure = 1.06 + .12 * snare + .11 * glimmer;
    vignette = .55;
    fringe = .55;
    zoomBlur = .077 * S(.7, -.5, t);
    pix = 1.54 * H;
    field = Img(W * 1.42, H * 1.52);
    portrait();
    aurora();
    motes(6700, 9, 6, -8, 6, .006, pearl * 1.6, .2);
}

V glow(V d) {
    if (d.z < .28 || d.y < 0)
        return V(0);
    float x = field.w * .5f + d.x / d.z * pix - .5f, y = d.y / d.z * pix - .5f;
    if (x < 0 || x >= field.w - 1 || y >= field.h - 1)
        return V(0);
    return field.sample(x, y);
}

V sky(V d) {
    float h = d.y;
    V q = V(d.x, d.y * 3.1, d.z) * 3.5 + V(t * .022, 0, 0);
    float cloud = fb(q + .43 * nv(q * 2), 5, .56);
    float e = expf(-h * 7);
    float v = gauss((d.x - .07) * 2);
    V twilight = mix(V(.034, .12, .21), V(.72, .22, .085), dawn);
    V c = V(.001, .005, .016) + ice * (.008 + .015 * cloud);
    c += twilight * ((.26 + .77 * e + .46 * cloud) * e * (.16 + .56 * v));
    c += V(.056, .118, .156) * sq(sat(cloud + .19)) * (.63 - .43 * e);
    float dist = len(d - sun);
    c += mix(ice, pearl, dawn) * (.001f / (.0015 + dist * dist)) * (.26 + 1.4 * dawn);
    c += pearl * (.8f * gauss(dist * 16) * dawn + 6 * S(.029, .026, dist));
    return c;
}

Pixel shade(V d) {
    if (d.y >= 0)
        return {sky(d) + glow(d), 43};
    float z = -cam.pos.y / d.y;
    V p = cam.pos + d * z;
    float a = S(0, 22, z);
    V q = V(p.x * .87, p.z * 2.8, t * .46);
    V wave = nv(q) + .48 * nv(q * 2.51) + .28 * nv(q * 6.1);
    V n = norm(V(wave.x * .041, 1, wave.z * .092) * (1 - a) + Y * a);
    V r = refl(d, n);
    r.y = abs(r.y);
    V c = sky(r) * (.34 + .21 * a) + glow(r) * .53;
    float gap = abs(len(V(p.x, 0, p.z)) - (t - 6.1) * 3.8);
    c += pearl * (gauss(gap * 12) * .34 * glimmer);
    return {c + V(.001, .004, .009), z};
}
} // namespace breath

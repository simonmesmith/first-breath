// Membranes deform around two lobes as the cells divide.
// phaseNudge lets the camera see both sides of a change in topology at a single time.
// The main renderer blends those two views in linear light.

namespace life {
V skyLight, back;
float leave, buildUp;
float phaseNudge = 0;
constexpr V plasma(.23, .85, .78), shell(.39, .92, .93), red(1, .205, .079);

void bud(V origin, Mat m, float r, float f, int seed, int level) {
    float split = S(0, .89, f), s = S(.1, .99, f);
    float d = .986 * split + .008 * split * kick;
    float rad = mix(1.f, .965f, s);
    float a = .065 * (1 - s) + .0006f;
    float mx = sqrtf(rad * rad + d * d + sqrtf(4 * sq(rad * d) + a));
    float mn = d * d - rad * rad > sqrtf(a)
                   ? sqrtf(max(0.f, rad * rad + d * d - sqrtf(4 * sq(rad * d) + a)))
                   : 0;
    int quality = level == 0 ? 156 : (level == 1 ? 88 : (level == 2 ? 60 : 42));
    V color = mix(shell, V(.21, .68, 1), .08f + .16f * ns(seed));
    for (int sign : {-1, 1}) {
        auto point = [&](float u, float v, V &tex) {
            float x = mix(mn, mx, .5f - .5f * cosf(v * PI)) * sign;
            float ry = sqrtf(max(0.f, rad * rad - x * x - d * d + sqrtf(sq(2 * x * d) + a)));
            V q(x, ry * cosf(u * TAU), ry * sinf(u * TAU));
            tex = q + seed;
            float wob = .027f * noise(tex * 3.56 + t * .32f) + .012f * noise(tex * 12.4 + t * .28) +
                        .005 * noise(tex * 33);
            return origin + m * (q * r * (1 + wob));
        };
        mesh.grid(quality, quality / 2, point, {CELL, color, r, (float)seed});
        float sep = S(.01, .77, f);
        V nucleus = origin + m *
                                 V((.048f + sep * .926f) * sign, .04 * sinf(t * 1.63f + seed),
                                   .07 * cosf(seed * 6.f + t * .82)) *
                                 r;
        float nr = r * (.331f - .064f * sin(PI * sep));
        ball(nucleus, nr, {CORE, red, r, (float)seed});
        RNG stream{U(32623 + seed * 2018 + sign * 7331)};
        for (int j = 0; j < 210 / (level + 1); j++) {
            V dir = stream.unit();
            dir.x = abs(dir.x) * sign;
            V pt = dir * (.34 + .59 * stream()) + X * d * sign;
            if (j % 5 == 0)
                pt.x -= sign * d * (.3f + .23f * stream());
            float size = .011 + .055 * p4(stream());
            V p = origin + m * (pt + .025f * nv(pt * 8 + t * .5)) * r;
            ball(p, size * r, {ORGAN, mix(gold, plasma, stream()), .48f + 1.1f * stream(), 0});
        }
        if (level < 3) {
            for (int j = 0; j < 90 / (level + 1); j++) {
                V dir = stream.unit();
                dir.x = abs(dir.x) * sign;
                V p = nucleus + m * dir * (.83 * nr);
                V end = origin + m * (V(d * sign, 0, 0) + dir * .952f) * r;
                V last = p;
                float k = stream();
                for (int x = 1; x <= 10; x++) {
                    float b = x * .1f;
                    V q = mix(p, end, b) + r * .135f * nv(dir * 4 + b * 2 + t * .36f) * sinf(PI * b);
                    line(last, q, r * (.0019 + .002 * k), {STRAND, mix(red, pearl, b), k});
                    last = q;
                }
            }
        }
        for (int j = 0; j < 1200 / (1 + level); j++) {
            V tmp;
            float u = stream(), v = stream();
            V p = point(u, v, tmp);
            V n = norm(p - origin - m.x * d * sign * r);
            if (len(p - origin) < r * .47) {
                stream();
                continue;
            }
            V q = p + n * r * (.014f + .060f * stream()) +
                  m * (V(sinf(t * 3 + j), .5, cosf(t * 3 + j)) * .017 * r);
            line(p, q, r * .0027, r * .00092, {HUSK, color, 0});
            if (j % 5 == 0)
                ball(q, r * .005, {HUSK, pearl, .34});
        }
    }
}

void init() {
    leave = S(8.51, 10.46, t);
    buildUp = S(4.86, 9.55, t);
    float turn = .22 * t + .55 * buildUp;
    float z = -6.23 + .47f * t - 1.5 * buildUp + 5.45 * leave - 1.6 * S(1.47, -.33, t);
    V eye(1.5 * sinf(.72 * t) * (1 - leave), .56f * cosf(t * .69) * (1 - leave), z);
    V target(.18 * cosf(1.5 * t), .03, 0);
    target.z += leave * 3;
    cam.aim(eye, target, 1.25 - .27 * buildUp, -.14 + .32 * sinf(t * .63),
            max(.36f, len(target - eye) - .41f - .4f * buildUp), 10 - 7 * leave);
    velocity = V(.7 * cosf(.78 * t), -.26 * sinf(.69 * t), .54 + leave * 3);
    zoomBlur = .105f * (S(1.06f, -.39f, t) + S(8.86, 10, t));
    skyLight = norm(V(-.53, .63, -.46));
    back = norm(V(.53, .32, 1));
    float split = S(1.82, 5.01, t);
    Mat a = rot(.21 * t, .38 * sinf(t * .56) + 1.65 * buildUp, -.44 + .17 * t + .3 * buildUp);
    float r = 1.085f - .257f * split - .185f * buildUp + .016f * kick;
    if (t + phaseNudge < 5.12)
        bud(0, a, r, split, 0, 0);
    else {
        float f = lin(5.12, 6.69, t), g = lin(6.69, 8.26, t), h = lin(8.26, 9.46, t);
        float r2 = r * (.971 - .117 * S(0, 1, f)), r3 = r2 * (.968 - .157 * S(0, 1, g));
        for (int i : {-1, 1}) {
            V p = a.x * i * r * .985;
            if (t + phaseNudge < 6.69)
                bud(p, {a.y, a.z, a.x}, r2, f, i + 3, 1);
            else
                for (int j : {-1, 1}) {
                    V q = p + a.y * j * r2 * .988f;
                    if (t + phaseNudge < 8.26)
                        bud(q, {a.z, a.x, a.y}, r3, g, 12 + i + 3 * j, 2);
                    else
                        for (int k : {-1, 1}) {
                            V o = q + a.z * k * r3 * .988;
                            float k1 = S(0, 1, h);
                            V d = norm(o);
                            Mat m = face(d);
                            o *= 1 + .23 * k1;
                            bud(o, m, r3 * (.97 - .289 * k1), h, 45 + i + 3 * j + 9 * k, 3);
                        }
                }
        }
    }
    for (int i = 0; i < 180; i++) {
        V p(R.b() * 11, R.b() * 6, 13 * R() - 5);
        float size = .1f + .79f * p4(R());
        if (len(p) < 2.46 + size || (p.z < 3 && abs(p.x) < 2.82 + size && abs(p.y) < 1.67 + size))
            continue;
        p += V(sin(i + t * .49), cos(i * .21 + t * .39), -t * .06) * .47;
        ball(p, size, {CELL, mix(shell, V(.24, .62, .79), R()), size, 99});
        ball(p, size * .356, {CORE, red, size, float(i)});
    }
    motes(14000, 8, 5, -7, 12, .017, plasma * 1.1, .37);
    motes(4500, 5, 4, -6, 7, .009, pearl * 2.8, .31);
    exposure = .84f + .085f * kick;
    fringe = .78;
    bloom = .155;
}

V water(V d) {
    V p = cam.pos * .17f + d * 3 + t * .036f;
    float light = gauss(len(d - back) * 2.3f), org = fb(p, 4);
    V c = V(.003, .01, .019) + V(.019, .079, .108) * sq(sat(.41 + d.y + .51 * org)) +
          .087 * shell * light;
    c += V(.067, .016, .008) * gauss(len(d - norm(V(-.59, -.16, 1))) * 3);
    return c;
}

Pixel shade(V d) {
    V col = 0;
    float pass = 1, depth = 80;
    V bg = water(d);
    float after = .025;
    Hit h;
    for (int j = 0; j < 8; j++) {
        if (!trace(cam.pos, d, after, h, 21))
            break;
        if (j == 0)
            depth = h.z;
        after = h.z + .0008f;
        V n = h.n, p = h.p, q = h.tex, base = h.a.col;
        float edge = 1 - sat(-dot(n, d)), f = p4(edge);
        float alpha = 1;
        V c;
        if (h.a.id == CELL) {
            float far = S(4, 11, h.z);
            V tex = q * 14 + t * .36;
            float patches = fb(tex, 3);
            V b = norm(n + .143 * nv(tex * 2.38) + .073 * nv(tex * 9.3));
            V rr = refl(d, b);
            float glint = spec(rr, skyLight, 95) + .4 * spec(rr, back, 24) +
                          .58 * spec(rr, norm(V(.18, -.98, -.25)), 55);
            float micro = noise(tex * 9 + .3f * nv(tex * 2));
            float rim = pw(edge, 2.6f);
            c = base * ((.055f + .061f * patches + .13f * sq(micro)) * (.58 + .58 * b.y) +
                        rim * (.76 + .39 * b.y) + .14 * sq(edge));
            c += pearl * (glint * (.62 + .96 * edge) + .018 * S(.1, .54, micro));
            c += V(.038, .11, .126) * p4(1 - abs(dot(d, b)));
            c *= 1 - .69f * far;
            alpha = .155 + rim * .56 + .15f * far;
            if (h.a.b == 99 && j > 2)
                alpha = .68;
        } else if (h.a.id == CORE) {
            V v = q * 5.4 + t * .13;
            float s = fb(v + .54 * nv(v), 5, .58);
            float n1 = abs(s + .04f);
            float chroma = .12 + .45 * sat(.43 + s) + .44 * gauss(n1 * 13) + .18 * noise(q * 56);
            c = base * (chroma * (.72 + .28 * n.y + .22 * kick) + .44 * sq(edge)) +
                .16 * pearl * gauss(n1 * 26);
            c += gold * (.81f * spec(refl(d, n), skyLight, 16));
            c *= .81 + .16 * S(0, 3, t);
            alpha = .93;
        } else if (h.a.id == STRAND) {
            c = base * (.058 + .22 * h.a.a);
            alpha = .18;
        } else if (h.a.id == HUSK) {
            c = base * (.28 + .39 * edge + h.a.a + .18 * n.y);
            alpha = .28;
        } else {
            c = base * (.15 + .72 * f + .23 * sat(n.y) + .55 * spec(refl(d, n), skyLight, 12)) *
                h.a.a;
            alpha = .73;
        }
        float fog = expf(-.57f * max(0.f, h.z - cam.focus - 1.02f));
        col += (c * fog + bg * alpha * (1 - fog)) * pass;
        pass *= 1 - alpha;
        if (pass < .09 || fog < .012)
            break;
    }
    return {col + pass * bg, depth};
}
} // namespace life

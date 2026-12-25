// The path starts low over circuit traces and rises between towers to face the mechanism.
// The collapsing light at the center leaves a brief dark interval before the downbeat.

namespace machine {
float lift, ascend, arrival, blackout, stepOut, strobe, charging, focus;
V center(0, 0, 0);
const V alloy(.18, .245, .293), ember(1, .23, .033), frost(.039, .58, 1);

void slab(V p, V h, Mat m, V shade, int type = 0, float phase = 0) {
    mesh.box(p, h, m, {BLOCK, shade, float(type), phase});
}

void city() {
    for (int sign : {-1, 1}) {
        for (int j = 0; j < 23; j++) {
            float z = -80.5f + 3.32 * j;
            for (int k = 0; k < 6; k++) {
                float x = sign * (2.82 + k * 1.82f + R() * .85);
                float y = (-4.4 + R() * 1.91) + S(-59, -35, z) * (3.8 + R() * 8);
                y += (k / 2) * .6f;
                float dz = .52 + .89 * R(), dx = .38 + .51 * R();
                V col = mix(V(.17, .174, .18), V(.15, .24, .3), R());
                slab(V(x, (y - 6.4) * .5, z), V(dx, (6.4 + y) * .5, dz), {}, col, 1, R());
                for (int n = 0; n < 4; n++) {
                    float sx = .12 + .31 * R(), sy = .11 + .44 * R();
                    V p(x + R.b() * dx * .54, y + sy, z + R.b() * dz * .51);
                    slab(p, V(sx, sy, .21), {}, col, 0, R());
                }
                if (k >= 2)
                    continue;
                float a = R();
                for (int n = 0; n < 8; n++) {
                    V pos(x - sign * dx, .5 * (y - 6.3), z + (n * .25 - .87) * dz);
                    V dims(.041, .495 * (y + 6.3), .022);
                    slab(pos, dims, {}, alloy, 2, R());
                    if (n % 4 == 0) {
                        line(pos - dims.y * Y - sign * .05 * X, pos + dims.y * Y - sign * .05 * X,
                             .009, {WIRE, mix(frost, pearl, a), a, 1});
                    }
                }
                for (int n = 0; n < 9; n++) {
                    V p(x + (n * .224 - .9) * dx, .5 * (y - 6.35), z - dz - .04);
                    slab(p, V(.031, (y + 6.35) * .5, .045), {}, col, 2, R());
                }
            }
        }
    }
    slab(V(0, -6.3, -44), V(24, .05, 53), {}, alloy, 3);
    for (int k = 0; k < 130; k++) {
        float s = k % 2 ? 1 : -1;
        float x = s * (.031 + .044 * (k / 2));
        V color = k % 7 == 0 ? ember : mix(frost, ice, R());
        V last(x, -6.2, -87);
        float seed = R();
        for (int j = 0; j < 15; j++) {
            float z = -84 + j * 5.12;
            float delta = R.b() * .66;
            V q = last;
            q.z = z;
            if (q.z > last.z)
                line(last, q, .0095, {WIRE, color, seed, 0});
            last = q + V(delta, 0, abs(delta));
            line(q, last, .0095, {WIRE, color, seed, 0});
            if (j % 4 == 1) {
                ball(q, .031, {LED, color, seed, 0});
                dot3(q, color * .77, .024);
            }
        }
    }
    for (int k = 0; k < 54; k++) {
        float a = R() * TAU;
        float z = -45 + k * .731;
        V dir = rz(Y, a);
        float len = 2.9 + R() * 5;
        V p = dir * len + Z * z;
        Mat m = rot(0, 0, a);
        if (p.y > -.6f && p.y < .6)
            continue;
        slab(p + dir * 3, V(.57, 3, .186), m, alloy, 1, R());
        for (int x = 0; x < 5; x++) {
            V pt = p + m * V((x - 2) * .22, 0, -.238);
            line(pt, pt + dir * 4, .011, {WIRE, frost, R(), 1});
        }
    }
}

void mechanism() {
    float spin = .11f * t + .46 * sq(max(t - 6.f, 0.f));
    float alignment = S(7.87, 9.1, t);
    float radius = 1.28 - .19 * charging - .42 * blackout;
    ball(center, radius, {ORB, V(.02), radius});
    for (int j = 0; j < 13; j++) {
        float h = (j % 2 ? 1.f : -1.f);
        float a = sin(j * 14.48 + t * .61), b = sin(j * 31.2 - t * .75);
        float r = (1.65 + .196 * j) * (1 - .73 * alignment);
        Mat m = rot(a * .99f * (1 - alignment), b * .91f * (1 - alignment), j * 1.937 + h * spin);
        float w = j % 3 == 0 ? .072 : .022;
        V prev;
        for (int i = 0; i <= 148; i++) {
            float u = i / 148.f * TAU;
            V n = m * rz(X, u), tan = m * rz(Y, u);
            V p = n * r + center;
            if (i > 0 && i % 37 > 1)
                line(prev, p, .007, {RING, j % 3 == 0 ? ember : pearl, float(j), u});
            prev = p;
            if (i % 37 == 0 || i == 148)
                continue;
            if (i % 5 == 0 || j % 3 == 0) {
                Mat l{tan, n, m.z};
                float d = w * R();
                slab(p + n * (.021 + w), V(.019 * r, w + d, w), l, alloy, 4, j);
                if (i % 5 == 0)
                    slab(p + n * (w * 2 + .16), V(.011, .13, .012), l, alloy, 4, j);
            }
        }
    }
    for (int j = 0; j < 288; j++) {
        V dir = R.unit();
        float a = R(), b = R(), c = R();
        V last = 0;
        Mat m = face(dir, X);
        float r = (1.13 + R() * 4) * (1 - .89 * alignment);
        for (int i = 0; i <= 25; i++) {
            float x = i / 25.f;
            float f = sin(PI * x);
            V p = m * V((x - .5f) * 2.46, 0, f * r);
            p = ry(p * .94, t * .41 + a * 3 + spin * .4);
            if (i > 0)
                line(last, p, (.0013 + .0033 * c), {RING, mix(ember, ice, b), 16 + a, x});
            last = p;
        }
    }
    for (int i = 0; i < 2900; i++) {
        V axis = R.unit();
        float fl = R(), rad = (1.7f + sq(fl) * 7.f) * (1 - .94 * alignment);
        V p = ry(axis * rad, t * (.2f + .51f * fl) + spin * .24);
        float sz = .014f + .09 * p4(R());
        V tint = mix(V(.084, .105, .134), alloy, R());
        slab(p, V(.56, 1.2, .29) * sz, R.mat(), tint, 4, 0);
        if (i % 3 == 0)
            dot3(p, ember * (2 * charging + .46) * (1 - blackout), sz * .55);
    }
}

void init() {
    lift = S(.11, 4.1, t);
    ascend = S(3.7, 6.66, t);
    arrival = S(6.57, 8.95, t);
    charging = S(4.6, 9.08, t);
    blackout = S(9.05, 9.24, t);
    stepOut = S(9.4, 10.04, t);
    strobe = pulse(beat * (t > 7.5 ? 4 : t > 5 ? 2 : 1), 5);
    float z = -73 + 10.43 * t - 4.36f * sq(max(0.f, min(1.f, t - 5.31f)));
    if (t > 6.31)
        z = -73 + 10.43 * 6.31 - 4.36 + 1.71 * (t - 6.31);
    z += .78 * arrival + 4.13 * stepOut;
    V pos(.55 * sinf(t * 1.55) * (1 - ascend) +
              2.28f * sinf((t - 5.68) * 1.11) * ascend * (1 - arrival),
          -5.83 + 5.83 * lift + .58 * sinf(2.1 * t) * lift * (1 - arrival), z);
    V look = V(0, -5.48 + 5.48 * S(-.16, 3.36, t), min(0.f, z + 6.7f));
    float roll = -.17 * cosf(1.22 * t) - 1.4 * S(2.19, 5.07, t) - .3 * S(5.1, 7.3, t) + .93 * arrival;
    focus = mix(4.66f, len(pos), S(4.5, 6.21, t));
    cam.aim(pos, look, 1.18 - .27f * lift + .44 * ascend + .29 * arrival, roll, focus,
            1.84 + 2.3 * ascend);
    velocity = V(.1, 1.31 * (1 - ascend), 10.4 - 8.69 * ascend + 9.1 * stepOut);
    exposure = (.94 + .11 * strobe) * (1 - .44 * blackout + .94 * stepOut);
    bloom = .26;
    fringe = 1.01;
    vignette = .64;
    zoomBlur = .009 * (1 - ascend) + .145 * stepOut;
    city();
    mechanism();
    motes(17500, 8, 6, -72, 1, .013, mix(frost, ember, charging) * 1.27, .12);
}

V haze(V d) {
    V axis = norm(-cam.pos);
    float d1 = len(d - axis), d2 = len(d - norm(V(-.29, .46, 1)));
    float clouds = fb(d * 5 + cam.pos * .047f + t * .081f, 4);
    V cool = V(.002, .008, .016) +
             frost * (.18 * gauss(d2 * 1.9f) * (.77 + .43 * clouds) + .076 * gauss(d1 * 3.5));
    V hot = V(.014, .002, .0008) + ember * (.051 + .176 * gauss(d1 * 3.2)) * (.75 + .62 * clouds);
    V c = mix(cool, hot, charging);
    c += mix(ice, ember, charging) * (.0041 / (.009 + sq(d1)) + .28 * gauss(d1 * 4));
    return c * (1 - .78 * blackout);
}

Pixel shade(V d) {
    V o = cam.pos;
    V bg = haze(d);
    Hit h;
    if (!trace(o, d, .034, h, 85))
        return {bg, 103};
    V c = 0, n = h.n, p = h.p, tex = h.tex, r = refl(d, n);
    float a = h.a.a, b = h.a.b;
    V shade = h.a.col;
    float edge = fres(n, d);
    if (h.a.id == ORB) {
        float angle = atan2f(n.x, n.y);
        V q = ry(n, t * .24);
        float w = noise(q * 60), s = fb(q * 8, 5);
        float rim = 1 - sat(-dot(d, n));
        float gate = S(8.26, 9.12, t);
        float lens = gauss((len(V(n.x, n.y, 0)) - .56 + gate * .42) * 88);
        V heat = mix(ice, ember, charging);
        c = heat * ((.036 + .06 * s + .012 * w) * sat(.4 + n.y) + .34 * edge + .16 * gate * lens);
        c += heat * (1.23 + .46 * strobe) * pw(rim, 8);
        c += pearl * pw(rim, 18) * 6;
        c += heat * spec(r, norm(V(.31, .2, .83)), 33) * .14;
        c += heat * sat(w * .65 + s * .86 - .5) * strobe * .45;
        c *= 1 - .78 * blackout;
        c += ember * (.06 * gauss((len(V(n.x, n.y, 0))) * 18) + 1.08 * edge) * blackout;
        return {c, h.z};
    }
    if (h.a.id == BLOCK) {
        V base = shade;
        float key = sat(dot(n, norm(V(-.6, .84, -.34))));
        float refl1 = gauss((r.y - .66) * 11), refl2 = gauss((r.x + .75) * 14);
        float light = gauss(len(r - norm(-p)) * .98);
        V panel = mix(frost, ember, charging);
        c = base * (.017 + .037 * key + .068 * edge);
        c += panel * (.021 * refl1 + .034 * refl2 + .041 * light) * (.24 + .76 * key);
        c += pearl * (.08 * refl1 * refl2 + .034 * sq(light)) * edge;
        if (a == 1 || a == 2) {
            float g = frac(p.y * 3.16);
            float m = tri((abs(n.x) > .5 ? p.z : p.x) * 13);
            float ridges = tri(p.y * 23);
            float illum = pulse(beat * .25 + b + p.y * .106f + p.z * .013, 14);
            float slit = S(.32, .203, g) * S(.06, .12, g) * S(.58, .31, m);
            c *= .41 + .56 * ridges;
            c += panel * (.05 + .38 * illum) * slit;
            c += ember * (1.66 * slit * S(.59, .69, ns(floorf(p.y * 3.16) + b * 378)));
            c += ice * (.16 * gauss((g - .96) * 53) * (.33 + refl1));
        }
        if (a == 3) {
            float grid = max(tri(p.x * 2.15), tri(p.z * 1.07));
            c *= .44 + .49 * noise(p * 13);
            c += ice * .064 * S(.947, .99, grid);
            c += ice * gauss(p.x * .79) * (.096 * sq(light) + .063 * strobe);
        }
        if (a == 4) {
            c += panel * (.13 * edge + .22 * sq(light) + .18 * refl2 + .08 * refl1);
            c += pearl * (.55 * spec(r, norm(V(-.54, .58, .68)), 12) + .38 * spec(r, norm(-p), 27));
        }
    } else if (h.a.id == RING) {
        float hit = gauss((frac(b * .5 + a + t * .92) - .5) * 9);
        c = shade * (a >= 16 ? (.14 + hit * .88) : (.82 + hit * 3.3));
        c = mix(c, c * V(1, .41, .14), charging);
        c *= .32 + charging + .45 * strobe;
    } else {
        float flow = frac(beat * .25 + a + .011 * t - (b == 1 ? p.y * .14 : p.z * .044));
        float hit = expf(-flow * 12);
        c = shade * (.136 + 2.81 * hit + .22 * strobe + .13 * edge);
        if (b == 0)
            c += pearl * sq(hit);
        if (h.a.id == LED)
            c = pearl * (hit + .47);
    }
    float fog = 1 - expf(-.059 * max(0.f, h.z - 3));
    c = mix(c, bg, fog);
    c *= 1 - .99 * blackout;
    return {c, h.z};
}
} // namespace machine

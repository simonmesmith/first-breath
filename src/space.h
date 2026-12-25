// The camera passes close to rough chunks of rock above the curved horizon.
// The light behind the last rocks lines up with the highlight on the molecular strands.

namespace space {
V sun, center(0, -124, 45);
float radius = 125, srise;

float stone(V p) {
    return .38 * fb(p * 2.1, 5) + .12 * abs(noise(p * 3.6)) + .043 * abs(noise(p * 17.9));
}

void rock(V pos, float r, int n, float id) {
    Mat m = rot(R() * 6 + t * .038f, R() * 6 + t * .018f, R() * 6 + t * .032f);
    V factor = V(.62, .56, .65) + vabs(R.v()) * .49;
    mesh.grid(n, n / 2,
              [&](float a, float b, V &tex) {
                  V q = sphere(a, b);
                  tex = q + id;
                  return pos + m * (q * factor * (r * (1 + stone(tex))));
              },
              {ROCK, V(.32, .3, .285) * (.25f + R() * .7f), r, id});
}

void init() {
    float z = t * 4.45 + .6 * sq(max(0.f, t - 3.4f)) + 7 * powf(max(0.f, t - 5.45f), 3);
    velocity =
        V(1.1 * cosf(.63 * t), .35, 4.45 + 1.2 * max(0.f, t - 3.4f) + 21 * sq(max(0.f, t - 5.45f)));
    srise = S(1, 6.4, t);
    float roll = -.25f + .39f * srise;
    V eye(-1.4f + 1.75f * sinf(t * .63f), 4.1f + t * .35f, z);
    sun = norm(V(.335 - .32 * srise, -.203 + .208 * srise, 1));
    cam.aim(eye, eye + V(.046 - .049 * srise, -.13 * (1 - srise), 1) * 20, 1.34 - .33 * srise, roll,
            14, 2.6);
    exposure = .73f + .33f * S(0, 3, t) + .72 * S(5.9, 6.6, t);
    bloom = .295;
    fringe = .55;
    for (int i = 0; i < 270; i++) {
        float a = R() * TAU, r = .24f + 2.65f * p4(R());
        V p =
            V(cosf(a) * (3.15 + r + R() * 17), sinf(a) * (2.5 + r + R() * 4), R() * 65) + V(0, 5, 0);
        if (p.y < .9)
            p.y += 2;
        if (len(V(p.x, p.y - 5, 0)) < r + 3.7 && p.z < 37)
            continue;
        rock(p, r, r > 1 ? 30 : 14, R() * 90);
    }
    rock({-8.2, 5.6, 17.8}, 4.2, 160, 42);
    rock({7.6, 3.54, 25.6}, 4, 160, 22);
    rock({-2.6, 7.8, 31.6}, 1.35, 96, 9);
    rock({3.44, 8, 38}, 1.14, 80, 56);
    for (int i = 0; i < 11000; i++) {
        float z = R() * 76, x = R.b() * 32, y = R.b() * 5 + 5 - .095 * x + .08 * z * R.b(),
              size = .005 + .147 * p8(R());
        V p(x, y, z);
        if (abs(x) < 2.5 && abs(y - 5) < 1.5 && z < 41)
            size *= .18;
        ball(p, size, {ROCK, V(.14f), size, 1});
    }
    for (int i = 0; i < 12500; i++) {
        float d = R(), x = R.b() * 1.4, y = R.b() * .76;
        V p = eye + V(x, y, 1) * 400;
        dot3(p, mix(ice, pearl, R()) * (.055 + .94 * p8(d)), .08 + .24 * p8(d));
    }
    motes(14500, 14, 9, 0, 79, .037, pearl * .8, .022);
    zoomBlur = .105 * S(5.68, 6.74, t);
}

V sky(V d, float path, bool through) {
    float dist = len(d - sun);
    float h = d.y + .22f;
    float haze = (.62f + .37f * fb(d * V(12, 35, 12), 4));
    V c = V(.0012, .0024, .0042) + V(.006, .013, .021) * sq(haze) * 1.5;
    c += ice * (.037f * gauss(h * 4) * haze);
    float scatter = expf(-dist * 5) * (.5 + haze);
    c += gold * (scatter * .36f + .105f * gauss(dist * 3.3));
    c += pearl * (.0035f / (.001f + sq(dist)));
    if (through)
        c += V(1, .82, .58) * (18 * S(.037, .035, dist) + 2.6 * gauss(dist * 18));
    return mix(c * V(.58, .55, .69), c, S(0, 30, path));
}

Pixel shade(V d) {
    V eye = cam.pos;
    float h = sphereHit(eye, d, center, radius);
    Hit a;
    if (trace(eye, d, .02, a, h > 0 ? h : 500)) {
        V n = a.n;
        float r = a.a.a;
        if (r > .18) {
            V q = a.tex * 32;
            n = norm(n + .22 * nv(q) + .15 * nv(q * 4.73) + .11 * nv(q * 21.74));
        }
        float l = sat(dot(n, sun));
        if (l > 0 && blocked(a.p + a.n * .006, sun))
            l = 0;
        V c = a.a.col * ((ice * .078f + V(.03)) * sat(.44 + .6 * n.y + .23 * n.x) + pearl * (l * 6));
        c += V(.11, .18, .26) * (.23 * sat(dot(n, norm(V(-1, .05, .5)))) * fres(n, d));
        c += gold * (.55 * spec(refl(d, n), sun, 16) * l);
        if (r > .18)
            c *= .59f + .36f * fb(a.tex * 10) + .24f * noise(a.tex * 121);
        c += sky(d, a.z, false) * (.004 + .072 * S(2, 60, a.z));
        return {c, a.z};
    }
    if (h > 0) {
        V p = eye + d * h, n = norm(p - center);
        float ang = sat(dot(n, -d));
        float dusk = dot(sun, n), horizon = expf(-ang * 13);
        V q = p * V(.26, .43, .28);
        float rough = fb(q, 6, .6);
        float molten = abs(rough + .12f);
        float crust = fb(q * 6, 4);
        V col = V(.012, .018, .025) * (.48 + .57 * rough + .37 * crust);
        col += fire * (.8 * gauss(molten * 55) * sat((crust - .19) * 4) * S(.02, .25, ang));
        float light = expf(-len(sun - d) * 6);
        col += mix(ice, pearl, light) * (.24 * expf(-ang * 5) * (.66 + .42 * rough) + .46 * horizon);
        col += gold * ((horizon * 2 + .29) * light);
        return {col, h};
    }
    V c = sky(d, 100, true);
    float b = len(cross(d, center - eye)) - radius;
    float atm = expf(-max(0.f, b) * 1.04);
    c += ice * (atm * .33) + gold * (atm * 1.38 * expf(-len(d - sun) * 4));
    return {c, 1500};
}
} // namespace space

// The dendrites are branching curves. Each branch has a time of arrival for the signal.
// As the camera flies past, progressively cooler impulses prepare the transition to the machine.

namespace neural {
float rush;
bool prime;
const V membrane(.22, .32, .42), signal(1, .241, .036);

void dendrite(V start, V dir, float rad, float length, int level, float at, V tint) {
    V prev = start;
    V tangent = dir, tip;
    float width = rad, now = at;
    int count = level == 2 ? 15 : level == 1 ? 9 : 6;
    float step = length / count;
    V knots[20];
    float widths[20];
    knots[1] = start;
    widths[1] = rad;
    RNG detail{R.seed ^ 32874};
    for (int i = 0; i < count; i++) {
        float x = (i + 1.f) / count;
        tangent = norm(tangent + R.v() * .39f + dir * .19);
        tip = prev + tangent * step;
        float next = now + .058 * step;
        float w = rad * (1 - .948f * pw(x, .61)) * (.93 + .24 * R());
        if (level == 2)
            w *= 1 - .56 * S(0, .23, x);
        knots[i + 2] = tip;
        widths[i + 2] = w;
        if (i % 4 == 1 || i == count - 1) {
            if (i == count - 1)
                ball(tip, w * 2.7, {SOMA, tint, next, .58});
            float k = bell(t, next, .062);
            dot3(tip, pearl * (.055 + 1.72 * k), w * 1.18);
        }
        if (level > 0 && (i == 2 || i == count / 2 || i == count - 2)) {
            V f = norm(.5 * dir + R.unit());
            dendrite(tip, f, w * .66, length * (.38 + .33 * R()), level - 1, next, tint);
        }
        prev = tip;
        width = w;
        now = next;
    }
    knots[0] = start - dir * step;
    knots[count + 2] = tip + tangent * step;
    int sub = prime ? (level == 2 ? 9 : 4) : 1;
    for (int j = 1; j <= count; j++) {
        V p1 = knots[j], p2 = knots[j + 1], t1 = (p2 - knots[j - 1]) * .5,
          t2 = (knots[j + 2] - p1) * .5;
        V last = p1;
        float rad = widths[j], base = at + (j - 1) * step * .058;
        for (int k = 1; k <= sub; k++) {
            float x = k / (float)sub;
            V q = mix(p1, p2, sm(x)) + x * (1 - x) * ((1 - x) * t1 - x * t2);
            float r = mix(widths[j], widths[j + 1], x) * (1 + .265 * sinf(PI * x) * detail.b());
            float next = at + (j - 1 + x) * step * .058;
            line(last, q, rad, r, {NERVE, tint, base, next});
            if (prime && r > .0031f) {
                V outward = detail.unit();
                float w = .14 * r;
                V a = q + outward * (r * (1.26 + .83 * detail()));
                line(q, a, w * 1.76, w * .69, {NERVE, tint, next, next});
                ball(a, w * (.95 + 1.34 * detail()), {SOMA, tint, next, .47});
                if (level == 2) {
                    V b = a + outward * r * 1.15 + detail.v() * r;
                    line(a, b, w * .53, w * .15, {NERVE, tint, next, next});
                    ball(b, w * .56, {SOMA, pearl, next, .46});
                }
            }
            last = q;
            rad = r;
            base = next;
        }
    }
}

void neuron(V center, float size, int lvl, float at, V tint) {
    prime = lvl == 2;
    float w = size * .112;
    ball(center, w, {SOMA, tint, at, 1});
    for (int k = 0; k < 17; k++) {
        V d = R.unit();
        ball(center + d * w * .87, w * (.28 + .23 * R()), {SOMA, tint, at, .85});
    }
    for (int i = 0; i < (lvl == 2 ? 12 : 7); i++) {
        V d = R.unit();
        d.z *= .71;
        d = norm(d);
        dendrite(center + d * w * .68, d, w * (.36 + .25 * R()), size * (.88 + .87 * R()), lvl, at,
                 tint);
    }
    dot3(center, signal * (.36 + 5 * bell(t, at, .11)), w * 1.51);
}

void init() {
    rush = S(1.7, 3.65, t);
    float z = -6.32f + 4.46 * t + 3.12 * rush;
    V eye(.43 * sinf(1.89 * t), .21 * cosf(2.53 * t), z);
    V target = V(0, 0, z + 4.8);
    cam.aim(eye, target, 1.25 - .28 * rush, -.39 + .27 * t, 3.2, 3.9);
    velocity = V(.65 * cosf(t * 1.89), -.31 * sinf(t * 2.53), 4.46 + 2.27 * rush);
    vignette = .7;
    bloom = .216;
    fringe = .82;
    exposure = .88 + .21 * snare;
    zoomBlur = .13 * max(S(.42, -.16, t), S(2.82, 3.38, t));
    neuron(V(-.59, .07, 1.5), 1.79, 2, .824, signal);
    neuron(V(.91, .48, 5.47), 1.51, 2, 1.656, signal);
    neuron(V(-.67, -.2, 10.2), 1.38, 2, 2.481, pearl);
    for (int i = 0; i < 127; i++) {
        V p(R.b() * 9, R.b() * 6, R() * 32 - 5);
        float dist = len(V(p.x, p.y, 0));
        if (dist < 2.1)
            continue;
        float at = float(int((p.z + 2) * .43 + R() * 2)) * .41666;
        neuron(p, .62 + R() * 1.19, 1, at, mix(ice, signal, S(0, 16, 15 - p.z)));
    }
    for (int i = 0; i < 80; i++) {
        V p(R.b() * 8, R.b() * 4, 14 + R() * 11);
        V q = p + 12 * Z;
        line(p, q, .003 + R() * .013, {NERVE, ice, 2.61f + .42f * R(), 3.36});
    }
    for (auto *geo : {&balls, &lines})
        for (auto &v : geo->v)
            v.r *= .006 + .994 * S(.37f, 1.04f, len(v.p - cam.pos));
    motes(13400, 9, 5, -5, 28, .014, pearl * .77, .18);
}

Pixel shade(V d) {
    float glow = gauss(len(d - V(.04, .2, 1)) * 2);
    V bg = V(.002, .003, .009) + V(.008, .027, .052) * sq(.68 + .6 * fb(3 * d + timeS * .13f)) +
           mix(fire, ice, rush) * (.027 + .119 * snare) * glow;
    Hit h;
    if (!trace(cam.pos, d, .19, h, 39))
        return {bg, 45};
    V n = norm(h.n + .115 * nv(h.p * 46) + .053 * nv(h.p * 166));
    float edge = fres(n, d), light = sat(dot(n, norm(V(-.4, .7, .6))));
    bool core = h.a.id == SOMA;
    float arrival = core ? h.a.a : mix(h.a.a, h.a.b, h.tex.x);
    float flash = bell(t, arrival, .082), pulse = bell(t, arrival, .24);
    V c = membrane * (.044 + .21 * light + .49 * edge) +
          ice * (.38 * spec(refl(d, n), norm(V(.63, -.4, .24)), 32));
    V col = h.a.col;
    float factor = core ? h.a.b : 1;
    c += col * (.19 * edge + .036 + .42 * pulse + flash * (1.32 + .91 * light)) * factor;
    float fleck = noise(h.p * 117);
    float organs = fb(h.p * 26, 3);
    c *= .84 + .48 * organs + .22 * fleck;
    c += gold * (.32 * pulse + .15) * gauss(organs * 11);
    c += ice * sat(dot(n, norm(V(-.41, .58, -.21)))) * (.12 * sq(fleck));
    if (core && h.a.b > .5) {
        float texture = fb(h.p * 17, 4);
        c += col * (.184 + texture * .31 + 2.7 * flash) * (.55 + .42 * texture);
        c *= 1 + .31 * texture;
    }
    return {mix(bg, c, expf(-.203f * max(0.f, h.z - 5)) * S(.15, .68, h.z)), h.z};
}
} // namespace neural

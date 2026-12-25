// The copy separates at a moving fork in world space.
// Use the same longitudinal coordinate to place the beads, rungs and backbone.

namespace helix {
float forkZ, track, speed;
V light;

V root(float z, int copy = 0) {
    return V(.47 * sinf(z * .45 + .62 * t), .43 * cosf(z * .56 - .28 * t), z) +
           V(-.33, 1, .0) * (copy * 2.14f * S(-.5, 4, z - forkZ));
}

void dna(int copy, V offset, float phase, int start, int end, bool primary) {
    float step = .291;
    V last[2] = {};
    for (int i = start; i < end; i++) {
        float z = i * step;
        V mid = root(z, copy) + offset;
        float phi = z * 1.33 + phase + .92 * t;
        V rad = rz(X, phi), side = rz(Y, phi);
        float separation = S(-1, 2.5, z - forkZ);
        for (int k = 0; k < 2; k++) {
            float sign = k ? 1 : -1;
            V r = rad * sign, o = side * sign;
            float blink = gauss((z - track) * 1.3);
            float assembly = copy == 0 || !primary ? 1.f : S(.05, 1.7, z - forkZ);
            if (copy != 0 && k == 0)
                assembly = sqrtf(assembly);
            V c = mid + r + .02 * nv(mid * 5);
            float a = copy == 0 && primary ? S(.12, -.6, z - forkZ) * S(-6.f, -1.f, z - forkZ) : 0;
            if (k == 1 && a > 0) {
                float x = a * (1 - S(1.f, 3.3, t));
                c += V(.5, 2.3, 0) * x;
            }
            V tint = (k ? V(.23, .66, .76) : V(.87, .46, .16));
            if (copy == 1)
                tint = mix(tint, pearl, .36);
            V metal = mix(V(.56, .57, .6), tint, .46);
            float glow = (k ? .08 : .28) * (blink * 1.95 + .12) + .45 * gauss((z - forkZ) * 1.55f);
            if (assembly > 0) {
                ball(c, .136 * assembly, {ATOM, tint, glow});
                if (i != start && len(last[k] - c) < 1) {
                    V join = mix(last[k], c, .43) + .065 * r;
                    ball(join, .091 * assembly, {ATOM, metal, glow * .42f});
                    line(last[k], join, .038 * assembly, {BOND, metal, glow * .34f});
                    line(join, c, .038 * assembly, {BOND, metal, glow * .34f});
                    ball(join + o * .109, .045 * assembly, {ATOM, tint, glow * .4f});
                }
                V dir = norm(mid - c);
                V q = c;
                int count = primary ? 6 : 4;
                for (int n = 0; n < count; n++) {
                    float f = (n + 1.f) / count;
                    V p = mix(c, mid, .91f * f) + o * (.045f * (n % 2 ? 1 : -1)) +
                          .026 * nv(mid * 4 + n);
                    V col = mix(metal, k ? ice : gold, .6f * sq(f));
                    line(q, p, .027 * assembly, {BOND, col, glow * .42f});
                    ball(p, (.057 + .022 * abs(ns(i * 7 + n * 17 + k * 24))) * assembly,
                         {ATOM, col, glow * (.4f + f)});
                    if (n == 2 && primary) {
                        V unit = norm(o + .08 * Z);
                        V v = q + unit * .17, w = p + unit * .17;
                        line(q, v, .022 * assembly, {BOND, col, 0});
                        line(v, w, .022 * assembly, {BOND, col, 0});
                        line(w, p, .022 * assembly, {BOND, col, 0});
                        ball(v, .043 * assembly, {ATOM, col, .01});
                        ball(w, .054 * assembly, {ATOM, metal, .01});
                    }
                    q = p;
                }
                if (assembly > .95)
                    line(q, mid, .009, {BOND, pearl, glow});
            }
            last[k] = c;
        }
    }
}

void init() {
    float enter = S(-.6, 1, t), turn = S(3.01, 6.58, t), exit = S(5.24, 6.87, t);
    track = t * 2.92f + 3.34 * exit;
    forkZ = 6. + .71 * t;
    V target = root(track);
    V pos = target + V(mix(5.96f, .035f, turn), -2.45 * (1 - turn) + .3 * sinf(2 * t),
                       -.55 - 4. * turn + 3.4 * exit);
    V look = target + V(.27 * sinf(t), -.28f + .61 * turn, .63 * turn);
    cam.aim(pos, look, 1.32 - .3 * turn, .8 - .26 * sinf(t * .7) + .37 * turn, len(look - pos) - .38,
            8 - 3 * exit);
    velocity = V(-1.7 * turn, .37, 2.9 + 4.7 * exit);
    light = norm(mix(cam.fwd, V(-.53, .61, .56), enter));
    exposure = 1.13;
    bloom = .185;
    fringe = .96;
    zoomBlur = .095 * max(1 - enter, exit);
    dna(0, 0, 1, -46, 142, true);
    dna(1, 0, 1, 18, 116, true);
    for (int j = 0; j < 6; j++) {
        V offset = V(-3.5 - R() * 9, (R.b() * 6) + (j % 2 ? 4 : -4), 0);
        dna(0, offset, R() * 6, -25, 121, false);
    }
    for (int i = 0; i < 1900; i++) {
        V p(R.b() * 9, R.b() * 8, 38 * R() - 3);
        if (len(V(p.x, p.y, 0)) < 2.1f)
            continue;
        p += .22f * V(sinf(.55 * t + p.z), cosf(.6 * t + p.x), .04 * t);
        float size = .018 + .069 * p4(R());
        ball(p, size, {ATOM, mix(ice, pearl, R()), .017});
        if (i % 3 == 0) {
            V d = R.unit() * size * 2.5;
            ball(p + d, size * .71, {ATOM, ice, .019});
            line(p, p + d, size * .24, {BOND, ice, 0});
        }
    }
    float fade = S(5.18, 5.61, t);
    if (fade > 0)
        for (auto *geo : {&balls, &lines})
            for (auto &v : geo->v) {
                float distance = len(v.p - cam.pos);
                v.r *= mix(1.f, .0002f + .9998f * S(.41f, 1.56f, distance), fade);
            }
    motes(10600, 9, 7, -4, 38, .018, pearl * 1.34, .27);
    motes(4000, 7, 4, 2, 29, .012, ice * 5, .21);
}

V fog(V d) {
    float enter = S(-.55, 1.6, t);
    V sunDir = norm(cam.fwd + cam.up * (.27 * enter) + cam.right * (.62 * enter - .1));
    float l = len(sunDir - d);
    V bg = V(.003, .012, .021) +
           V(.011, .061, .073) * sq(sat(.54 + d.y * .86f + .42f * fb(d * 3 + timeS * .078, 4)));
    bg += V(.26, .107, .042) * expf(-l * 4.7f);
    bg += pearl * (.0015f / (.002 + sq(l)) * (1.14 - enter));
    bg += ice * (.015f + S(4, 6, t) * .02) * gauss((d.y + .45f) * 4);
    return bg * (1.f - .57f * enter);
}

Pixel shade(V d) {
    V bg = fog(d);
    V origin = cam.pos;
    Hit h;
    if (!trace(origin, d, .015, h, 46))
        return {bg, 80};
    V n = h.n, rr = refl(d, n);
    float edge = fres(n, d), sp = sat(dot(n, light));
    float occ = sp > 0 && blocked(h.p + n * .001, light, 3, .001) ? .12 : 1;
    float up = sat(n.y * .5 + .5), g = h.a.a;
    V tex = h.a.col;
    V c = tex * (.025 + up * .051 + g);
    c += tex * pearl * (sp * occ * 1.1);
    c += pearl * (spec(rr, light, 97) * 6 + spec(rr, light, 9) * .21) * occ;
    c += ice * (.57 * spec(rr, norm(V(.11, -.83, .2)), 27) + .1 * p4(-rr.y));
    c += tex * (.48 + 1.3 * up) * edge;
    c += tex * sat(n.z) * .27;
    if (h.a.id == BOND)
        c *= .62;
    float depthFog = 1 - expf(-max(0.f, h.z - 6) * .29);
    c = mix(c, bg, depthFog);
    c = mix(bg, c, S(.14, 1.02, h.z));
    return {c, h.z};
}
} // namespace helix

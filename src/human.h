// Read the open and closed eyelid positions in face.bin and interpolate them with awake.
// The eyelashes follow their own lid guides. The pupil is the camera target at the end of the shot.
// The final scene reuses this surface to place its points in space.

namespace human {
float awake, dive, closeUp, ignite;
constexpr float eyeRad = .1492;
V key, fill, irisPos(.30777, 0, -eyeRad);

void head() {
    FILE *f = fopen("face.bin", "rb");
    if (!f)
        abort();
    auto readInt = [&]() {
        int i;
        fread(&i, 4, 1, f);
        return i;
    };
    auto readV = [&]() {
        V p;
        fread(&p, 12, 1, f);
        return (p - V(0, 7.28414, 1.24536)) * V(1, 1, -1);
    };
    int n = readInt(), m = readInt();
    auto vertex = [&]() {
        V a = readV(), b = readV();
        return mix(b, a, awake);
    };
    for (int i = 0; i < n; i++) {
        V p = vertex();
        mesh.vertex(p, p);
    }
    for (int i = 0; i < m; i++) {
        int a = readInt(), b = readInt(), c = readInt(), d = readInt();
        mesh.quad(a, b, c, d, {SKIN, 1});
    }
    for (int j = 0; j < 2; j++) {
        int count = readInt();
        vector<V> lid(count);
        for (auto &q : lid)
            q = vertex();
        for (float s : {-1.f, 1.f}) {
            for (int k = 0; k < (j ? 64 : 116); k++) {
                float u = (k + R()) / (j ? 64 : 116);
                float x = .188 + .245 * u;
                int i = 0;
                while (i < count - 2 && x > lid[i + 1].x)
                    i++;
                V root = mix(lid[i], lid[i + 1], lin(lid[i].x, lid[i + 1].x, x));
                float w = (.25 + .75 * sinf(PI * u)) * (.64 + .5 * R());
                root.x *= s;
                root.z -= .005;
                root.y += (j ? -1 : 1) * .003;
                V last = root;
                float tilt = .34 * R.b() + .88 * (u - .24);
                float curl = R.b() * .19;
                for (int q = 1; q <= 7; q++) {
                    float l = q / 7.f, sz = (j ? .045 : .084) * w;
                    V p = root + V(tilt * l * s,
                                   ((j ? -1.f : 1.f) * .59 * l * l + l * (curl - .35 * (1 - awake))),
                                   (l * l * .31 - l)) *
                                     sz;
                    line(last, p, .00093 * (1.19 - l), .00093 * (1.05 - l), {LASH, .08});
                    last = p;
                }
            }
        }
    }
    for (int k : {-1, 1})
        ball(V(k * .30777, 0, 0), eyeRad, {EYE, 1});
    fclose(f);
}

void init() {
    awake = S(2.28, 3.39, t);
    dive = S(5.38, 6.86, t);
    closeUp = S(1.17, 5.4, t);
    ignite = S(3.11, 6.32, t);
    float a = S(-.51, 3.95, t);
    float dist = 4.28 * expf(-.522 * t) * (1 - .26f * closeUp) * (1 - .89 * dive);
    float yaw = .91f * (1 - a) + .12 * (1 - closeUp);
    V aim = mix(V(.066, -.166, -.05), irisPos, S(.05, 3.98, t));
    V pos = aim + V(sinf(yaw), -.21 * (1 - a) + .034 * sinf(.79 * t) * (1 - dive), -cosf(yaw)) * dist;
    cam.aim(pos, aim, 1.38 + .22 * closeUp, -.26 * (1 - a) - .075 * sinf(.8 * t),
            max(.02f, len(pos - irisPos)), 6 + 7 * closeUp);
    velocity = V(0, 0, dist * .43);
    head();
    key = norm(V(-.95, .54, -.19 - .36 * awake));
    fill = norm(V(.78, .12, .19));
    exposure = .95 + .12 * snare;
    fringe = .68f;
    vignette = .54;
    bloom = .182;
    zoomBlur = .118 * dive;
    motes(11000, 3, 3, -5, 3, .0042, pearl * 1.62, .093);
    motes(6200, 1.4, 1.6, -.66, 1.5, .0026, gold * 3.6, .054);
    for (int i = 0; i < 33000; i++) {
        V p = mesh.v[int(R() * mesh.v.size())].p;
        if (abs(p.x) < .47 && p.y < .42 || p.z > 1.1)
            continue;
        float age = frac(R() + .076 * t), sz = .0009f + .0017f * R();
        V d = nv(p * 7 + age) * .31;
        d.x += p.x * .25;
        d.y += .38;
        dot3(p + d * age, mix(ice, pearl, R()) * (.94 * sq(1 - age)), sz);
    }
}

V iris(V n, V d) {
    float sacc = .012 * S(2.73, 3.55, t) - .008 * S(3.85, 4.03, t);
    V q = rx(ry(n, .021 * (1 - closeUp)), sacc * (1 - dive));
    float a = atan2f(q.y, q.x);
    float r = sqrtf(sq(q.x) + sq(q.y)) / .439f;
    float pupil = .52f - .159f * S(3.1, 4.66, t) + .042f * ignite + .21f * dive;
    float w = (r - pupil) / (1 - pupil);
    V uv = norm(V(q.x, q.y, 0));
    V p = uv * 9 + V(0, 0, 2 * w);
    float v = fb(p, 4, .58f);
    float s = noise(uv * 38 + V(0, 0, 1.5 * w + v));
    float filament = fb(uv * (96.f + 3 * v) + V(.4 * v, .9 * v, 5 * w), 4);
    float fold = fb(uv * (31 + 4 * v) + V(0, 0, w * 9), 4);
    float shape = w - .29 - .118 * v - .031 * s;
    float strands = sat(.38 + .47 * s + .72 * filament + .21 * v + .28 * fold);
    float rim = gauss(shape * 15);
    float star = gauss((shape + .067) * 27);
    float rim2 = gauss(w * 17);
    float light = sat(.55 - .39 * uv.y + .32 * uv.x);
    float glow = 1 + ignite * .84f + .31 * snare;
    V col = mix(V(.022, .11, .143), V(.19, .49, .56), strands) * (.29 + .66 * strands);
    col = mix(col, gold * (.26 + .47 * strands), S(.63, .1, w + .19 * v));
    col += pearl * (.28 * rim + .12 * star + .53 * rim2) * (.48 + s);
    col += gold * (.08 + 2.14 * ignite) * S(.87, 1, strands) * sat(.85 - abs(w - .43));
    col *= S(1.02, .75, w) * (.12 + .89 * light) * glow * (1.11 + .68 * filament + .44 * fold);
    col = mix(V(.001, .002, .003), col, S(-.004, .012, w));
    V white = V(.47, .36, .265) * (.11 + .34 * sat(-n.x + .2)) * (.78 + .21 * v);
    white += fire * (.04 * gauss(fold * 40));
    col = mix(col, white, S(.99, 1.175, r));
    col *= .29 + .71 * S(.29, -.108, n.y);
    V rr = refl(d, n);
    float aa = len(rr - norm(V(-.59, .44, -.99)));
    float bb = len(rr - norm(V(.81, .16, -.62)));
    float strip = gauss((rr.y - .4 + .08 * rr.x) * 19) * gauss((rr.x + .53) * 2.1);
    col += pearl * (4.1 * gauss(aa * 16) + .22 * gauss(aa * 3) + .42 * strip);
    col += ice * (.44 * gauss(bb * 6) + .11 * gauss((bb - .23) * 65));
    col += V(.082, .143, .17) * S(.2, .68, rr.y) * (.58 + .4 * fb(rr * 8));
    col += gold * (.6 * gauss((r - pupil) * 162) * ignite);
    return col;
}

Pixel shade(V d) {
    V o = cam.pos;
    Hit h;
    V bg = V(.001, .004, .007) + V(.102, .26, .32) * gauss(len(d - norm(V(-.27, .25, 1))) * 1.84) *
                                     (.39 + .31 * fb(d * 4 + t * .09));
    if (!trace(o, d, .00012, h))
        return {bg, 12};
    if (h.a.id == EYE)
        return {iris(h.n, d), h.z};
    if (h.a.id == LASH)
        return {V(.012, .006, .004) * (.24 + sat(dot(key, h.n))) +
                    gold * (.15 * spec(refl(d, h.n), key, 33)),
                h.z};
    V p = h.p, tex = h.tex;
    V local = V(abs(p.x) - .30777, p.y, p.z);
    float eye = gauss(len(local * V(5.7, 10, 5) + Z * .77));
    float grain = noise(tex * 218);
    float pat = fb(tex * 22, 5, .57);
    V n = norm(h.n + .055 * nv(tex * 143) + .024 * nv(tex * 341) + .016 * nv(tex * 46));
    V rr = refl(d, n);
    float k = dot(n, key), g = dot(n, fill), edge = fres(n, d);
    float shadow = .31;
    if (k > 0) {
        V near = p + .00034 * h.n;
        for (float step : {-.2f, 0.f, .2f})
            if (!blocked(near, key + V(0, .61, 1) * step, 2, .00012))
                shadow += .23;
    }
    float second = g > 0 && blocked(p + .00031 * h.n, fill, 2, .00012) ? .42 : 1;
    float fleck = S(.61, .84, grain + .32 * pat);
    float lip = gauss((p.y + .595) * 19) * gauss(p.x * 5);
    V albedo = mix(V(.36, .151, .064), V(.47, .29, .16), .45 + .42 * pat);
    albedo = mix(albedo, gold * 1.1f, fleck * .78);
    albedo *= .94 + .36 * pat + .15 * grain - .4 * lip - .38 * eye;
    V c = albedo * (.047 + .048 * sat(n.y + .34));
    c += albedo * (sat(k) * 1.13 * shadow + .065 * sat(k + .21));
    c += pearl * shadow * (.23 * spec(rr, key, 23) + .44 * spec(rr, key, 113));
    c += ice * (albedo * .57 + .136) * sat(g) * second * (.5 + .48 * edge);
    c += ice * (spec(rr, fill, 28) * .31 + fleck * .27 * sat(g)) * second;
    c += gold * (.41 * fleck * sat(k + .19) * shadow + .026 * edge);
    float fine = abs(fb(tex * 10 + .44 * nv(tex * 25), 4));
    float streak = gauss(fine * 105) * sat((abs(p.x) - .36) * 3);
    c += pearl * streak * (.33 + .24 * snare);
    c *= S(-1.52, -.79, p.y);
    return {c, h.z};
}
} // namespace human

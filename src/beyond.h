// The camera and the moving layers share the spine of the structure.
// Each layer has its own rotation and opening radius. drive() controls the speed of the flight.

namespace beyond {
constexpr V opal(.71, .89, 1), bronze(.89, .363, .115), cerulean(.12, .377, .75);
float rise, phase, exitLight, voidness;
V lamp;

float drive(float t) {
    float k = 0;
    for (int j = 0; j < 5; j++)
        k += S(j * 1.666f + .31, j * 1.666f + 1.14, t);
    return t * 4.8 + 4.16 * k;
}

V spine(float z) {
    return V(.92 * sinf(z * .215), .59 * cosf(z * .264), z);
}

void petal(int layer, int n, int j, float z, float spin, float radius, float width, float pull,
           V tint) {
    float base = TAU * j / n + spin;
    float attitude = .4 * sinf(phase + float(layer));
    V pos = spine(z);
    float bloom = S(-13, 2, cam.pos.z - z);
    float r = radius * (.36 + .84 * bloom + .066 * snare);
    if (layer < 6)
        r *= .38f + .62f * S(-.13, .85, t);
    if (layer >= 6 && layer < 12)
        r *= 1.4f + .74f * S(1.59, 3.46, t);
    if (layer >= 12)
        r *= 1.29f - .72f * S(3.64, 5.91, t);

    float angle = layer % 2 ? 1 : -1;
    auto point = [&](float x, float y, V &uv) {
        float s = (x - .5) * 2;
        float w = .5 - .5 * cosf(PI * y);
        float disp = sinf(PI * y);
        float radial = r + width * (.21 * disp + w) + .19 * s * s - .12 * sq(disp);
        float a = base + angle * (w * (layer < 6 ? .64 : 1.37) + attitude * disp) +
                  s * (.14 + .73 * disp) * PI / n;
        if (layer >= 6 && layer < 12) {
            a += s * .13 * sinf(3 * y + phase);
            radial *= 1 + .4 * cosf(a * 2 + phase);
        }
        if (layer >= 12) {
            a += .69f * disp + .16f * sinf(PI * 4 * y + phase);
            radial *= .97 + .16 * sinf(3 * a + phase);
        }

        float l = pull * (disp * (.77 + .39 * bloom) - .29 * w + .17 * s * s * disp) -
                  .32 * cosf(PI * s) * disp;
        uv = V(s, y, float(j));
        return pos + rz(X, a) * radial + Z * l;
    };
    int sx = 10, sy = 53;
    mesh.grid(sx, sy, point, {LATTICE, tint, (float)layer, (float)j}, false);
    for (int i = 0; i < 5; i++) {
        float x = i == 0 ? 0 : i == 1 ? 1 : i == 2 ? .5f : i == 3 ? .87f : .13f;
        V tex;
        V last = point(x, 0, tex);
        int count = 62;
        for (int k = 1; k <= count; k++) {
            float y = k / float(count);
            V p = point(x, y, tex);
            float w = (.004f + .014f * sin(PI * y)) * (i == 0 ? 1.2f : i == 2 ? .7f : .34f);
            V h = i == 2 ? opal : tint;
            line(last, p, w, {VEIN, h, float(i), y});
            if (i == 0 && k % 3 == 0) {
                ball(p, w * 2.21, {SHARD, opal, .04f, y});
                dot3(p, h * (.44 + snare), .031);
            }
            last = p;
        }
    }
}

void init() {
    rise = S(0, 3.33, t);
    phase = t * .87;
    voidness = S(1.32, 2.16, t) * S(4.66, 3.52, t);
    float z = drive(t);
    float roll = .18 + .52 * sinf(t * 1.17) + t * .38 + .61 * S(3, 4.59, t);
    exitLight = S(5.48, 6.8, t);
    V pos = spine(z), target = spine(z + 6.2);
    cam.aim(pos, target, 1.1 + .26 * exitLight - .072 * snare - .44 * voidness, roll, 5.1, 1.42);
    velocity = (spine(drive(t + .02)) - pos) * 24.f;
    lamp = norm(target - pos + V(.04, .12, 0));
    bloom = .165;
    fringe = 1.11;
    vignette = .55;
    exposure = .74 + .21 * kick + .61 * snare;
    zoomBlur = .006 + .034 * snare + .126 * expf(-t * 7) + .168 * exitLight;
    for (int i = 0; i < 19; i++) {
        float pz = (i < 6 ? 1.81 * i + 4.3 : i < 12 ? 3.12 * i + .7 : 2.46 * i + 10.65);
        if (pz - z > 31 || pz - z < -9)
            continue;
        int count = i < 6 ? 25 : i < 12 ? 7 : 16;
        float q = i * .15 + phase * (i % 2 ? .28 : -.29);
        float radius = 1.41 + .74 * sinf(i * 1.78) + .56;
        float length = i < 6 ? 2.33 : i < 12 ? -5.06 : 5.21;
        V tint = i < 6    ? (i % 2 ? bronze : V(.25, .12, .056))
                 : i < 12 ? cerulean
                          : (i % 3 ? opal : gold);
        for (int j = 0; j < count; j++)
            petal(i, count, j, pz, q, radius, 4.5, length, tint);
    }
    for (int j = 0; j < 5900; j++) {
        float a = R() * TAU, r = 1.45 + 4.3 * R(), pz = R() * 68 - 1;
        float s = R(), k = R();
        Mat m = R.mat();
        if (pz - z < -1 || pz - z > 31)
            continue;
        V p = spine(pz) + rz(Y, a + t * .33f) * r;
        if (k > .4)
            dot3(p, mix(ice, pearl, s) * 1.47f, .024);
        else
            mesh.box(p, V(.022, .123, .033) * (.46 + 1.45 * s), m, {SHARD, mix(opal, gold, k), s, s});
    }
    motes(6200, 6, 4, 0, 65, .017, pearl * 2.62, .16);
}

V light(V d) {
    float k = len(d - cam.fwd);
    float f = len(d - lamp);
    float h = 1.38 + .39 * snare + .7 * exitLight;
    V c = V(.003, .007, .011) + mix(gold, pearl, rise) * (.00073 * h / (.00016 + sq(k))) +
          gold * (gauss(f * 4) * .072 + gauss(k * 14) * .3 + gauss(k * 3) * exitLight);
    float boundary = .24f + .075f * cosf(phase * 2) + .036f * snare;
    float ring = gauss((k - boundary) * 183) + .29 * gauss((k - boundary * 1.058) * 230);
    V other = V(.0002, .0003, .001) +
              opal * (ring * 2.7 + .28 * expf(-abs(k - boundary) * 32) +
                      .007 / (.026 + sq(k - boundary)) * S(boundary, boundary + .43, k));
    return mix(c, other, voidness);
}

Pixel shade(V d) {
    V bg = light(d);
    Hit h;
    if (voidness > .0001) {
        float k = len(d - cam.fwd);
        float boundary = .24f + .075f * cosf(phase * 2) + .036f * snare;
        float lens = (k - boundary) * 22.f;
        float warp = .078f * lens / (.49f + lens * lens);
        d = norm(d + norm(d - cam.fwd) * (warp * voidness));
    }
    V opening = gold * (.76 * gauss(t * 18));
    if (!trace(cam.pos, d, .015, h, 29))
        return {bg + opening, 34};
    V n = h.n, base = h.a.col, p = h.p, r = refl(d, n), q = h.tex;
    float edge = fres(n, d);
    float l = sat(dot(n, -lamp));
    float glint = spec(r, lamp, 72), soft = spec(r, lamp, 8);
    V c;
    if (h.a.id == LATTICE) {
        float x = q.x, y = q.y, layer = h.a.a;
        float ribs = tri(y * 37 + .33 * x);
        float bands = tri(x * 6 + .62 * y);
        float accent = gauss((frac(y * 12 + .25 * abs(x)) - .5) * 35);
        float groove = gauss((abs(x) - .59) * 63);
        float pulse = gauss((frac(y - .62 * t + layer * .17) - .5) * 11);
        float lobe = tri(atan2f(r.y, r.x) * 1.43 + r.z);
        float co = abs(sinf(r.x * 11 + r.y * 4 + 3 * phase));
        float waved = p4(lobe) * .64 + p8(co) * .32;
        c = base * (.011 + .046 * l + .19 * edge + .12 * waved + .31 * soft);
        c += mix(opal, bronze, .5 + .5 * cosf(layer)) *
             (.168 * waved + .41 * edge + .1 * soft + 5 * glint);
        c *= .64 + .21 * ribs + .11 * bands;
        c += pearl * (.013 * accent + .11 * groove + .065 * pulse) * (.51 + l);
        c += bronze * (.47 * sq(lobe) * edge + .75 * glint);
        c += ice * (.02f * noise(q * 42));
    } else if (h.a.id == VEIN) {
        float f = gauss((frac(h.a.b - t * 1.2f) - .5) * 8);
        c = base * (h.a.a < .1 ? 1.45 : .61) * (.31 + .33 * l + .75 * edge + 1.15 * f + .51 * snare);
    } else {
        c = base * (.023 + .38 * edge + .14 * l + 2 * soft + 3 * glint);
    }
    float k = 1 - expf(-.088 * max(0.f, h.z - 4.2f));
    k = max(k, S(23, 29, h.z));
    return {mix(c, bg, k) + opening, h.z};
}
} // namespace beyond

// Camera and optical effects.
// Keep light values linear until the tone curve near the end of finish().
// The focus pass uses per-pixel depth. Motion streaks use the camera velocity and depth.

struct Img {
    int w, h;
    vector<V> v;

    Img(int x, int y) : w(x), h(y), v(x * y, 0) {}

    V &at(int x, int y) { return v[x + y * w]; }

    V get(int x, int y) const { return v[clamp(x, 0, w - 1) + w * clamp(y, 0, h - 1)]; }

    V sample(float x, float y) const {
        x = max(0.f, min(w - 1.001f, x));
        y = max(0.f, min(h - 1.001f, y));
        int i = x, j = y;
        x -= i;
        y -= j;
        auto p = &v[i + w * j];
        return mix(mix(*p, p[1], x), mix(p[w], p[w + 1], x), y);
    }

    Img half() const {
        Img a(w / 2, h / 2);
#pragma omp parallel for
        for (int j = 0; j < a.h; j++)
            for (int i = 0; i < a.w; i++) {
                auto p = &v[2 * (i + j * w)];
                a.at(i, j) = (*p + p[w] + p[1] + p[w + 1]) * .25;
            }
        return a;
    }

    void blur(int rad = 2, int iterations = 2) {
        Img a(w, h);
        float f = 1.f / (rad * 2 + 1);
        while (iterations--) {
#pragma omp parallel for
            for (int j = 0; j < h; j++) {
                V s = 0;
                for (int i = -rad; i <= rad; i++)
                    s += get(i, j);
                for (int i = 0; i < w; i++) {
                    a.at(i, j) = s * f;
                    s += get(i + rad + 1, j) - get(i - rad, j);
                }
            }
#pragma omp parallel for
            for (int i = 0; i < w; i++) {
                V s = 0;
                for (int j = -rad; j <= rad; j++)
                    s += a.get(i, j);
                for (int j = 0; j < h; j++) {
                    at(i, j) = s * f;
                    s += a.get(i, j + rad + 1) - a.get(i, j - rad);
                }
            }
        }
    }
};

vector<float> depth, coc;

void dof(Img &a) {
    if (cam.aperture < .01)
        return;
    coc.resize(H * W);
#pragma omp parallel for
    for (int i = 0; i < H * W; i++)
        coc[i] = clamp(cam.coc(depth[i]), -42 * scale, 32 * scale);
    Img b(W, H);
    vector<Img> m;
    m.push_back(a.half());
    for (int i = 0; i < 4; i++) {
        if (i)
            m.push_back(m.back().half());
        m.back().blur(1, 1);
    }
#pragma omp parallel for
    for (int j = 0; j < H; j++)
        for (int i = 0; i < W; i++) {
            int l = j * W + i;
            float rad = abs(coc[l]);
            if (rad < .52) {
                b.v[l] = a.v[l];
                continue;
            }
            float mip = clamp(log2f(rad * .96f) + .96f, 0.f, 4.0f);
            int ix = min(3, int(mip));
            float f = 1.f / (1 << ix);
            float x = (i + .5f) * f, y = (j + .5f) * f;
            auto v1 = ix == 0 ? a.v[l] : m[ix - 1].sample(x - .5f, y - .5f);
            auto v2 = m[ix].sample(x * .5f - .5f, y * .5f - .5f);
            b.v[l] = mix(v1, v2, mip - ix);
        }
    a.v.swap(b.v);
}

void particles(Img &a) {
    for (auto &p : dust) {
        V c = cam.proj(p.p);
        if (c.z <= .03f)
            continue;
        float m = cam.lens * H / c.z, rad = m * p.r, df = abs(cam.coc(c.z));
        float r = sqrtf(rad * rad + df * df + .57f);
        if (r > H * .36f)
            continue;
        V color = p.col * (sq(rad / r) * S(.04, .35, c.z));
        if (p.mode == 2)
            color = p.col;
        if (lum(color) < .0001f)
            continue;
        int x0 = max(0, int(c.x - r - 1)), x1 = min(W - 1, int(c.x + r + 1)),
            y0 = max(0, int(c.y - r - 1)), y1 = min(H - 1, int(c.y + r + 1));
        float rr = 1.f / sq(r);
        for (int j = y0; j <= y1; j++)
            for (int i = x0; i <= x1; i++) {
                float d = (sq(i + .5f - c.x) + sq(j + .5f - c.y)) * rr;
                if (d >= 1)
                    continue;
                float k = depth[i + j * W];
                float vis = p.mode == 1 ? 1 : S(-.12, .01, (k - c.z) / c.z);
                float w = p.mode == 2
                              ? sq(1 - d)
                              : mix(sq(1 - d), sat(5 * (1 - d)) * (.36f + .25f * p4(d)), sat(df / r));
                a.at(i, j) += color * (w * vis);
            }
    }
}

inline V tone(V v) {
    v = vmax(v, 0);
    V c = v * (2.51f * v + .03f) / (v * (2.43f * v + .59f) + .14f);
    float l = lum(c);
    c = mix(V(l), c, .945);
    c = mix(c, V(1), .45f * S(1.8f, 12.f, lum(v)));
    return c;
}

vector<unsigned char> finish(Img &a) {

    if (zoomBlur > .001) {
        Img b(W, H);
#pragma omp parallel for
        for (int j = 0; j < H; j++)
            for (int i = 0; i < W; i++) {
                V c = a.at(i, j);
                float m = 1;
                for (int k = 1; k <= 14; k++) {
                    float z = k / 14.f;
                    c += a.sample(i - (i - W * .5) * z * zoomBlur, j - (j - H * .5) * z * zoomBlur) *
                         (1.1 - z);
                    m += 1.1 - z;
                }
                b.at(i, j) = c / m;
            }
        a.v.swap(b.v);
    }
    Img g = a.half();
    for (auto &v : g.v)
        v *= .24f + .76f * sat(lum(v) * 2);
    vector<Img> levels;
    levels.push_back(move(g));
    while (levels.back().h > 6)
        levels.push_back(levels.back().half());
    for (int k = int(levels.size()) - 1; k >= 0; k--) {
        auto &b = levels[k];
        b.blur(k == 0 ? 2 : 1, 2);
        if (k < levels.size() - 1) {
            auto &d = levels[k + 1];
#pragma omp parallel for
            for (int j = 0; j < b.h; j++)
                for (int i = 0; i < b.w; i++)
                    b.at(i, j) += d.sample(i * .5f - .25f, j * .5f - .25f) * .80f;
        }
    }
    Img &glow = levels.front();
    vector<unsigned char> data(W * H * 3);
    float fade = S(-.04, .39, timeS) * S(65.93, 63.96, timeS);
#pragma omp parallel for
    for (int j = 0; j < H; j++)
        for (int i = 0; i < W; i++) {
            int idx = i + j * W;
            float x = (i - W * .5f) / H, y = (j - H * .5f) / H, rr = x * x + y * y;
            V col = a.at(i, j);
            float shift = (rr + .1f) * fringe * scale;
            col.x = a.sample(i + shift * x, j + shift * y).x;
            col.z = a.sample(i - shift * x, j - shift * y).z;
            col += glow.sample(i * .5f - .25f, j * .5f - .25f) * bloom;
            col = col * grading * (exposure * max(.22f, 1 - rr * vignette));
            col = tone(col);
            float grain = (rnd(idx + U(timeS * 98761) * 73471) - rnd(idx + U(timeS * 62457) * 193)) *
                          (2.7f + 4.f * sat(lum(col) * 6));
            for (int k = 0; k < 3; k++) {
                float val = col[k];
                val = val < .0031308 ? val * 12.92f : 1.055f * powf(val, .4166667f) - .055f;
                data[idx * 3 + k] =
                    clamp(int((val * 251 + grain + 2.2f + k * 1.08f) * fade + .5f), 0, 255);
            }
        }
    return data;
}

V velocity;

void motion(Img &a) {
    if (len2(velocity) == 0)
        return;
    Img b(W, H);
    V dp = velocity * (.52 / 24);
    float x = dot(dp, cam.right) * cam.lens, y = dot(dp, cam.up) * cam.lens, z = dot(dp, cam.fwd);
#pragma omp parallel for
    for (int j = 0; j < H; j++)
        for (int i = 0; i < W; i++) {
            float d = depth[j * W + i];
            float dx = (z * (i - W * .5f) - x * H) / d, dy = (z * (j - H * .5f) + y * H) / d;
            float r = sqrtf(dx * dx + dy * dy);
            if (r < .72) {
                b.at(i, j) = a.at(i, j);
                continue;
            }
            float c = min(1.f, 55.f * scale / r);
            int n = min(19, 1 + int(r));
            V col = 0;
            for (int k = 0; k < n; k++) {
                float u = ((k + .5f) / n - .5f) * c;
                col += a.sample(i + dx * u, j + dy * u);
            }
            b.at(i, j) = col / n;
        }
    a.v.swap(b.v);
}

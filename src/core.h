// Geometry, noise, timing and ray queries.
// V holds linear RGB or a point in world space. Angles are in radians.
// S(a, b, x) is a smooth step. Reversing the endpoints reverses the ramp.

#include <embree4/rtcore.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <vector>
#include <cstdint>
#include <cstring>
#include <chrono>
#include <omp.h>
using namespace std;
using U = uint32_t;
constexpr float PI = 3.14159265359f, TAU = PI * 2;

inline float sq(float a) {
    return a * a;
}

inline float sat(float a) {
    return max(0.f, min(a, 1.f));
}

inline float frac(float a) {
    return a - floorf(a);
}

inline float lin(float a, float b, float t) {
    return sat((t - a) / (b - a));
}

inline float sm(float a) {
    return a * a * (3 - 2 * a);
}

inline float S(float a, float b, float t) {
    return sm(lin(a, b, t));
}

inline float gauss(float d) {
    return expf(-d * d);
}

inline float tri(float a) {
    return abs(frac(a) - .5f) * 2;
}

inline float pw(float a, float b) {
    return powf(max(a, 0.f), b);
}

inline float p4(float a) {
    return sq(sq(a));
}

inline float p8(float a) {
    return sq(p4(a));
}

struct V {
    float x, y, z;
    V() = default;

    constexpr V(float a) : x(a), y(a), z(a) {}

    constexpr V(float x, float y, float z) : x(x), y(y), z(z) {}

    V operator-() const { return {-x, -y, -z}; }

    V &operator+=(V a) {
        x += a.x;
        y += a.y;
        z += a.z;
        return *this;
    }

    V &operator*=(V a) {
        x *= a.x;
        y *= a.y;
        z *= a.z;
        return *this;
    }

    float &operator[](int i) { return (&x)[i]; }
};

inline V operator+(V a, V b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

inline V operator-(V a, V b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

inline V operator*(V a, V b) {
    return {a.x * b.x, a.y * b.y, a.z * b.z};
}

inline V operator/(V a, float b) {
    return a * (1.f / b);
}

inline V operator/(V a, V b) {
    return {a.x / b.x, a.y / b.y, a.z / b.z};
}

template <class A> inline A mix(A a, A b, float f) {
    return a + (b - a) * f;
}

inline float dot(V a, V b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline V cross(V a, V b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

inline V vabs(V a) {
    return {abs(a.x), abs(a.y), abs(a.z)};
}

inline float lum(V a) {
    return dot(a, {.23, .67, .1});
}

inline V vmin(V a, V b) {
    return {min(a.x, b.x), min(a.y, b.y), min(a.z, b.z)};
}

inline V vmax(V a, V b) {
    return {max(a.x, b.x), max(a.y, b.y), max(a.z, b.z)};
}

inline float len2(V a) {
    return dot(a, a);
}

inline float len(V a) {
    return sqrtf(len2(a));
}

inline V norm(V a) {
    return a * (1.f / sqrtf(len2(a) + 1e-22f));
}

inline V refl(V a, V b) {
    return a - 2 * dot(a, b) * b;
}

inline V rx(V a, float u) {
    float s = sinf(u), c = cosf(u);
    return {a.x, c * a.y - s * a.z, s * a.y + c * a.z};
}

inline V ry(V a, float u) {
    float s = sinf(u), c = cosf(u);
    return {c * a.x + s * a.z, a.y, c * a.z - s * a.x};
}

inline V rz(V a, float u) {
    float s = sinf(u), c = cosf(u);
    return {c * a.x - s * a.y, c * a.y + s * a.x, a.z};
}

constexpr V X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1), gold(1, .405, .105), ice(.28, .67, 1),
    pearl(1, .855, .64), fire(1, .128, .028), aqua(.09, .96, .82);

struct Mat {
    V x = X, y = Y, z = Z;

    V operator*(V a) const { return x * a.x + y * a.y + z * a.z; }

    V inv(V a) const { return {dot(x, a), dot(y, a), dot(z, a)}; }
};

Mat rot(float x, float y, float z) {
    auto f = [&](V v) { return rz(ry(rx(v, x), y), z); };
    return {f(X), f(Y), f(Z)};
}

Mat face(V f, V up = Y) {
    V r = norm(cross(up, f));
    return {r, cross(f, r), f};
}

inline U hash1(U x) {
    x ^= x >> 16;
    x *= 0x7feb352d;
    x ^= x >> 15;
    x *= 0x846ca68b;
    return x ^ (x >> 16);
}

inline float rnd(U x) {
    return hash1(x) * (1.f / 4294967296.f);
}

struct RNG {
    U seed = 96631;

    float operator()() {
        seed = 1664525 * seed + 1013904223;
        return (seed >> 8) * (1.f / 16777216.f);
    }

    float b() { return 2 * (*this)() - 1; }

    V v() { return {b(), b(), b()}; }

    V unit() {
        float a = TAU * (*this)(), z = b(), r = sqrtf(1 - z * z);
        return V(r * cosf(a), r * sinf(a), z);
    }

    Mat mat() { return face(unit(), unit()); }
} R;

float tab[1 << 16];

inline float lut(int a) {
    return tab[a & 65535];
}

inline float noise(V p) {
    float x = floorf(p.x), y = floorf(p.y), z = floorf(p.z);
    int i = int(x) + int(y) * 173 + int(z) * 10213;
    x = sm(p.x - x);
    y = sm(p.y - y);
    z = sm(p.z - z);
    auto l = [&](int k) {
        return mix(mix(lut(k), lut(k + 1), x), mix(lut(k + 173), lut(k + 174), x), y);
    };
    return mix(l(i), l(i + 10213), z);
}

inline float fb(V p, int oct = 4, float gain = .51f) {
    float s = 0, a = .54;
    for (int i = 0; i < oct; i++) {
        s += a * noise(p);
        p = p * 2.076f + V(13.71, 42.1, 6.2);
        a *= gain;
    }
    return s;
}

inline V nv(V p) {
    return V(noise(p), noise(p + 24.6), noise(p + 73.2));
}

inline float ns(float x) {
    float a = floorf(x);
    return mix(lut(a), lut(a + 1), sm(x - a));
}

float timeS, t, u, beat, kick, bar, snare;
int era, W, H, samples;
float scale;

float pulse(float cycles, float decay = 6) {
    return expf(-frac(cycles + .005) * decay);
}

float bell(float x, float a, float w) {
    return gauss((x - a) / w);
}

struct Camera {
    V pos, right, up, fwd;
    float lens, focus, aperture;

    void aim(V eye, V target, float focal = 1.25, float roll = 0, float foc = 0, float ap = 12) {
        pos = eye;
        fwd = norm(target - eye);
        auto m = face(fwd);
        right = m * rz(X, roll);
        up = m * rz(Y, roll);
        lens = focal;
        focus = foc > 0 ? foc : len(target - eye);
        aperture = ap;
    }

    V dir(float x, float y) { return norm(fwd * lens + right * x + up * y); }

    V proj(V p) {
        V d = p - pos;
        float z = dot(d, fwd);
        return {W * .5f + dot(d, right) * lens * H / z, H * .5f - dot(d, up) * lens * H / z, z};
    }

    float coc(float z) { return aperture * (1 - focus / z) * scale; }
} cam;

float exposure = 1, vignette = .52, bloom = .33, fringe = .62, flare = .0, zoomBlur = 0;
V grading = 1;

struct Dot {
    V p, col;
    float r;
    int mode;
};

vector<Dot> dust;

void dot3(V p, V col, float r, int mode = 0) {
    dust.push_back({p, col, r, mode});
}

void motes(int num, float w, float h, float z0, float z1, float size, V col, float speed = 0) {
    for (int i = 0; i < num; i++) {
        float a = R(), b = R(), c = R(), d = R(), e = R();
        V p((2 * a - 1) * w, (2 * b - 1) * h, mix(z0, z1, c));
        p += speed * V(sinf(c * 231 + t * .8), cosf(d * 12 + t * .6), sinf(a + t));
        dot3(p, col * (.08f + 2 * p4(e)), size * (.18 + .82 * sq(d)));
    }
}

enum Id {
    ROCK = 1,
    PLANET,
    ATOM,
    BOND,
    CELL,
    CORE,
    ORGAN,
    STRAND,
    HUSK,
    JELLY,
    VEIN,
    TENDRIL,
    LACE,
    SKIN,
    EYE,
    LASH,
    NERVE,
    SOMA,
    WIRE,
    BLOCK,
    ORB,
    RING,
    LED,
    SHARD,
    LATTICE,
    SEA,
    LEAF
};

struct Attr {
    int id;
    V col;
    float a = 0, b = 0;
};

struct Vert {
    V p;
    float r;
};

struct Tri {
    U a, b, c;
};

struct Mesh {
    vector<Vert> v;
    vector<V> n, uv;
    vector<Tri> tr;
    vector<Attr> attr;

    void clear() {
        v.clear();
        n.clear();
        uv.clear();
        tr.clear();
        attr.clear();
    }

    U vertex(V p, V tex = 0, V normal = 0) {
        v.push_back({p, 0});
        n.push_back(normal);
        uv.push_back(tex);
        return v.size() - 1;
    }

    void tri(U a, U b, U c, Attr m, bool smooth = true) {
        tr.push_back({a, b, c});
        attr.push_back(m);
        if (smooth) {
            V f = cross(v[b].p - v[a].p, v[c].p - v[a].p);
            n[a] += f;
            n[b] += f;
            n[c] += f;
        }
    }

    void quad(U a, U b, U c, U d, Attr m, bool smooth = true) {
        tri(a, b, c, m, smooth);
        tri(a, c, d, m, smooth);
    }

    template <class F> void grid(int nu, int nv, F func, Attr m, bool wrap = true) {
        U start = v.size();
        int nx = nu + !wrap;
        for (int j = 0; j <= nv; j++)
            for (int i = 0; i < nx; i++) {
                float x = float(i) / nu, y = float(j) / nv;
                V tex(x, y, 0);
                V p = func(x, y, tex);
                vertex(p, tex);
            }
        for (int j = 0; j < nv; j++)
            for (int i = 0; i < nu; i++) {
                int a = start + j * nx + i, b = start + j * nx + (i + 1) % nx;
                quad(a, b, b + nx, a + nx, m);
            }
    }

    void box(V p, V h, Mat m, Attr a) {
        U o = v.size();
        for (int i = 0; i < 8; i++) {
            V q = V(i & 1 ? 1 : -1, i & 2 ? 1 : -1, i & 4 ? 1 : -1) * h;
            vertex(p + m * q, q);
        }
        for (int i = 0; i < 3; i++)
            for (int j : {0, 1 << i}) {
                int b = 1 << ((i + 1) % 3), c = 1 << ((i + 2) % 3);
                quad(o + j, o + j + b, o + j + b + c, o + j + c, a, false);
            }
    }
} mesh;

struct Geo {
    vector<Vert> v;
    vector<Attr> a;
    vector<U> idx;

    void clear() {
        v.clear();
        a.clear();
        idx.clear();
    }
} balls, lines;

void ball(V p, float r, Attr m) {
    if (r > .000001) {
        balls.v.push_back({p, r});
        balls.a.push_back(m);
    }
}

void line(V p, V q, float r, float r2, Attr m) {
    if (r + r2 < .000001)
        return;
    lines.idx.push_back(lines.v.size());
    lines.v.push_back({p, r});
    lines.v.push_back({q, r2});
    lines.a.push_back(m);
}

void line(V p, V q, float r, Attr m) {
    line(p, q, r, r, m);
}

RTCDevice device;
RTCScene scene;

void build() {
    scene = rtcNewScene(device);
    rtcSetSceneBuildQuality(scene, RTC_BUILD_QUALITY_LOW);
    auto geom = [](RTCGeometryType type, vector<Vert> &v, void *ix, int num, int id) {
        if (v.empty())
            return;
        RTCGeometry g = rtcNewGeometry(device, type);
        rtcSetSharedGeometryBuffer(g, RTC_BUFFER_TYPE_VERTEX, 0,
                                   id == 0 ? RTC_FORMAT_FLOAT3 : RTC_FORMAT_FLOAT4, v.data(), 0,
                                   sizeof(Vert), v.size());
        if (num)
            rtcSetSharedGeometryBuffer(g, RTC_BUFFER_TYPE_INDEX, 0,
                                       id == 0 ? RTC_FORMAT_UINT3 : RTC_FORMAT_UINT, ix, 0,
                                       id == 0 ? 12 : 4, num);
        rtcCommitGeometry(g);
        rtcAttachGeometryByID(scene, g, id);
        rtcReleaseGeometry(g);
    };
    for (auto &n : mesh.n)
        n = norm(n);
    geom(RTC_GEOMETRY_TYPE_TRIANGLE, mesh.v, mesh.tr.data(), mesh.tr.size(), 0);
    geom(RTC_GEOMETRY_TYPE_SPHERE_POINT, balls.v, nullptr, 0, 1);
    geom(RTC_GEOMETRY_TYPE_ROUND_LINEAR_CURVE, lines.v, lines.idx.data(), lines.idx.size(), 2);
    rtcCommitScene(scene);
}

struct Hit {
    V p, n, tex;
    float z, front;
    Attr a;
    U i;
};

inline RTCRay ray(V p, V d, float a, float b) {
    return {p.x, p.y, p.z, a, d.x, d.y, d.z, 0, b, ~0u, 0, 0};
}

inline bool trace(V p, V d, float start, Hit &h, float far = 10000) {
    RTCRayHit rh;
    rh.ray = ray(p, d, start, far);
    rh.hit.geomID = RTC_INVALID_GEOMETRY_ID;
    rtcIntersect1(scene, &rh);
    auto &r = rh.hit;
    if (r.geomID == RTC_INVALID_GEOMETRY_ID)
        return false;
    h.z = rh.ray.tfar;
    h.p = p + d * h.z;
    h.i = r.primID;
    V n(r.Ng_x, r.Ng_y, r.Ng_z);
    if (r.geomID == 0) {
        auto [a, b, c] = mesh.tr[h.i];
        float w = 1 - r.u - r.v;
        V N = mesh.n[a] * w + mesh.n[b] * r.u + mesh.n[c] * r.v;
        if (len2(N) > .01)
            n = N;
        h.tex = mesh.uv[a] * w + mesh.uv[b] * r.u + mesh.uv[c] * r.v;
        h.a = mesh.attr[h.i];
    } else if (r.geomID == 1) {
        h.a = balls.a[h.i];
        h.tex = (h.p - balls.v[h.i].p) / balls.v[h.i].r;
    } else {
        h.a = lines.a[h.i];
        h.tex = V(r.u, r.v, 0);
    }
    n = norm(n);
    h.front = -dot(n, d);
    h.n = h.front < 0 ? -n : n;
    return true;
}

inline bool blocked(V p, V d, float far = 1e4, float bias = .001) {
    auto r = ray(p, d, bias, far);
    rtcOccluded1(scene, &r);
    return r.tfar < 0;
}

inline float spec(V r, V l, float k) {
    return pw(dot(r, l), k);
}

inline float fres(V n, V d) {
    return p4(1 - sat(-dot(d, n)));
}

inline V sphere(float a, float b) {
    a *= TAU;
    b *= PI;
    return V(cosf(a) * sinf(b), cosf(b), sinf(a) * sinf(b));
}

inline float sphereHit(V p, V d, V c, float r) {
    V q = c - p;
    float b = dot(q, d), k = sq(r) - len2(q) + b * b;
    return k > 0 ? b - sqrtf(k) : -1;
}

struct Pixel {
    V col;
    float z;
};

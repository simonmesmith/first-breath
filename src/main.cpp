// The film is a single translation unit. Keep the headers in this order.
// Stage times are in seconds. Each blend extends equally to either side of its musical cue.
// The individual scenes share a camera, a geometry buffer and the procedural noise tables.

#include "core.h"
#include "post.h"
#include "space.h"
#include "helix.h"
#include "life.h"
#include "sea.h"
#include "human.h"
#include "neural.h"
#include "machine.h"
#include "beyond.h"
#include "breath.h"

struct Stage {
    float at, blend;
    void (*init)();
    Pixel (*shade)(V);
};

Stage seq[] = {
    // Time     Blend     Geometry       Lighting
    {0,         0,       space::init,   space::shade},
    {6.66667,   .42,     helix::init,   helix::shade},
    {13.3333,   .44,     life::init,    life::shade},
    {23.3333,   .56,     sea::init,     sea::shade},
    {30.0,      .65,     human::init,   human::shade},
    {36.6667,   .29,     neural::init,  neural::shade},
    {40,        .26,     machine::init, machine::shade},
    {50,        .015,    beyond::init,  beyond::shade},
    {56.6667,   .57,     breath::init,  breath::shade},
    {66,        0,       nullptr,       nullptr}
};

void render(Img &a, int stage) {
    era = stage;
    t = timeS - seq[stage].at;
    u = sat(t / (seq[stage + 1].at - seq[stage].at));
    // Reusing the seed keeps particles and detail attached to the moving scene.
    R.seed = 34671;
    mesh.clear();
    balls.clear();
    lines.clear();
    dust.clear();
    bloom = .21;
    exposure = 1;
    vignette = .54;
    fringe = .76;
    grading = 1;
    zoomBlur = 0;
    velocity = 0;
    seq[stage].init();
    build();
    auto shader = seq[stage].shade;
    depth.resize(W * H);
#pragma omp parallel for schedule(dynamic, 3)
    for (int j = 0; j < H; j++)
        for (int i = 0; i < W; i++) {
            V c = 0;
            float d = 1e6;
            for (int k = 0; k < samples; k++) {
                float x = i + .5f - W * .5f, y = H * .5f - j - .5f;
                if (samples > 1) {
                    float s = (k + .5f) / samples - .5f;
                    x += s;
                    y += frac((k + .5f) * .618034f + .13f) - .5f;
                    if (samples == 2)
                        y = H * .5f - j - .5f + (k == 0 ? .22f : -.22f);
                    if (samples == 4)
                        y = H * .5f - j - .5f +
                            ((k == 0   ? 1
                              : k == 1 ? 3
                              : k == 2 ? 0
                                       : 2) +
                             .5f) /
                                4 -
                            .5f;
                }
                auto p = shader(cam.dir(x / H, y / H));
                c += vmin(vmax(p.col, 0), 64);
                d = min(d, p.z);
            }
            a.at(i, j) = c / samples;
            depth[i + j * W] = d;
        }
    rtcReleaseScene(scene);
    if (!balls.a.empty() || !lines.a.empty() || !mesh.tr.empty())
        dof(a);
    particles(a);
    motion(a);
    fprintf(stderr, " %d (%zu/%zu/%zu)", stage, mesh.tr.size(), balls.a.size(), lines.a.size());
}

void frame(float ts) {
    // A quarter note at 144 BPM occupies ten frames at 24 fps.
    timeS = ts;
    beat = ts * 2.4f;
    kick = pulse(beat);
    bar = pulse(beat * .25, 12);
    snare = pulse((beat - 2) * .25, 19);
    int stage = 0;
    while (stage < 8 && ts >= seq[stage + 1].at)
        stage++;
    int next = ts - seq[stage].at < seq[stage].blend ? stage : stage + 1;
    auto k = seq[next];
    Img a(W, H);
    float delta = ts - k.at;
    if (abs(delta) < k.blend) {
        // Blend before applying a single shared lens and tone curve.
        Img b(W, H);
        render(a, next - 1);
        float e = exposure, v = vignette, bl = bloom, f = fringe, zb = zoomBlur;
        V gr = grading;
        render(b, next);
        float w = S(-k.blend, k.blend, delta);
        for (int i = 0; i < H * W; i++)
            a.v[i] = mix(a.v[i] * gr * e, b.v[i] * grading * exposure, w);
        grading = 1;
        exposure = 1;
        vignette = mix(v, vignette, w);
        bloom = mix(bl, bloom, w);
        fringe = mix(f, fringe, w);
        zoomBlur = mix(zb, zoomBlur, w);
    } else if (stage == 2) {
        // Blend the two membrane topologies over the same continuous camera move.
        float local = ts - seq[2].at, boundary = local < 6 ? 5.12f : local < 7.5 ? 6.69f : 8.26f;
        float progress = S(-.156, .128, local - boundary);
        if (progress > 0 && progress < 1) {
            Img b(W, H);
            life::phaseNudge = -.24f;
            render(a, 2);
            life::phaseNudge = .24f;
            render(b, 2);
            life::phaseNudge = 0;
            for (int i = 0; i < H * W; i++)
                a.v[i] = mix(a.v[i], b.v[i], progress);
        } else
            render(a, stage);
    } else
        render(a, stage);
    auto raw = finish(a);
    fwrite(raw.data(), 1, raw.size(), stdout);
}

int main(int argc, char **argv) {
    if (argc < 3)
        return 1;
    device = rtcNewDevice("threads=4");
    omp_set_num_threads(4);
    for (int i = 0; i < 65536; i++)
        tab[i] = rnd(i) * 2 - 1;
    W = atoi(argv[1]);
    H = round(W * (816. / 1920.) / 2) * 2;
    scale = H / 816.f;
    float start = atof(argv[2]);
    samples = argc > 3 ? atoi(argv[3]) : 1;
    int count = argc > 4 ? atoi(argv[4]) : 1;
    float fps = argc > 5 ? atof(argv[5]) : 24;
    for (int i = 0; i < count; i++) {
        double a = omp_get_wtime();
        float ts = start + i / fps;
        fprintf(stderr, "\n%7.3f", ts);
        frame(ts);
        fprintf(stderr, " %.3fs", omp_get_wtime() - a);
    }
    rtcReleaseDevice(device);
}

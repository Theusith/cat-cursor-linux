// Runs the ported cat over a scripted mouse and writes down every number it produces.
// tests/reference/Program.cs does the same with the original C#; keep the two in step.
//   trace mouse.txt out.bin toy

#include "core/Follower.h"
#include "core/Rig.h"
#include "core/Toys.h"

#include <cstdio>
#include <fstream>
#include <vector>

int main(int argc, char **argv)
{
    if (argc != 4) {
        std::fprintf(stderr, "usage: trace mouse.txt out.bin toy\n");
        return 2;
    }
    cat::steadyRandom = true;
    std::ifstream in(argv[1]);
    std::ofstream out(argv[2], std::ios::binary);
    cat::Follower follower;
    follower.size = 0.72;
    follower.toy = cat::readToy(argv[3]);
    follower.jump({300, -300});
    const auto &styles = cat::builtinStyles();

    double dt, x, y, scroll, volume;
    int left, right, other, leftClicks, rightClicks, otherClicks, busy, small, typed, style;
    while (in >> dt >> x >> y >> left >> right >> other >> leftClicks >> rightClicks >> otherClicks >> scroll >> volume >> busy >> small >> typed >> style) {
        cat::MouseSample m;
        m.p = {x, y};
        m.left = left; m.right = right; m.other = other;
        m.leftClicks = leftClicks; m.rightClicks = rightClicks; m.otherClicks = otherClicks;
        m.scroll = scroll;
        if (volume >= 0)
            m.volume = float(volume);
        m.busy = busy; m.small = small; m.typed = typed;
        follower.step(dt, m);

        const cat::Animator &a = follower.anim;
        const float spinner = a.act == cat::Act::loading ? cat::frac(a.time * 1.1f) : -1;
        const cat::RigFrame f = cat::buildRig(a.pose, styles[style], a.heading + a.spin(), a.eyes(), spinner, a.time);

        std::vector<double> row = {double(a.act), follower.pos.x, follower.pos.y, follower.shrink, a.heading};
        const auto floats = [&row](const void *p, size_t n) {
            const float *v = static_cast<const float *>(p);
            row.insert(row.end(), v, v + n);
        };
        floats(&f.u, sizeof f.u / sizeof(float));
        row.push_back(double(f.prims.size()));
        floats(f.prims.data(), f.prims.size() * sizeof(cat::Prim) / sizeof(float));
        floats(&f.head, 2); floats(&f.earTop, 2); floats(&f.paw, 2);
        const cat::Spot spot = cat::toyAt(a.toy, a.toyTime);
        row.insert(row.end(), {double(a.toyShow), double(a.toyTime), spot.p.x, spot.p.y, spot.p.z, spot.turn, double(spot.back)});

        const double n = double(row.size());
        out.write(reinterpret_cast<const char *>(&n), sizeof n);
        out.write(reinterpret_cast<const char *>(row.data()), std::streamsize(row.size() * sizeof(double)));
    }
    return out ? 0 : 1;
}

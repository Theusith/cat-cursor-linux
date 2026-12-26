// The original cat (windows/*.cs) over the same scripted mouse as tests/trace.cpp.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;

static class Program
{
    static int Main(string[] args)
    {
        var follower = new Follower { size = 0.72, toy = Toys.Read(args[2]) };
        follower.jump(new P2(300, -300));
        using (var output = new BinaryWriter(File.Create(args[1])))
            foreach (var line in File.ReadLines(args[0]))
            {
                var v = Array.ConvertAll(line.Split(' '), s => double.Parse(s, CultureInfo.InvariantCulture));
                var m = new MouseSample
                {
                    p = new P2(v[1], v[2]), left = v[3] != 0, right = v[4] != 0, other = v[5] != 0,
                    leftClicks = (int)v[6], rightClicks = (int)v[7], otherClicks = (int)v[8], scroll = v[9],
                    volume = v[10] >= 0 ? (float?)v[10] : null, busy = v[11] != 0, small = v[12] != 0, typed = v[13] != 0,
                };
                follower.step(v[0], m);

                var a = follower.anim;
                var f = Rig.Build(a.pose, Style.Builtins[(int)v[14]], a.heading + a.spin, a.eyes, a.act == Act.loading ? M.frac(a.time * 1.1f) : -1, a.time);

                var row = new List<double> { (int)a.act, follower.pos.x, follower.pos.y, follower.shrink, a.heading };
                void Add(params V4[] all) { foreach (var q in all) { row.Add(q.x); row.Add(q.y); row.Add(q.z); row.Add(q.w); } }
                var u = f.u;
                Add(u.view, u.headC, u.headF, u.headL, u.headU, u.fur, u.fur2, u.eye, u.pupil, u.outline, u.line, u.inner, u.acc, u.p1, u.p2, u.p3);
                row.Add(f.prims.Count);
                foreach (var p in f.prims) Add(p.a, p.b, p.sh, p.up, p.info);
                row.Add(f.head.x); row.Add(f.head.y); row.Add(f.earTop.x); row.Add(f.earTop.y); row.Add(f.paw.x); row.Add(f.paw.y);
                var spot = a.toy.At(a.toyTime);
                row.AddRange(new double[] { a.toyShow, a.toyTime, spot.p.x, spot.p.y, spot.p.z, spot.turn, spot.back ? 1 : 0 });

                output.Write((double)row.Count);
                foreach (var d in row) output.Write(d);
            }
        return 0;
    }
}

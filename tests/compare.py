"""mouse.txt for both programs, and the comparison of what they wrote.

    compare.py script mouse.txt
    compare.py check original.bin port.bin
"""
import array
import math
import random
import sys

ACTS = "idle walk run sit loading sleep wake leftPaw rightPaw bothPaws drag fall purr stretch meow roll play".split()
STYLES = 11             # the built-in characters, without the picture one
DT = 1 / 60
TOLERANCE = 1e-3        # canvas units and pixels


def script(path):
    """A mouse that does everything the cat reacts to, then a minute of random fiddling."""
    rows = []
    x, y = 300.0, -300.0

    def run(seconds, move=None, **given):
        nonlocal x, y
        for i in range(round(seconds / DT)):
            if move:
                x, y = move(i * DT, x, y)
            f = dict(left=0, right=0, other=0, leftClicks=0, rightClicks=0, otherClicks=0,
                     scroll=0, volume=-1, busy=0, small=0, typed=0)
            f.update(given)
            for name in ("leftClicks", "rightClicks", "otherClicks"):
                f[name] = f[name] if i == 0 else 0
            if i:
                f["volume"] = -1
            style = (len(rows) // 120) % STYLES
            rows.append(" ".join(str(v) for v in (DT, x, y, *f.values(), style)))

    circle = lambda t, x, y: (600 + 300 * math.cos(t * 4), -400 + 200 * math.sin(t * 4))
    slide = lambda speed: (lambda t, x, y: (x + speed * DT, y))
    shake = lambda size, rate: (lambda t, x, y: (600 + size * math.sin(t * rate * 2 * math.pi), y))

    run(2, circle)
    run(2, slide(60))
    run(30)                                             # sit, stretch, play
    run(0.5, typed=1)                                   # a key: play stops
    run(95)                                             # play again, rest, play, fall asleep
    run(2, slide(40))                                   # wake
    run(0.3, left=1, leftClicks=1)
    run(2)
    run(0.3, right=1, rightClicks=1)
    run(2)
    run(0.3, other=1, otherClicks=1)
    run(2)
    run(0.1, left=1, leftClicks=1)
    run(1.5, slide(200), left=1)                        # drag
    run(1)
    run(1.5, scroll=3)
    run(1)
    run(1, scroll=-2)
    run(2)
    run(0.3, volume=0.5)
    run(1.5, volume=0.9)
    run(2, busy=1)
    run(1, small=1)
    run(1, typed=1)
    run(3, shake(60, 3))                                # purr
    run(4)
    run(2, shake(150, 4))                               # fall
    run(5)

    rng = random.Random(1)
    for _ in range(120):
        kind = rng.randrange(6)
        length = rng.uniform(0.05, 1.2)
        vx, vy = rng.uniform(-900, 900), rng.uniform(-600, 600)
        if kind == 0:
            run(length, lambda t, x, y: (x + vx * DT, y + vy * DT))
        elif kind == 1:
            run(length)
        elif kind == 2:
            run(length, shake(rng.uniform(20, 200), rng.uniform(1, 6)))
        elif kind == 3:
            run(length, left=1, leftClicks=1)
        elif kind == 4:
            run(length, scroll=rng.choice((-5, -1, 1, 5)))
        else:
            run(length, lambda t, x, y: (x + vx / 20 * DT, y + vy / 20 * DT))
    with open(path, "w") as f:
        f.write("\n".join(rows) + "\n")


def frames(path):
    data = array.array("d")
    with open(path, "rb") as f:
        data.frombytes(f.read())
    i = 0
    while i < len(data):
        n = int(data[i])
        yield data[i + 1:i + 1 + n]
        i += n + 1


def check(original, port):
    a, b = list(frames(original)), list(frames(port))
    if len(a) != len(b) or not a:
        sys.exit(f"FALHOU: {len(a)} quadros no original, {len(b)} no port")
    worst, seen = 0.0, set()
    for number, (p, q) in enumerate(zip(a, b)):
        seen.add(ACTS[int(p[0])])
        if len(p) != len(q) or p[0] != q[0]:
            sys.exit(f"FALHOU no quadro {number}: original faz {ACTS[int(p[0])]}, port faz {ACTS[int(q[0])]} "
                     f"({len(p)} e {len(q)} números)")
        difference, index = max((abs(m - n), i) for i, (m, n) in enumerate(zip(p, q)))
        if not difference <= TOLERANCE:
            sys.exit(f"FALHOU no quadro {number} ({ACTS[int(p[0])]}): número {index} é {p[index]} no original e {q[index]} no port")
        worst = max(worst, difference)
    print(f"Iguais: {len(a)} quadros, {sum(map(len, a))} números, maior diferença {worst:.2g}")
    print(f"Movimentos cobertos ({len(seen)}): {', '.join(x for x in ACTS if x in seen)}")


if __name__ == "__main__":
    {"script": script, "check": check}[sys.argv[1]](*sys.argv[2:])

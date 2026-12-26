#!/usr/bin/env python3
"""Step 1 of the Linux port: can an app learn where the pointer is on KDE Plasma (Wayland)?

Loads cursor.js into the running KWin, listens on D-Bus for a while, prints what arrived and
unloads the script again. Nothing is installed and nothing survives a logout.

    python3 cursor_probe.py [--seconds 30]
"""
import argparse
import json
import os
import signal
import statistics
import sys
import time

from gi.repository import Gio, GLib

try:
    from gi.repository import GLibUnix
    on_signal = GLibUnix.signal_add
except ImportError:                 # older PyGObject
    on_signal = GLib.unix_signal_add

NAME = "local.catcursor.Probe"
PLUGIN = "catcursor-probe"
INTERFACE = f"""<node><interface name="{NAME}">
  <method name="Position"><arg type="s" direction="in"/></method>
  <method name="Screens"><arg type="s" direction="in"/></method>
</interface></node>"""

samples = []        # (x, y, latency in ms, arrival time in s, moves counted by KWin)
screens = []


def on_call(_bus, _sender, _path, _iface, method, args, invocation):
    text = args.unpack()[0]
    if method == "Screens":
        screens[:] = json.loads(text)
    else:
        x, y, sent, moves = (float(v) for v in text.split())
        samples.append((x, y, time.time() * 1000 - sent, time.monotonic(), int(moves)))
        if sys.stdout.isatty():
            print(f"\r  x={x:7.0f}  y={y:7.0f}  mensagens={len(samples)}   ", end="", flush=True)
    invocation.return_value(None)


def report():
    print()
    for s in screens:
        print(f"Tela {s['name']}: {s['width']:.0f}x{s['height']:.0f} em ({s['x']:.0f}, {s['y']:.0f}), escala {s['scale']}")
    if not samples:
        print("FALHOU: nada chegou do KWin. Veja: journalctl --user -b | grep -i kwin")
        return 1
    xs, ys = [s[0] for s in samples], [s[1] for s in samples]
    places = len({(s[0], s[1]) for s in samples})
    print(f"Mensagens recebidas: {len(samples)}  |  movimentos vistos pelo KWin: {samples[-1][4]}")
    print(f"Posições diferentes: {places}  |  x de {min(xs):.0f} a {max(xs):.0f}  |  y de {min(ys):.0f} a {max(ys):.0f}")
    lat = sorted(s[2] for s in samples)
    print(f"Atraso KWin -> app (ms): mediana {statistics.median(lat):.1f}, 95% até {lat[int(len(lat) * 0.95)]:.1f}, pior {lat[-1]:.1f}")
    gaps = [b[3] - a[3] for a, b in zip(samples, samples[1:]) if b[3] - a[3] < 0.1]      # only while moving
    if gaps and sum(gaps) > 0:
        print(f"Ritmo durante o movimento: {len(gaps) / sum(gaps):.0f} mensagens por segundo")
    if places < 10:
        print("INCONCLUSIVO: a ligação funciona, mas o mouse quase não se mexeu. Rode de novo movendo o mouse.")
        return 2
    print("OK: o app consegue acompanhar o mouse.")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--seconds", type=int, default=30)
    seconds = parser.parse_args().seconds

    bus = Gio.bus_get_sync(Gio.BusType.SESSION)

    def call(dest, path, iface, method, args=None):
        reply = bus.call_sync(dest, path, iface, method, args, None, Gio.DBusCallFlags.NONE, 5000, None)
        return reply.unpack()

    def scripting(method, args):
        return call("org.kde.KWin", "/Scripting", "org.kde.kwin.Scripting", method, args)[0]

    for info in Gio.DBusNodeInfo.new_for_xml(INTERFACE).interfaces:
        bus.register_object("/Probe", info, on_call, None, None)
    dbus = ("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus")
    if call(*dbus, "RequestName", GLib.Variant("(su)", (NAME, 4)))[0] != 1:     # 4: don't queue
        sys.exit("Já existe um protótipo rodando.")

    script = os.path.join(os.path.dirname(os.path.abspath(__file__)), "cursor.js")
    scripting("unloadScript", GLib.Variant("(s)", (PLUGIN,)))       # left over from a killed run
    number = scripting("loadScript", GLib.Variant("(ss)", (script, PLUGIN)))
    if number < 0:
        sys.exit("O KWin recusou o script. Espere um instante e tente de novo.")

    loop = GLib.MainLoop()
    for sig in (signal.SIGINT, signal.SIGTERM, signal.SIGHUP):
        on_signal(GLib.PRIORITY_DEFAULT, sig, loop.quit)
    try:
        call("org.kde.KWin", f"/Scripting/Script{number}", "org.kde.kwin.Script", "run")
        print(f"Ouvindo por {seconds} s. Mova o mouse pela tela toda (Ctrl+C encerra antes).", flush=True)
        GLib.timeout_add_seconds(seconds, loop.quit)
        loop.run()
    finally:
        scripting("unloadScript", GLib.Variant("(s)", (PLUGIN,)))
    return report()


if __name__ == "__main__":
    sys.exit(main())

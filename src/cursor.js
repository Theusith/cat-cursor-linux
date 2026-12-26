// Loaded into KWin by the app: reports where the pointer is.
// On Wayland only the compositor knows this.
const SERVICE = "local.catcursor";
const MIN_GAP = 5;      // ms between messages: up to 200 a second, enough for fast screens

let lastSent = 0;

function send() {
    const p = workspace.cursorPos;
    lastSent = Date.now();
    callDBus(SERVICE, "/Cursor", SERVICE, "Position", [p.x, p.y, lastSent].join(" "));
}

const tail = new QTimer();      // sends where the pointer ended up after a burst
tail.singleShot = true;
tail.timeout.connect(send);

workspace.cursorPosChanged.connect(() => {
    const wait = MIN_GAP - (Date.now() - lastSent);
    if (wait <= 0) {
        tail.stop();
        send();
    } else if (!tail.active) {
        tail.start(wait);
    }
});

send();

// Whether the window in use fills the screen (a game, a video): the cat leaves then.
let full = false;

function report() {
    const w = workspace.activeWindow;
    const now = !!w && w.fullScreen && !w.desktopWindow;
    if (now !== full) {
        full = now;
        callDBus(SERVICE, "/Cursor", SERVICE, "Fullscreen", full);
    }
}

function watch(w) {
    w.fullScreenChanged.connect(report);
}

workspace.windowList().forEach(watch);
workspace.windowAdded.connect(watch);
workspace.windowActivated.connect(report);
report();

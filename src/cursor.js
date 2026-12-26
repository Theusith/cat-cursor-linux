// Loaded into KWin by the app: reports where the pointer is, and a few things only KWin knows.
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

// The parts of the screens without panels: what the ball of yarn bounces inside.
let areas = "";

function reportAreas() {
    const now = workspace.screens.map((screen) => {
        const a = workspace.clientArea(KWin.MaximizeArea, screen, workspace.currentDesktop);
        return [a.x, a.y, a.width, a.height].map(Math.round).join(" ");
    }).join(";");
    if (now !== areas) {
        areas = now;
        callDBus(SERVICE, "/Cursor", SERVICE, "WorkAreas", areas);
    }
}

workspace.screensChanged.connect(reportAreas);
workspace.virtualScreenGeometryChanged.connect(reportAreas);
workspace.windowAdded.connect(reportAreas);      // a panel is a window too
workspace.windowRemoved.connect(reportAreas);
workspace.windowActivated.connect(reportAreas);
reportAreas();

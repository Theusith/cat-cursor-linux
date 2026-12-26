// KWin script: tells the probe where the pointer is.
// On Wayland only the compositor knows this, so the position has to come from inside KWin.
const SERVICE = "local.catcursor.Probe";
const MIN_GAP = 8;      // ms between messages: about 120 a second, however fast the mouse reports

let lastSent = 0;
let moves = 0;          // how many times KWin said the pointer moved

function call(method, text) {
    callDBus(SERVICE, "/Probe", SERVICE, method, text);
}

function send() {
    const p = workspace.cursorPos;
    lastSent = Date.now();
    call("Position", [p.x, p.y, lastSent, moves].join(" "));
}

const tail = new QTimer();      // sends where the pointer ended up after a burst
tail.singleShot = true;
tail.timeout.connect(send);

workspace.cursorPosChanged.connect(() => {
    moves++;
    const wait = MIN_GAP - (Date.now() - lastSent);
    if (wait <= 0) {
        tail.stop();
        send();
    } else if (!tail.active) {
        tail.start(wait);
    }
});

call("Screens", JSON.stringify(workspace.screens.map(s => ({
    name: s.name, x: s.geometry.x, y: s.geometry.y,
    width: s.geometry.width, height: s.geometry.height, scale: s.devicePixelRatio,
}))));
send();

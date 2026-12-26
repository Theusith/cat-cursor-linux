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

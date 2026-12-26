// Loaded into KWin while the app runs: the shortcut that turns the cat on and off. It can be
// changed in System Settings, under Shortcuts, KWin.
registerShortcut("CatCursorToggle", "Cat Cursor: ligar ou desligar o gato", "Ctrl+Alt+Shift+C", () => {
    callDBus("local.catcursor", "/App", "local.catcursor", "Toggle");
});

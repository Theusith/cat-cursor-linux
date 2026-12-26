// Versions of LayerShellQt differ. Newer ones are told which screen a window goes on; older ones,
// such as Debian 13's, take it from the window itself, which QWindow::setScreen() has already set.
#pragma once

class QScreen;

template <class Layer> void putOnScreen(Layer *layer, QScreen *screen)
{
    if constexpr (requires { layer->setScreen(screen); })
        layer->setScreen(screen);
}

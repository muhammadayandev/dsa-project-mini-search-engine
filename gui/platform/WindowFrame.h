#ifndef WINDOW_FRAME_H
#define WINDOW_FRAME_H

#include <QtGlobal>

class QWidget;

class WindowFrame{
public:
    // Qt creates a window without a visible title as a plain frame, for which Windows
    // skips its minimise and maximise animations. This asks for them again. The title bar
    // itself stays hidden, because Qt already gives its area to the content.
    static void keepSystemAnimations(QWidget* window);
    // Qt adds the title to every window that has buttons and paints it, with the icon,
    // over our own. This leaves Qt nothing to paint and gives Windows the name and the
    // icon directly, for the taskbar and Alt+Tab.
    static void hideQtTitle(QWidget* window);
    // Qt keeps the colours of the window buttons until the next resize or mouse move
    static void repaintButtons(QWidget* window);
    // The height of the window buttons, or 0 if there are none. Qt's own value
    // (safeAreaMargins) is too small on scaled displays.
    static qreal buttonsHeight(const QWidget* window);
};

#endif

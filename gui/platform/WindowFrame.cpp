#include "WindowFrame.h"
#include <QGuiApplication>
#include <QIcon>
#include <QPixmap>
#include <QWidget>
#include <QWindow>
#ifdef Q_OS_WIN
#include <qt_windows.h>

namespace{

HWND handleOf(const QWidget* window){
    const bool native = QGuiApplication::platformName() == "windows" && window->windowHandle() != nullptr;
    return native ? reinterpret_cast<HWND>(window->winId()) : nullptr;
}

void setIcon(HWND handle, WPARAM kind, int width, int height){
    HANDLE icon = LoadImageW(GetModuleHandleW(nullptr), L"IDI_ICON1", IMAGE_ICON,
                             GetSystemMetrics(width), GetSystemMetrics(height), LR_SHARED);
    if(icon != nullptr){
        SendMessageW(handle, WM_SETICON, kind, reinterpret_cast<LPARAM>(icon));
    }
}

}
#endif

void WindowFrame::keepSystemAnimations(QWidget* window){
#ifdef Q_OS_WIN
    HWND handle = handleOf(window);
    if(handle == nullptr){
        return;
    }
    LONG_PTR style = GetWindowLongPtrW(handle, GWL_STYLE);
    if((style & WS_CAPTION) != WS_CAPTION){
        SetWindowLongPtrW(handle, GWL_STYLE, style | WS_CAPTION);
        SetWindowPos(handle, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }
#else
    Q_UNUSED(window)
#endif
}

void WindowFrame::hideQtTitle(QWidget* window){
#ifdef Q_OS_WIN
    HWND handle = handleOf(window);
    if(handle == nullptr){
        return;
    }
    QPixmap nothing(16, 16);
    nothing.fill(Qt::transparent);
    window->windowHandle()->setIcon(QIcon(nothing));
    window->windowHandle()->setTitle(" "); // an empty title would become the program's name
    SetWindowTextW(handle, reinterpret_cast<const wchar_t*>(window->windowTitle().utf16()));
    setIcon(handle, ICON_SMALL, SM_CXSMICON, SM_CYSMICON);
    setIcon(handle, ICON_BIG, SM_CXICON, SM_CYICON);
    // Qt has already painted the title once. It paints again when asked what is at a
    // point, here one far below the window, so the old title never reaches the screen.
    SendMessageW(handle, WM_NCHITTEST, 0, MAKELPARAM(0, 32000));
#else
    Q_UNUSED(window)
#endif
}

void WindowFrame::repaintButtons(QWidget* window){
#ifdef Q_OS_WIN
    if(HWND handle = handleOf(window)){
        RedrawWindow(handle, nullptr, nullptr, RDW_INVALIDATE);
    }
#else
    Q_UNUSED(window)
#endif
}

qreal WindowFrame::buttonsHeight(const QWidget* window){
    if(window->windowHandle() == nullptr){
        return 0;
    }
#ifdef Q_OS_WIN
    if(HWND handle = handleOf(window)){
        RECT area;
        HWND buttons = FindWindowExW(handle, nullptr, L"_q_titlebar", nullptr);
        if(buttons != nullptr && GetWindowRect(buttons, &area) && area.bottom > area.top){
            return (area.bottom - area.top) / window->devicePixelRatioF();
        }
    }
#endif
    return window->windowHandle()->safeAreaMargins().top();
}

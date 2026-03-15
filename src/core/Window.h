//
// Created by divmone on 1/29/2026.
//

#ifndef LAB1_WINDOW_H
#define LAB1_WINDOW_H

#include <windows.h>
#include "Events/Event.h"
#include "Events/KeyEvent.h"

class Window {
public:
    Window(HINSTANCE  hinstance, int width, int height);
    ~Window();

    void processMessage();

    void setEventCallback(EventCallbackFn callbackFn);
    const HWND getHwnd() const;

    int getWidth() const;

    int getHeight() const;

private:
    constexpr static CHAR CLASS_NAME[] = "WindowClass";

    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) const;

    void registerWindowClass() const;
    HWND createMainWindow();
    HINSTANCE hInstance_;
    HWND hwnd_;
    int width_;
    int height_;

    EventCallbackFn eventCallback_;
    KeyCode VKToKeyCode(WPARAM vkCode) const;
};


#endif //LAB1_WINDOW_H

//
// Created by divmone on 1/29/2026.
//

#include <windows.h>

#include <utility>

#include "Window.h"
#include "Windowsx.h"
#include "Events/KeyEvent.h"
#include "Events/WindowResizeEvent.h"
#include "Events/WindowCloseEvent.h"
#include "Events/KeyDownEvent.h"
#include "Events/MouseMoveEvent.h"

#define UNICODE

Window::Window(HINSTANCE hinstance, int width, int height) : hInstance_(hinstance),
                                                             width_(width), height_(height) {
    createMainWindow();

    ShowCursor(FALSE);
    SetForegroundWindow(hwnd_);
    SetFocus(hwnd_);

    RECT rc;
    GetWindowRect(hwnd_, &rc);

    int x = rc.left + (rc.right - rc.left)/2;
    int y = rc.top + (rc.bottom - rc.top)/2;
    SetCursorPos(x, y);
}

Window::~Window() {
    if (hwnd_) {
        DestroyWindow(hwnd_);
    }
}

LRESULT CALLBACK Window::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    Window *pThis = nullptr;

    if (uMsg == WM_CREATE) {
        auto *pCreate = reinterpret_cast<CREATESTRUCT *>(lParam);
        pThis = static_cast<Window *>(pCreate->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
    } else {
        pThis = reinterpret_cast<Window *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    }

    if (pThis) {
        return pThis->handleMessage(uMsg, wParam, lParam);
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

LRESULT Window::handleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) const {
    switch (uMsg) {
        case WM_CLOSE: {
            WindowCloseEvent event;
            eventCallback_(event);
            return 0;
        }
        case WM_DESTROY: {
            PostQuitMessage(0);
            return 0;
        }

        case WM_SIZE: {
            if (eventCallback_) {
                WindowResizeEvent event(LOWORD(lParam), HIWORD(lParam));
                eventCallback_(event);
            }

            return 0;
        }

        case WM_KEYDOWN: {
            KeyCode code = VKToKeyCode(wParam);
            if (code != KeyCode::K_None) {
                KeyDownEvent event(code);
                eventCallback_(event);
            }
            return 0;
        }

        case WM_KEYUP: {
            KeyCode code = VKToKeyCode(wParam);
            if (code != KeyCode::K_None) {
                KeyUpEvent event(code);
                eventCallback_(event);
            }
            return 0;
        }

        case WM_PAINT: {
            ValidateRect(hwnd_, nullptr);
            return 0;
        }

        case WM_MOUSEMOVE: {
            RECT rect;
            GetClientRect(hwnd_, &rect);
            int centerX = rect.right / 2;
            int centerY = rect.bottom / 2;

            int xPos = GET_X_LPARAM(lParam);
            int yPos = GET_Y_LPARAM(lParam);

            int deltaX = xPos - centerX;
            int deltaY = yPos - centerY;

            if (deltaX == 0 && deltaY == 0) return 0;

            MouseMoveEvent event(deltaX, deltaY);
            eventCallback_(event);

            POINT center = {centerX, centerY};
            ClientToScreen(hwnd_, &center);
            SetCursorPos(center.x, center.y);

            return 0;
        }
    }

    return DefWindowProc(hwnd_, uMsg, wParam, lParam);
}

void Window::registerWindowClass() const {
    WNDCLASS wc = {};
    wc.lpfnWndProc = &WindowProc;
    wc.hInstance = hInstance_;
    wc.lpszClassName = CLASS_NAME;
    wc.style = CS_DBLCLKS;
    RegisterClass(&wc);
}

HWND Window::createMainWindow() {
    registerWindowClass();

    RECT rc = {0, 0, width_, height_};

    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

    hwnd_ = CreateWindowEx(
            0, CLASS_NAME, "lab1", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT,
            rc.right - rc.left, rc.bottom - rc.top,
            nullptr,
            nullptr,
            hInstance_,
            this
    );

    if (!hwnd_) {
        return nullptr;
    }

    SetProcessDPIAware();

    ShowWindow(hwnd_, SW_SHOWNA);
    UpdateWindow(hwnd_);

    return hwnd_;
}

void Window::processMessage() {
    MSG msg = {};
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

void Window::setEventCallback(EventCallbackFn callbackFn) {
    eventCallback_ = std::move(callbackFn);
}

KeyCode Window::VKToKeyCode(WPARAM vkCode) const {
    switch (vkCode) {
        case VK_ESCAPE:
            return KeyCode::K_Escape;
        case VK_LEFT:
            return KeyCode::K_Left;
        case VK_RIGHT:
            return KeyCode::K_Right;
        case VK_UP:
            return KeyCode::K_Up;
        case VK_DOWN:
            return KeyCode::K_Down;
        case 'W':
            return KeyCode::K_W;
        case 'A':
            return KeyCode::K_A;
        case 'S':
            return KeyCode::K_S;
        case 'D':
            return KeyCode::K_D;
        case 'Q':
            return KeyCode::K_Q;
        case 'E':
            return KeyCode::K_E;
        case 'M':
            return KeyCode::K_M;
        case VK_SPACE:
            return KeyCode::K_Space;
        case VK_RETURN:
            return KeyCode::K_Enter;
        default:
            return KeyCode::K_None;
    }
}

const HWND Window::getHwnd() const {
    return hwnd_;
}

int Window::getWidth() const {
    return width_;
}

int Window::getHeight() const {
    return height_;
}

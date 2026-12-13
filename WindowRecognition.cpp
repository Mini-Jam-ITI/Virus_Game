// Youstina Mitsho
#include "WindowRecognition.h"
#include <SFML/Graphics.hpp>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <unordered_map>

namespace {
    std::unordered_map<HWND, WNDPROC> g_origProcs;
    HWND g_lockedHwnd = nullptr;

    LRESULT CALLBACK WindowLockProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (hwnd == g_lockedHwnd) {
            if (msg == WM_SYSCOMMAND && (wParam & 0xFFF0) == SC_MOVE) {
                return 0;
            }
            if (msg == WM_NCLBUTTONDOWN && wParam == HTCAPTION) {
                SetForegroundWindow(hwnd);
                return 0;
            }
            if (msg == WM_NCLBUTTONDBLCLK && wParam == HTCAPTION) {
                return 0;
            }
            if (msg == WM_WINDOWPOSCHANGING) {
                auto* wp = reinterpret_cast<WINDOWPOS*>(lParam);
                wp->flags |= SWP_NOMOVE;
            }
        }

        auto it = g_origProcs.find(hwnd);
        WNDPROC orig = (it != g_origProcs.end()) ? it->second : DefWindowProcW;

        if (msg == WM_NCDESTROY) {
            g_origProcs.erase(hwnd);
            if (g_lockedHwnd == hwnd) {
                g_lockedHwnd = nullptr;
            }
        }

        return CallWindowProcW(orig, hwnd, msg, wParam, lParam);
    }
}
#endif

sf::RenderWindow* GetCurrentWindow(std::vector<sf::RenderWindow>& windows, sf::Vector2f playerPos) {
    for (sf::RenderWindow& window : windows) {
        if (!window.isOpen()) continue;

        sf::FloatRect bounds(
            sf::Vector2f(window.getPosition()),
            sf::Vector2f(window.getSize())
        );

        if (bounds.contains(playerPos)) {
            return &window;
        }
    }
    return nullptr;
}

void SetLockedWindow(sf::RenderWindow* window) {
#ifdef _WIN32
    if (!window || !window->isOpen()) {
        g_lockedHwnd = nullptr;
        return;
    }

    HWND hwnd = window->getNativeHandle();
    if (!hwnd) {
        g_lockedHwnd = nullptr;
        return;
    }

    if (g_origProcs.find(hwnd) == g_origProcs.end()) {
        WNDPROC orig = reinterpret_cast<WNDPROC>(
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WindowLockProc))
        );
        if (orig) {
            g_origProcs[hwnd] = orig;
        }
    }

    g_lockedHwnd = hwnd;
#else
    (void)window;
#endif
}

void SetWindowOwner(sf::RenderWindow& popup, sf::RenderWindow& owner) {
#ifdef _WIN32
    HWND popupHwnd = popup.getNativeHandle();
    HWND ownerHwnd = owner.getNativeHandle();
    if (popupHwnd && ownerHwnd) {
        SetWindowLongPtrW(popupHwnd, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(ownerHwnd));
    }
#else
    (void)popup;
    (void)owner;
#endif
}

void HideConsoleWindow() {
#ifdef _WIN32
    if (HWND consoleHwnd = GetConsoleWindow()) {
        ShowWindow(consoleHwnd, SW_HIDE);
    }
#endif
}

void BringWindowToFront(sf::RenderWindow& window) {
#ifdef _WIN32
    if (!window.isOpen()) return;
    if (HWND hwnd = window.getNativeHandle()) {
        if (IsIconic(hwnd)) {
            ShowWindow(hwnd, SW_RESTORE);
        }
        BringWindowToTop(hwnd);
        SetForegroundWindow(hwnd);
    }
#else
    (void)window;
#endif
}
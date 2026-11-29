// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only

#include "window_chrome.hpp"

#include <cyui/Core.h>
#include <imgui_impl_win32.h>
#include <windowsx.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace hub {
namespace {
constexpr int title_height = 34;
constexpr int button_width = 46;
constexpr int resize_border = 7;
constexpr std::array<LRESULT, 3> buttons{HTMINBUTTON, HTMAXBUTTON, HTCLOSE};
LRESULT pressed_button = HTNOWHERE;

struct TitleBar {
    int height;
    int button;
    int border;
    LONG width;

    TitleBar(HWND window, LONG width) : width(width) {
        const auto dpi = ImGui_ImplWin32_GetDpiScaleForHwnd(window);
        height = static_cast<int>(std::lround(title_height * dpi));
        button = static_cast<int>(std::lround(button_width * dpi));
        border = static_cast<int>(std::lround(resize_border * dpi));
    }

    LONG button_left(std::size_t index) const {
        return width - button * static_cast<LONG>(buttons.size() - index);
    }
};

bool is_caption_button(LRESULT hit) {
    return hit == HTMINBUTTON || hit == HTMAXBUTTON || hit == HTCLOSE;
}

LRESULT hit_test(HWND window, POINT point, const RECT& client) {
    if (!PtInRect(&client, point)) return HTNOWHERE;
    const TitleBar title(window, client.right);
    if (!IsZoomed(window)) {
        const bool left = point.x < title.border;
        const bool right = point.x >= client.right - title.border;
        if (point.y < title.border) return left ? HTTOPLEFT : right ? HTTOPRIGHT : HTTOP;
        if (point.y >= client.bottom - title.border) return left ? HTBOTTOMLEFT : right ? HTBOTTOMRIGHT : HTBOTTOM;
        if (left) return HTLEFT;
        if (right) return HTRIGHT;
    }
    if (point.y >= title.height) return HTCLIENT;
    for (std::size_t i = 0; i < buttons.size(); ++i) {
        if (point.x >= title.button_left(i) && point.x < title.button_left(i) + title.button) return buttons[i];
    }
    return HTCAPTION;
}

void draw_caption_glyph(ImDrawList& draw, LRESULT hit, ImVec2 center, ImU32 color, bool enlarged) {
    const float half = cyui::dp(4.5f);
    const float line = std::max(1.0f, cyui::dp(1.0f));
    const ImVec2 minimum(center.x - half, center.y - half);
    const ImVec2 maximum(center.x + half, center.y + half);
    if (hit == HTMINBUTTON) {
        draw.AddLine({minimum.x, center.y}, {maximum.x, center.y}, color, line);
    } else if (hit == HTCLOSE) {
        draw.AddLine(minimum, maximum, color, line);
        draw.AddLine({minimum.x, maximum.y}, {maximum.x, minimum.y}, color, line);
    } else if (enlarged) {
        const float offset = cyui::dp(2.5f);
        draw.AddRect({minimum.x, minimum.y + offset}, {maximum.x - offset, maximum.y}, color, 0, 0, line);
        draw.AddLine({minimum.x + offset, minimum.y}, {maximum.x, minimum.y}, color, line);
        draw.AddLine({maximum.x, minimum.y}, {maximum.x, maximum.y - offset}, color, line);
    } else {
        draw.AddRect(minimum, maximum, color, 0, 0, line);
    }
}

void release_caption_button(HWND window, POINT point) {
    const auto clicked = std::exchange(pressed_button, HTNOWHERE);
    if (GetCapture() == window) ReleaseCapture();
    RECT client{};
    if (!GetClientRect(window, &client) || hit_test(window, point, client) != clicked) return;
    const auto command = clicked == HTMINBUTTON ? SC_MINIMIZE :
        clicked == HTCLOSE ? SC_CLOSE : IsZoomed(window) ? SC_RESTORE : SC_MAXIMIZE;
    PostMessageW(window, WM_SYSCOMMAND, command, 0);
}
} // namespace

float draw_window_title_bar(HWND window) {
    RECT client{};
    if (!GetClientRect(window, &client)) return 0.0f;
    const TitleBar title(window, client.right);
    const auto origin = ImGui::GetCursorScreenPos();
    const auto& palette = cyui::palette();
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 end(origin.x + title.width, origin.y + title.height);
    draw->AddRectFilled(origin, end, palette.bg0);
    draw->AddLine({origin.x, end.y - 1}, {end.x, end.y - 1}, palette.lineStrong);

    float x = origin.x + cyui::dp(13);
    const auto text_y = [&] { return origin.y + (title.height - ImGui::GetFontSize()) / 2; };
    {
        const cyui::ScopedFont brand(cyui::boldFont());
        draw->AddText({x, text_y()}, palette.text, "CyMCPHub");
        x += ImGui::CalcTextSize("CyMCPHub").x + cyui::dp(8);
    }
    {
        const cyui::ScopedFont version(nullptr, 0.86f);
        draw->AddText({x, text_y()}, palette.textFaint, "v" CYMCP_HUB_VERSION);
    }

    POINT cursor{};
    LRESULT hovered = HTNOWHERE;
    if (GetCursorPos(&cursor) && WindowFromPoint(cursor) == window && ScreenToClient(window, &cursor))
        hovered = hit_test(window, cursor, client);
    for (std::size_t i = 0; i < buttons.size(); ++i) {
        const auto hit = buttons[i];
        const bool hot = hovered == hit;
        const float left = origin.x + title.button_left(i);
        if (hot) {
            const bool down = pressed_button == hit;
            const auto fill = hit == HTCLOSE ? (down ? cyui::rgb(0xad181e) : cyui::rgb(0xc42b31)) :
                                             (down ? palette.bg5 : palette.bg3);
            draw->AddRectFilled({left, origin.y}, {left + title.button, end.y - 1}, fill);
        }
        const auto ink = hot && hit == HTCLOSE ? cyui::rgb(0xffffff) : palette.text;
        draw_caption_glyph(*draw, hit, {left + title.button / 2.0f, origin.y + title.height / 2.0f}, ink, IsZoomed(window));
    }
    return static_cast<float>(title.height);
}

std::optional<LRESULT> handle_window_chrome(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_NCCALCSIZE:
        if (IsZoomed(window)) {
            auto& client = wparam ? reinterpret_cast<NCCALCSIZE_PARAMS*>(lparam)->rgrc[0] : *reinterpret_cast<RECT*>(lparam);
            MONITORINFO monitor{};
            monitor.cbSize = sizeof(monitor);
            RECT visible{};
            if (GetMonitorInfoW(MonitorFromRect(&client, MONITOR_DEFAULTTONEAREST), &monitor) &&
                IntersectRect(&visible, &client, &monitor.rcWork)) client = visible;
        }
        return 0;
    case WM_NCACTIVATE:
        return DefWindowProcW(window, message, wparam, -1);
    case WM_NCHITTEST: {
        POINT point{GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
        RECT client{};
        if (ScreenToClient(window, &point) && GetClientRect(window, &client)) return hit_test(window, point, client);
        break;
    }
    case WM_NCLBUTTONDOWN:
        if (is_caption_button(static_cast<LRESULT>(wparam))) {
            pressed_button = static_cast<LRESULT>(wparam);
            SetCapture(window);
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (pressed_button != HTNOWHERE) {
            release_caption_button(window, {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)});
            return 0;
        }
        break;
    case WM_CAPTURECHANGED:
        pressed_button = HTNOWHERE;
        break;
    case WM_CANCELMODE:
        if (pressed_button != HTNOWHERE) {
            pressed_button = HTNOWHERE;
            if (GetCapture() == window) ReleaseCapture();
        }
        break;
    }
    return std::nullopt;
}
} // namespace hub

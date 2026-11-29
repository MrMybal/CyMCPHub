// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <optional>
#include <windows.h>

namespace hub {
float draw_window_title_bar(HWND window);
std::optional<LRESULT> handle_window_chrome(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
} // namespace hub

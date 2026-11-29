// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cymcp/http.hpp>

#include <array>
#include <string>

namespace hub {
struct McpAccessProfile {
    cymcp::LocalAccessProfile value;
    const char* id;
    const char* label;
};

inline constexpr std::array mcp_access_profiles{
    McpAccessProfile{cymcp::LocalAccessProfile::free, "free", "Free (local)"},
    McpAccessProfile{cymcp::LocalAccessProfile::local_controlled, "local_controlled", "Local controlled"},
    McpAccessProfile{cymcp::LocalAccessProfile::token_only, "token_only", "Token only"},
    McpAccessProfile{cymcp::LocalAccessProfile::protected_access, "protected", "Protected"},
};

const McpAccessProfile& describe_profile(cymcp::LocalAccessProfile profile);

struct McpServiceSettings {
    bool start_on_launch = false;
    cymcp::LocalAccessProfile profile = cymcp::LocalAccessProfile::free;
    int port = 48786;
    cymcp::LocalAccessSettings access() const { return cymcp::local_access_settings(profile); }
    bool operator==(const McpServiceSettings&) const = default;
};

struct AppSettings {
    static constexpr std::array refresh_intervals{0, 15, 30, 60, 120, 300};
    int refresh_seconds = 60;
    bool scan_ports = true;
    McpServiceSettings service;
    bool operator==(const AppSettings&) const = default;
};

AppSettings read_app_settings();
void save_app_settings(const AppSettings& settings);
std::string mcp_service_url(int port);
} // namespace hub

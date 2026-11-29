// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only

#include "platform.hpp"

#include <ctime>
#include <fstream>

namespace hub {
fs::path portable_data_path(const fs::path& requested_root) {
    const auto root = requested_root.empty() ? executable_path().parent_path() : requested_root;
    const auto engine = root / "_cyinstall";
    const auto marker = engine / "portable.json";
    if (!fs::exists(marker)) return {};
    const auto safe = [&](const fs::path& path) {
        if (path_is_link(path)) throw std::runtime_error("Portable paths cannot use links.");
    };
    safe(root); safe(engine); safe(marker);
    const auto read = [&](const fs::path& path) {
        safe(path);
        if (!fs::is_regular_file(path) || fs::file_size(path) > 128 * 1024)
            throw std::runtime_error("Invalid portable registration.");
        std::ifstream stream(path);
        auto result = Json::parse(stream, nullptr, false);
        if (!result.is_object()) throw std::runtime_error("Invalid portable registration.");
        return result;
    };
    const auto portable = read(marker);
    const auto receipt = read(engine / "app-install.json");
    if (portable.value("portable_format", 0) != 1 || portable.value("app_id", "") != "com.cyberalien.cymcphub" ||
        receipt.value("app_id", "") != "com.cyberalien.cymcphub" || !receipt.value("portable", false) ||
        receipt.value("install_dir", "") != ".") throw std::runtime_error("Invalid CyMCPHub portable registration.");
    const auto data = root / "UserData";
    safe(data);
    if (fs::exists(data)) for (const auto& entry : fs::recursive_directory_iterator(data)) safe(entry.path());
    return data;
}

fs::path from_utf8(std::string_view value) { return fs::path(std::u8string(value.begin(), value.end())); }

std::string local_time(std::time_t time) {
    std::tm local{};
#ifdef _WIN32
    if (localtime_s(&local, &time) != 0) return {};
#else
    if (!localtime_r(&time, &local)) return {};
#endif
    char value[16]{};
    std::strftime(value, sizeof(value), "%H:%M:%S", &local);
    return value;
}
} // namespace hub

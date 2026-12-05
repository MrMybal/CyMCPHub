// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only

#include "cyinstaller.hpp"
#include "platform.hpp"

#include <cymcp/process.hpp>
#include <fstream>
#ifdef _WIN32
#include <windows.h>
#else
#include <spawn.h>
#include <unistd.h>

extern char** environ;
#endif

namespace hub {
namespace {
#ifdef _WIN32
constexpr auto cli_name = "cyinstall.exe", ui_name = "cyinstall-ui.exe";
#else
constexpr auto cli_name = "cyinstall", ui_name = "cyinstall-ui";
#endif

// Both CyInstaller's Windows and Linux relaunchers parse Windows-style quoted arguments.
std::string quote_argument(std::string_view argument) {
    std::string result = "\"";
    std::size_t slashes = 0;
    for (char c : argument) {
        if (c == '\\') { ++slashes; continue; }
        result.append(c == '"' ? 2 * slashes + 1 : slashes, '\\');
        result += c;
        slashes = 0;
    }
    result.append(2 * slashes, '\\');
    return result + '"';
}

std::string relaunch_arguments(const Options& options) {
    auto arguments = "--workspace " + quote_argument(cymcp::path_utf8(options.workspace));
    if (!options.extra_config.empty()) arguments += " --config " + quote_argument(cymcp::path_utf8(options.extra_config));
    if (!options.scan_ports) arguments += " --no-port-scan";
    arguments += options.code_mode ? " --code-mode" : " --no-code-mode";
    if (!options.documentation_index.empty())
        arguments += " --documentation-index " + quote_argument(cymcp::path_utf8(options.documentation_index));
    else arguments += " --no-documentation";
    return arguments;
}

void launch_detached(const fs::path& executable, const std::vector<std::string>& arguments) {
#ifdef _WIN32
    auto line = quote_argument(cymcp::path_utf8(executable));
    for (const auto& argument : arguments) line += ' ' + quote_argument(argument);
    auto command = from_utf8(line).wstring();
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    const auto directory = executable.parent_path();
    constexpr DWORD flags = CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP;
    if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE,
                        flags | CREATE_BREAKAWAY_FROM_JOB, nullptr, directory.c_str(), &startup, &process) &&
        !CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE,
                        flags, nullptr, directory.c_str(), &startup, &process))
        throw cymcp::Error("InstallerLaunch", "Could not start CyInstaller (Windows error " + std::to_string(GetLastError()) + ").");
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
#else
    auto storage = arguments;
    storage.insert(storage.begin(), cymcp::path_utf8(executable));
    std::vector<char*> argv;
    for (auto& argument : storage) argv.push_back(argument.data());
    argv.push_back(nullptr);
    posix_spawnattr_t attributes;
    if (posix_spawnattr_init(&attributes) != 0)
        throw cymcp::Error("InstallerLaunch", "Could not initialize the CyInstaller process.");
    pid_t pid = 0;
    auto error = posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETPGROUP);
    if (error == 0) error = posix_spawn(&pid, executable.c_str(), nullptr, &attributes, argv.data(), environ);
    posix_spawnattr_destroy(&attributes);
    if (error != 0)
        throw cymcp::Error("InstallerLaunch", "Could not start CyInstaller (process error " + std::to_string(error) + ").");
#endif
}
} // namespace

CyInstaller::CyInstaller(fs::path root) {
    if (root.empty() || !root.is_absolute()) return;
    directory_ = std::move(root) / "_cyinstall";
    cli_ = directory_ / cli_name;
    ui_ = directory_ / ui_name;
}

bool CyInstaller::managed() const {
#ifdef __APPLE__
    return false;
#else
    std::error_code error;
    if (directory_.empty() || !fs::is_regular_file(cli_, error)) return false;
    try {
        std::ifstream file(directory_ / "app-install.json");
        const auto receipt = Json::parse(file, nullptr, false);
        if (!receipt.is_object() || receipt.value("app_id", "") != "com.cyberalien.cymcphub") return false;
        if (receipt.value("portable", false)) return !path_is_link(cli_) && !path_is_link(ui_) &&
            !portable_data_path(directory_.parent_path()).empty();
        const auto installed = from_utf8(receipt.value("install_dir", ""));
        return installed.is_absolute() && same_path(fs::weakly_canonical(installed), fs::weakly_canonical(directory_.parent_path()));
    } catch (...) { return false; }
#endif
}

InstallerResult CyInstaller::run(const std::vector<std::string>& arguments,
                                  const cymcp::Cancellation& cancellation) const {
    if (!managed()) throw cymcp::Error("InstallerMissing", "Install or repair CyMCPHub with CyInstaller.");
    cymcp::ProcessOptions options;
    options.executable = cli_;
    options.cwd = directory_;
    options.arguments = {"--json", "--non-interactive"};
    if (!portable_data_path(directory_.parent_path()).empty()) {
        options.arguments.insert(options.arguments.end(), {"--portable-dir", cymcp::path_utf8(directory_.parent_path())});
    }
    options.arguments.insert(options.arguments.end(), arguments.begin(), arguments.end());
    options.max_line_bytes = 2 * 1024 * 1024;
    cymcp::Process process(options);
    process.close_input();
    cymcp::ProcessLine line;
    Json result;
    std::string diagnostic;
    while (process.next(line, cancellation)) {
        if (line.stderr_stream) {
            diagnostic = cymcp::redact_error_message(line.text);
            continue;
        }
        auto event = Json::parse(line.text, nullptr, false);
        if (event.is_object() && event.value("type", Json()) == "result") result = std::move(event);
    }
    const auto code = process.wait(cancellation);
    if (!result.is_object())
        throw cymcp::Error("InstallerResponse", diagnostic.empty()
            ? "CyInstaller returned no result (exit " + std::to_string(code) + ")." : diagnostic);
    if (result.value("code", Json()) != code)
        throw cymcp::Error("InstallerResponse", "CyInstaller returned inconsistent result and exit codes.");
    return {code, std::move(result)};
}

void CyInstaller::apply(std::string_view version, const Options& options) const {
    if (!managed()) throw cymcp::Error("InstallerMissing", "Install or repair CyMCPHub with CyInstaller.");
    std::vector<std::string> arguments{"--non-interactive", "--yes"};
    if (!portable_data_path(directory_.parent_path()).empty())
        arguments.insert(arguments.end(), {"--portable-dir", cymcp::path_utf8(directory_.parent_path())});
    arguments.insert(arguments.end(), {"update", "--apply",
                           "--version", std::string(version), "--wait-pid", std::to_string(process_id()),
                           "--relaunch", "--relaunch-args", relaunch_arguments(options)});
    launch_detached(cli_, arguments);
}

void CyInstaller::show_rollback(const Options& options) const {
    if (!fs::is_regular_file(ui_)) throw cymcp::Error("InstallerMissing", "The CyInstaller recovery window is missing.");
    std::vector<std::string> arguments;
    if (!portable_data_path(directory_.parent_path()).empty())
        arguments.insert(arguments.end(), {"--portable-dir", cymcp::path_utf8(directory_.parent_path())});
    arguments.insert(arguments.end(), {"startup", "--wait-pid", std::to_string(process_id()), "--relaunch",
                          "--relaunch-args", relaunch_arguments(options)});
    launch_detached(ui_, arguments);
}
} // namespace hub

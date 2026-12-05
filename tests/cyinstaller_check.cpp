// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only

#include "cyinstaller.hpp"
#include "platform.hpp"

#include <iostream>
#include <fstream>

static int check(const std::vector<std::string>& arguments) {
    const auto argc = arguments.size();
    try {
        if (argc == 2 && arguments[1] == "--data-path") {
            std::cout << cymcp::path_utf8(hub::data_path()) << '\n';
            return 0;
        }
        if (argc == 1) {
            const auto root = hub::fs::temp_directory_path() / ("cymcphub-portable-" + cymcp::random_token(16));
            hub::fs::create_directories(root / "_cyinstall");
            if (!hub::portable_data_path(root).empty()) throw std::runtime_error("Unmarked build cannot be portable.");
            std::ofstream(root / "_cyinstall/portable.json") << R"({"portable_format":1,"app_id":"com.cyberalien.cymcphub"})";
            std::ofstream(root / "_cyinstall/app-install.json") << R"({"portable":true,"install_dir":".","app_id":"com.cyberalien.cymcphub"})";
            if (hub::portable_data_path(root) != root / "UserData") throw std::runtime_error("Portable data must resolve from the executable root.");
            std::ofstream(root / "_cyinstall/app-install.json") << R"({"portable":true,"install_dir":"../other","app_id":"com.cyberalien.cymcphub"})";
            bool rejected = false;
            try { (void)hub::portable_data_path(root); } catch (...) { rejected = true; }
            if (!rejected) throw std::runtime_error("Escaping portable receipt was accepted.");
            hub::fs::remove_all(root);
            if (hub::CyInstaller({}).managed()) throw std::runtime_error("No root cannot be a managed install.");
            const auto relaunch = hub::parse_arguments({"CyMCPHub", "--cy-updated-from", "0.3.3", "--no-port-scan", "--tray",
                "--no-code-mode", "--no-documentation"});
            if (relaunch.updated_from != "0.3.3" || relaunch.options.scan_ports || !relaunch.tray ||
                relaunch.options.code_mode || !relaunch.options.documentation_index.empty())
                throw std::runtime_error("CyInstaller relaunch arguments were not restored.");
            return 0;
        }
        if (argc < 3) throw std::runtime_error("Provide an isolated installation root and a CyInstaller command.");
        const hub::CyInstaller installer(hub::from_utf8(arguments[1]));
        if (!installer.managed()) throw std::runtime_error("CyInstaller registration is missing.");
        if (argc == 5 && arguments[2] == "apply") {
            installer.apply(arguments[3], {hub::from_utf8(arguments[4]), {}, false});
            return 0;
        }
        cymcp::Cancellation cancel;
        // Native updates flush the payload and its backup before committing receipts.
        cancel.deadline = cymcp::Clock::now() + std::chrono::seconds(120);
        auto result = installer.run({arguments.begin() + 2, arguments.end()}, cancel);
        std::cout << result.event.dump() << '\n';
        return result.code;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    std::vector<std::string> arguments;
    for (int i = 0; i < argc; ++i) arguments.push_back(cymcp::path_utf8(hub::fs::path(argv[i])));
    return check(arguments);
}
#else
int main(int argc, char** argv) { return check({argv, argv + argc}); }
#endif

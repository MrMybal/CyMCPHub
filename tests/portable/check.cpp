// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#include "tool_access.hpp"
#include <fstream>
#include <iostream>

using hub::Json;
void require(bool ok) { if (!ok) throw std::runtime_error("Portable gateway check failed"); }
int main() {
    const auto root = hub::fs::temp_directory_path() / ("hub-portable-" + cymcp::random_token(16));
    try {
        require(hub::fs::create_directory(root));
        std::ofstream(root / "guide.md") << "intro\nerror first\ncontext\nerror second\nend\n";
        std::ofstream(root / "index.json") << R"({"enabled":true,"entries":[{"id":"ai","title":"Guide","uri":"hub://docs/ai","kind":"ai","format":"markdown","path":"guide.md"}]})";
        hub::Options options;
        options.documentation_index = root / "index.json";
        for (const bool code_mode : {false, true}) {
#ifndef CYMCP_HAS_CODE_MODE
            if (code_mode) continue;
#endif
            options.code_mode = code_mode;
            int calls = 0;
            auto registry = std::make_shared<cymcp::Registry>(cymcp::Policy::allow_all());
            registry->add({"app.value", "Return useful lines", {{"type", "object"}}, Json::object(), true,
                [&](const auto&, const auto& context) {
                    context.cancellation.check();
                    ++calls;
                    return Json("intro\nerror first\ncontext\nerror second\nend\n");
                }});
            auto access = hub::make_tool_access(registry, options);
            require(access.tools->invoke("cy_tools_search", {{"view", "categories"}}).at("total_functions") == 1);
            require(access.tools->invoke("cy_tools_describe", {{"name", "app.value"}}).contains("inputSchema"));
            auto docs = access.tools->invoke("cy_tools_search", {{"view", "documentation"}, {"kind", "ai"}});
            require(docs.at("documentation")[0].at("readable") == true && calls == 0);
            require(access.tools->invoke("cy_resources_read", {{"uri", "hub://docs/ai"}}).dump().find("intro") != std::string::npos);
            Json grep = {{"text", "error"}, {"limit", 1}, {"context_lines", 1}};
            auto first = access.tools->invoke("cy_tools_call", {{"name", "app.value"}, {"grep", grep}});
            grep["uri"] = first.at("resource").at("uri");
            grep["cursor"] = first.at("nextCursor");
            auto second = access.tools->invoke("cy_resources_grep", grep);
            require(first.at("matches")[0].at("line") == 2 && second.at("matches")[0].at("line") == 4 && calls == 1);
            if (code_mode) {
                auto result = access.tools->invoke("cy_tools_execute", {{"code",
                    "const a = await tools.call('app.value',{}); const b = await tools.call('app.value',{}); return a===b;"}});
                require(result.at("result") == true && result.at("calls") == 2 && calls == 3);
            }
            std::cout << "Portable gateway passed; Code Mode=" << code_mode << '\n';
        }
        hub::fs::remove(root / "guide.md");
        hub::fs::remove(root / "index.json");
        hub::fs::remove(root);
        return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}

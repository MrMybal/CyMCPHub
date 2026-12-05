// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only

#include "resident_service.hpp"
#include "platform.hpp"

#include <fstream>
#include <iostream>

namespace {
using hub::Json;
constexpr char token[] = "resident-test-credential-only-32-bytes";
constexpr char protocol[] = "2025-11-25";

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

cymcp::HttpResponse rpc(const std::string& url, const char* method, Json params, const std::string& bearer,
                        const cymcp::Cancellation& cancellation) {
    cymcp::HttpRequest request;
    request.method = "POST";
    request.url = url;
    request.headers = {{"Content-Type", "application/json"}, {"MCP-Protocol-Version", protocol}};
    if (!bearer.empty()) request.headers["Authorization"] = "Bearer " + bearer;
    request.body = Json{{"jsonrpc", "2.0"}, {"id", 1}, {"method", method}, {"params", std::move(params)}}.dump();
    return cymcp::HttpClient().perform(request, cancellation);
}

const Json initialize = {{"protocolVersion", protocol}, {"capabilities", Json::object()},
                         {"clientInfo", {{"name", "resident-test"}, {"version", "1"}}}};

void check_inventory(const hub::fs::path& cli, const hub::fs::path& workspace, const std::string& url, bool requires_token,
                     const cymcp::Cancellation& cancellation) {
    cymcp::ProcessOptions options;
    options.executable = cli;
    options.arguments = {"--workspace", cymcp::path_utf8(workspace), "--list"};
    const auto home = cymcp::path_utf8(workspace);
    options.environment = {{"HOME", home}, {"USERPROFILE", home}, {"APPDATA", home}, {"LOCALAPPDATA", home},
                           {"CODEX_HOME", home}, {"XDG_CONFIG_HOME", home}, {"CYMCP_HUB_DATA", home}};
    cymcp::Process child(options);
    child.close_input();
    std::string output;
    cymcp::ProcessLine line;
    while (child.next(line, cancellation)) {
        if (!line.stderr_stream) output += line.text + '\n';
    }
    require(child.wait(cancellation) == 0, "inventory command succeeded");
    const auto inventory = Json::parse(output);
    if (!inventory.at("inventory").at("portInventoryAvailable").get<bool>()) {
        std::cout << "Port inventory unavailable on this host\n";
        return;
    }
    for (const auto& connector : inventory.at("servers")) {
        if (connector.at("connection").value("url", std::string{}) != url) continue;
        require(connector.at("source") == "Local TCP", "automatic TCP discovery");
        require(connector.at("serverName") == "CyMCPHub" && connector.at("serverVersion") == cymcp::version,
                "inventory identifies the resident HTTP service");
        require(connector.at("status") == (requires_token ? "authentication_required" : "verified"),
                "inventory distinguishes protected and open MCP");
        return;
    }
    throw std::runtime_error("Hub TCP inventory did not find the resident MCP service");
}

void check_profile(const hub::McpAccessProfile& profile, const hub::fs::path& cli, const hub::fs::path& workspace) {
    const auto access = cymcp::local_access_settings(profile.value);
    const auto journal = std::make_shared<hub::Journal>();
    hub::HubHttpServer server({workspace, {}, false}, journal, token, access);
    const auto port = server.start(0);
    const std::string origin = "http://127.0.0.1:" + std::to_string(port);
    const auto url = origin + "/mcp";
    cymcp::Cancellation cancellation;
    cancellation.deadline = cymcp::Clock::now() + std::chrono::seconds(20);

    cymcp::HttpRequest request;
    request.url = origin + "/.well-known/cymcp";
    const auto response = cymcp::HttpClient().perform(request, cancellation);
    const Json advertisement = {{"protocol", "mcp"}, {"path", "/mcp"}, {"name", "CyMCPHub"},
                                {"version", cymcp::version}, {"requiresToken", access.require_token}};
    require(response.status == 200 && Json::parse(response.body) == advertisement,
            "public advertisement contains only identity and authentication metadata");
    using cymcp::LocalMcpStatus;
    const auto probe = cymcp::probe_local_mcp(url, cancellation);
    require(probe.status == (access.require_token ? LocalMcpStatus::authentication_required : LocalMcpStatus::active) &&
                probe.name == "CyMCPHub" && probe.version == cymcp::version, "SDK probe identifies the service and its access");
    if (access.require_token) {
        require(probe.advertised, "the SDK found the protected service through its public advertisement");
        require(rpc(url, "initialize", initialize, "", cancellation).status == 401, "missing MCP token is rejected");
        require(rpc(url, "initialize", initialize, "invalid", cancellation).status == 401, "invalid MCP token is rejected");
    }

    cymcp::McpClient client(url, access.require_token ? token : "");
    client.connect(cancellation);
    require(!client.list_tools(cancellation).empty(), "connected client lists the Hub's tools");
    const auto scan = client.call_tool("cy_tools_call", {{"name", "sdk.scan"}, {"arguments", {{"path", "."}, {"includePath", false}}}}, cancellation);
    bool sdk_found = false, cli_found = false;
    for (const auto& finding : scan.at("structuredContent").at("findings")) {
        sdk_found |= finding.at("name") == "CyMCPSDK";
        cli_found |= finding.at("name") == "Codex";
    }
    require(sdk_found && cli_found, "SDK/CLI scan detects the actual workspace fixtures");
    const Json skill = {{"path", "SKILL.md"}};
    const auto written = client.call_tool("cy_tools_call", {{"name", "skills.import"}, {"arguments", skill}}, cancellation);
    require(written.at("isError") == access.control_operations, "MCP policy controls skill writes");
    if (access.control_operations) {
        const auto error = Json::parse(written.at("content").at(0).at("text").get<std::string>());
        require(error.at("code") == "AccessDenied", "controlled profiles explicitly deny writes");
    } else {
        require(written.at("structuredContent").at("name") == "resident-fixture", "skill import executes");
    }

    const auto api = origin + "/v1";
    require(rpc(api, "initialize", initialize, "", cancellation).status == 401, "/v1 always requires authentication");
    const auto v1_init = rpc(api, "initialize", initialize, token, cancellation);
    require(v1_init.status == 200 && Json::parse(v1_init.body).contains("result"), "/v1 accepts the existing credential");
    const auto v1_write = rpc(api, "tools/call", {{"name", "cy_tools_call"},
        {"arguments", {{"name", "skills.import"}, {"arguments", skill}}}}, token, cancellation);
    require(v1_write.status == 200 && Json::parse(v1_write.body).at("result").at("isError") == false,
            "authenticated /v1 retains its write access");

    if (profile.value == cymcp::LocalAccessProfile::free || profile.value == cymcp::LocalAccessProfile::protected_access)
        check_inventory(cli, workspace, url, access.require_token, cancellation);
    std::cout << "Verified " << profile.id << '\n';
}
} // namespace

int main(int argc, char** argv) {
    try {
        require(argc == 2, "expected the Hub's MCP inventory executable");
        cymcp::PrivateFile project("CMakeLists.txt", "target_link_libraries(fixture PRIVATE CyMCP::MCP)\n");
        const auto workspace = project.path().parent_path();
        std::ofstream(workspace / "codex.cmd") << "@echo off\n";
        std::ofstream(workspace / "SKILL.md") <<
            "---\nname: resident-fixture\ndescription: Inspect the test project.\n---\n\nRead CMakeLists.txt.\n";
#ifdef _WIN32
        _wputenv_s(L"CYMCP_HUB_DATA", workspace.c_str());
#else
        setenv("CYMCP_HUB_DATA", workspace.c_str(), 1);
#endif
        for (const auto& profile : hub::mcp_access_profiles)
            check_profile(profile, hub::from_utf8(argv[1]), workspace);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

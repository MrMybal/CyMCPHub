// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only

#include "resident_service.hpp"
#include "platform.hpp"
#include <fstream>

#ifdef _WIN32
#include <windows.h>
#include <wincrypt.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace hub {
namespace {
#ifdef _WIN32
constexpr wchar_t registry_path[] = L"Software\\CyberAlien\\CyMCPHub";

std::string read_token() {
    std::vector<BYTE> bytes;
    const auto portable = portable_data_path();
    if (!portable.empty()) {
        const auto path = portable / "mcp-service" / "token.dpapi";
        std::error_code error;
        const auto size = fs::file_size(path, error);
        if (error || !size || size > 8192) return {};
        std::ifstream file(path, std::ios::binary);
        bytes.resize(static_cast<std::size_t>(size));
        if (!file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size))) return {};
    } else {
    DWORD size = 0;
    if (RegGetValueW(HKEY_CURRENT_USER, registry_path, L"McpToken", RRF_RT_REG_BINARY, nullptr, nullptr, &size) != ERROR_SUCCESS ||
        !size || size > 8192) return {};
    bytes.resize(size);
    if (RegGetValueW(HKEY_CURRENT_USER, registry_path, L"McpToken", RRF_RT_REG_BINARY, nullptr, bytes.data(), &size) != ERROR_SUCCESS) return {};
    }
    DATA_BLOB encrypted{static_cast<DWORD>(bytes.size()), bytes.data()}, plain{};
    if (!CryptUnprotectData(&encrypted, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &plain)) return {};
    const std::unique_ptr<void, decltype(&LocalFree)> buffer(plain.pbData, LocalFree);
    return std::string(reinterpret_cast<const char*>(plain.pbData), plain.cbData);
}

void save_token(std::string& token) {
    if (const auto portable = portable_data_path(); !portable.empty()) {
        const auto directory = portable / "mcp-service";
        fs::create_directories(directory);
        DATA_BLOB plain{static_cast<DWORD>(token.size()), reinterpret_cast<BYTE*>(token.data())}, encrypted{};
        if (!CryptProtectData(&plain, L"CyMCPHub portable MCP", nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &encrypted))
            throw std::runtime_error("Cannot protect portable MCP credential");
        const std::unique_ptr<void, decltype(&LocalFree)> buffer(encrypted.pbData, LocalFree);
        auto file = cymcp::open_private_output_file(directory / "token.dpapi");
        if (std::fwrite(encrypted.pbData, 1, encrypted.cbData, file.get()) != encrypted.cbData || std::fflush(file.get()) != 0)
            throw std::runtime_error("Cannot save portable MCP credential");
        return;
    }
    HKEY key = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, registry_path, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS)
        throw std::runtime_error("Cannot create MCP service settings");
    const std::unique_ptr<std::remove_pointer_t<HKEY>, decltype(&RegCloseKey)> registry(key, RegCloseKey);
    DATA_BLOB plain{static_cast<DWORD>(token.size()), reinterpret_cast<BYTE*>(token.data())}, encrypted{};
    if (!CryptProtectData(&plain, L"CyMCPHub MCP", nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &encrypted))
        throw std::runtime_error("Cannot protect MCP service credential");
    const std::unique_ptr<void, decltype(&LocalFree)> buffer(encrypted.pbData, LocalFree);
    if (RegSetValueExW(registry.get(), L"McpToken", 0, REG_BINARY, encrypted.pbData, encrypted.cbData) != ERROR_SUCCESS)
        throw std::runtime_error("Cannot save MCP service credential");
}
#else
fs::path service_directory() { return data_path() / "mcp-service"; }

std::string read_token() {
    const int file = open((service_directory() / "token").c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK);
    if (file < 0) return {};
    struct stat properties{};
    char token[1025]{};
    const auto length = fstat(file, &properties) == 0 && S_ISREG(properties.st_mode) &&
                        properties.st_uid == getuid() && !(properties.st_mode & 0077) ? read(file, token, sizeof(token)) : -1;
    close(file);
    if (length < 32 || length > 1024) return {};
    return std::string(token, static_cast<std::size_t>(length));
}

void save_token(std::string& token) {
    const auto directory = service_directory();
    fs::create_directories(directory.parent_path());
    cymcp::private_directory(directory);
    auto file = cymcp::open_private_output_file(directory / "token");
    if (std::fwrite(token.data(), 1, token.size(), file.get()) != token.size() || std::fflush(file.get()) != 0)
        throw std::runtime_error("Cannot save MCP service credential");
}
#endif
} // namespace

HubHttpServer::HubHttpServer(Options options, std::shared_ptr<Journal> journal, const std::string& token,
                             cymcp::LocalAccessSettings access)
    : access_(make_tool_access(make_hub_registry(options, std::move(journal), access.control_operations), options)),
      mcp_(*access_.tools, "CyMCPHub", [&] {
          cymcp::McpServerOptions settings;
          settings.resources = access_.resources;
          return settings;
      }()) {
    const auto dispatch = [this](const Json& request, const cymcp::CallContext& context) {
        return mcp_.handle(request, context);
    };
    cymcp::LocalMcpEndpoint endpoint;
    endpoint.name = "CyMCPHub";
    endpoint.version = cymcp::version;
    endpoint.requires_token = [access] { return access.require_token; };
    endpoint.handler = [dispatch, access](const Json& request, const cymcp::CallContext& context) {
        if (!access.control_operations) return dispatch(request, context);
        auto scoped = context;
        scoped.principal = std::string(controlled_mcp_principal) + ':' + context.principal;
        return dispatch(request, scoped);
    };
    http_ = std::make_unique<cymcp::LocalHttpServer>(token, dispatch, 4, cymcp::provider_message_limit,
                                                    std::move(endpoint));
}

HubHttpServer::~HubHttpServer() {
    mcp_.cancel_all();
    http_->stop();
}

int HubHttpServer::start(int port) { return http_->start(port); }

void ResidentService::start(const Options& options, const McpServiceSettings& settings) {
    auto token = read_token();
    if (token.size() < 32) {
        token = cymcp::random_token();
        save_token(token);
    }
    auto server = std::make_unique<HubHttpServer>(options, journal_, token, settings.access());
    const auto port = server->start(settings.port);
    token_ = std::move(token);
    options_ = options;
    settings_ = settings;
    settings_.port = port;
    server_ = std::move(server);
    error_.clear();
    journal_->add("CyMCPHub", "mcp/service", "OK", mcp_service_url(port));
}

void ResidentService::stop() {
    server_.reset();
    token_.clear();
    error_.clear();
    journal_->add("CyMCPHub", "mcp/service", "Stopped");
}

void ResidentService::set_running(bool enabled, const Options& options, const McpServiceSettings& settings) {
    if (running() == enabled) return;
    try {
        if (enabled) start(options, settings);
        else stop();
    } catch (const std::exception& error) {
        error_ = cymcp::redact_error_message(error.what());
        journal_->add("CyMCPHub", "mcp/service", "Error", error_);
    }
}

void ResidentService::sync_options(const Options& options, const McpServiceSettings& settings) {
    if (!running() || (options.workspace == options_.workspace && options.extra_config == options_.extra_config &&
                       options.scan_ports == options_.scan_ports && settings.port == settings_.port &&
                       options.code_mode == options_.code_mode && options.documentation_index == options_.documentation_index &&
                       settings.profile == settings_.profile)) return;
    stop();
    set_running(true, options, settings);
}

Json ResidentService::configuration() const {
    Json connector = {{"type", "http"}, {"url", mcp_service_url(settings_.port)}};
    if (settings_.access().require_token && !token_.empty()) connector["headers"] = {{"Authorization", "Bearer " + token_}};
    return {{"mcpServers", {{"cymcphub", std::move(connector)}}}};
}
} // namespace hub

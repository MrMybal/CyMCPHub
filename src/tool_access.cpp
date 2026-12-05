// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#include "tool_access.hpp"
#include <cymcp/insight.hpp>
#ifdef CYMCP_HAS_CODE_MODE
#include <cymcp/code_mode.hpp>
#endif
#include <fstream>
#include <optional>

namespace hub {
namespace {
constexpr std::size_t document_limit = 16 * 1024 * 1024;

std::string read_file(const fs::path& path, std::size_t limit) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw cymcp::Error("DocumentationUnavailable", "Cannot open configured documentation file");
    std::string bytes;
    char buffer[8192];
    while (file.read(buffer, sizeof(buffer)) || file.gcount()) {
        if (static_cast<std::size_t>(file.gcount()) > limit - bytes.size())
            throw cymcp::Error("ResourceLimit", "Configured documentation file exceeds its limit");
        bytes.append(buffer, static_cast<std::size_t>(file.gcount()));
    }
    if (!file.eof()) throw cymcp::Error("DocumentationUnavailable", "Cannot read configured documentation file");
    return bytes;
}

void configure_documentation(const fs::path& config_path, cymcp::ToolGatewayOptions& gateway,
                             const std::shared_ptr<cymcp::ResourceRegistry>& resources) {
    if (config_path.empty()) return;
    // Only the small metadata index is read here. Document bodies are lazy snapshots.
    const auto config = cymcp::parse_json(read_file(config_path, 1024 * 1024));
    if (!config.at("enabled").get<bool>()) return;
    const auto& entries = config.at("entries");
    if (!entries.is_array() || entries.empty() || entries.size() > 1024)
        throw cymcp::Error("InvalidArgument", "Documentation requires 1 to 1024 entries");
    for (const auto& entry : entries) {
        cymcp::DocumentationLink link;
        link.id = entry.at("id").get<std::string>();
        link.title = entry.at("title").get<std::string>();
        link.uri = entry.at("uri").get<std::string>();
        link.kind = entry.value("kind", "app");
        link.format = entry.value("format", "link");
        link.mime_type = entry.value("mime_type", "text/plain");
        link.description = entry.value("description", "");
        link.language = entry.value("language", "");
        link.version = entry.value("version", "");
        if (entry.contains("path")) {
            // Explicit host configuration grants this one file; never follow agent-supplied paths.
            const auto path = fs::absolute(config_path.parent_path() /
                fs::path([&] {
                    const auto value = entry.at("path").get<std::string>();
                    return std::u8string(value.begin(), value.end());
                }())).lexically_normal();
            std::error_code error;
            const auto size = fs::file_size(path, error);
            if (error || size > document_limit)
                throw cymcp::Error("DocumentationUnavailable", "Invalid configured documentation file size");
            struct Snapshot {
                std::mutex mutex;
                std::optional<std::string> bytes;
            };
            auto snapshot = std::make_shared<Snapshot>();
            cymcp::Resource resource;
            resource.uri = link.uri;
            resource.name = link.title;
            resource.description = link.description;
            resource.mime_type = link.mime_type;
            resource.size = static_cast<std::size_t>(size);
            resource.read = [snapshot, path, size](std::size_t offset, std::size_t length,
                                                  const cymcp::CallContext& context) {
                context.cancellation.check();
                std::lock_guard lock(snapshot->mutex);
                if (!snapshot->bytes) {
                    auto bytes = read_file(path, document_limit);
                    if (bytes.size() != size)
                        throw cymcp::Error("DocumentationChanged", "Restart the service after changing documentation");
                    snapshot->bytes = std::move(bytes);
                }
                context.cancellation.check();
                return snapshot->bytes->substr(std::min(offset, snapshot->bytes->size()), length);
            };
            resources->add(std::move(resource));
        }
        gateway.documentation.push_back(std::move(link));
    }
}
} // namespace

ToolAccess make_tool_access(std::shared_ptr<const cymcp::Registry> registry, const Options& options) {
    CYMCP_INSIGHT_SCOPE("Hub/Gateway/Create");
    cymcp::ToolGatewayOptions gateway_options;
    auto resources = std::make_shared<cymcp::ResourceRegistry>(cymcp::Policy::allow_all(), gateway_options.resources);
    configure_documentation(options.documentation_index, gateway_options, resources);
    if (options.code_mode) {
#ifdef CYMCP_HAS_CODE_MODE
        cymcp::CodeModeOptions code_options;
        code_options.gateway = std::move(gateway_options);
        cymcp::CodeModeGateway gateway(std::move(registry), std::move(code_options), resources);
        return {gateway.tools(), gateway.resources()};
#else
        throw cymcp::Error("Unsupported", "Code Mode requires a build with CYMCP_BUILD_CODE_MODE=ON");
#endif
    }
    cymcp::ToolGateway gateway(std::move(registry), std::move(gateway_options), resources);
    return {gateway.tools(), gateway.resources()};
}
} // namespace hub

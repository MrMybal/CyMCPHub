// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#include "tool_access.hpp"
#include "hub_service.hpp"
#include "trace_session.hpp"
#if CYMCP_INSIGHT_ENABLED
#include <CyInsightLib/Trace.hpp>
#include <set>
#endif
#include <cymcp/mcp.hpp>
#include <fstream>
#include <iostream>

namespace {
using hub::Json;
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
template<class F> void error(const char* code, F action) {
    try { action(); } catch (const cymcp::Error& e) { require(e.code == code, e.what()); return; }
    throw std::runtime_error("Expected a rejected operation");
}
void check(bool code_mode) {
    cymcp::PrivateFile config("index.json", "{}");
    const auto root = config.path().parent_path();
    const auto guide = root / "guide.md";
    const std::string body = "intro\nERROR first\ncontext\nerror second\nend\n";
    std::ofstream(guide, std::ios::binary) << body;
    Json entries = Json::array({
        {{"id", "ai"}, {"title", "Agent guide"}, {"uri", "hub://docs/ai"}, {"kind", "ai"},
         {"format", "markdown"}, {"path", "guide.md"}},
        {{"id", "manual"}, {"title", "Full CyDoc manual"},
         {"uri", "file:///docs/Documentation.html#/fr/mcp"}, {"format", "cydoc"}}});
    for (const auto* format : {"html", "pdf", "openapi", "custom"})
        entries.push_back({{"id", format}, {"title", format}, {"uri", "https://example.invalid/" + std::string(format)}, {"format", format}});
    std::ofstream(config.path()) << Json{{"enabled", true}, {"entries", entries}};
    hub::Options options{root, {}, false};
    options.code_mode = code_mode;
    options.documentation_index = config.path();
    std::atomic_int calls{0};
    auto native = std::make_shared<cymcp::Registry>(cymcp::Policy([](const auto& context, const auto& name, const auto&) {
        return context.principal == "owner" && name != "test.denied" ? cymcp::Decision::allow : cymcp::Decision::deny;
    }));
    const Json schema = {{"type", "object"}, {"properties", {{"value", {{"type", "integer"}}}}},
                         {"required", {"value"}}, {"additionalProperties", false}};
    native->add({"test.double", "Double a number for chained calls", schema, schema, true,
        [&](const Json& args, const cymcp::CallContext& context) {
            context.cancellation.check();
            require(context.request_id == "gateway-test" && context.transport_scope == "test", "context preserved");
            ++calls;
            return Json{{"value", args.at("value").get<int>() * 2}};
        }});
    native->add({"test.write", "Fixture mutation with text result", {{"type", "object"}}, Json::object(), false,
        [&](const auto&, const auto& context) { context.cancellation.check(); ++calls; return Json(body); }});
    native->add({"test.denied", "Denied fixture", {{"type", "object"}}, Json::object(), false,
        [&](const auto&, const auto&) { ++calls; return Json::object(); }});
    const auto access = hub::make_tool_access(native, options);
    const auto& tools = access.tools;
    cymcp::CallContext owner;
    owner.principal = "owner";
    owner.request_id = "gateway-test";
    owner.transport_scope = "test";
    const auto invoke = [&](const char* name, Json args) { return tools->invoke(name, args, owner); };
    require(tools->size() == (code_mode ? 6 : 5), "bounded bootstrap");
    require(tools->describe().dump().find("example.invalid") == std::string::npos, "links absent from bootstrap");
    const auto categories = invoke("cy_tools_search", {{"view", "categories"}});
    require(categories.at("total_functions") == 3 && categories.at("categories")[0].at("functions") == 3, "category counts");
    require(invoke("cy_tools_search", {{"category", "test"}, {"query", "chained"}}).at("tools").size() == 1, "scoped descriptions searchable");
    require(invoke("cy_tools_search", {{"category", "missing"}}).at("tools").empty(), "exact category");
    require(invoke("cy_tools_describe", {{"name", "test.double"}}).at("inputSchema") == schema, "original schema");
    require(calls == 0, "discovery never invokes operations");
    require(invoke("cy_tools_call", {{"name", "test.double"}, {"arguments", {{"value", 3}}}}).at("value") == 6, "simple API call");
    error("InvalidParameters", [&] { invoke("cy_tools_call", {{"name", "test.double"}, {"arguments", {{"value", "bad"}}}}); });
    error("AccessDenied", [&] { invoke("cy_tools_call", {{"name", "test.denied"}}); });
    Json grep = {{"text", "error"}, {"ignore_case", true}, {"limit", 1}, {"context_lines", 1}};
    auto page = invoke("cy_tools_call", {{"name", "test.write"}, {"grep", grep}});
    require(page.at("matches").size() == 1 && page.at("matches")[0].at("before").size() == 1 &&
            page.at("matches")[0].at("after").size() == 1, "native grep with context");
    const auto uri = page.at("resource").at("uri");
    const int after_write = calls;
    auto next = grep;
    next["uri"] = uri;
    next["cursor"] = page.at("nextCursor");
    page = invoke("cy_resources_grep", next);
    require(page.at("matches").size() == 1 && calls == after_write, "pagination does not replay mutation");
    auto other = owner;
    other.principal = "other";
    error("ResourceNotFound", [&] { tools->invoke("cy_resources_read", {{"uri", uri}}, other); });
    auto cancelled = owner;
    cancelled.cancellation = {};
    cancelled.cancellation.cancel();
    error("Cancelled", [&] { tools->invoke("cy_tools_call", {{"name", "test.write"}}, cancelled); });
    require(calls == after_write, "cancellation does not invoke mutation");
    // Removing the file proves metadata discovery and gateway construction did not load it.
    hub::fs::remove(guide);
    const auto docs = invoke("cy_tools_search", {{"view", "documentation"}});
    require(docs.at("total_documents") == 6, "all documented formats indexed");
    const auto ai = invoke("cy_tools_search", {{"view", "documentation"}, {"kind", "ai"}});
    require(ai.at("documentation")[0].at("readable") == true, "explicit resource registered");
    error("DocumentationUnavailable", [&] { invoke("cy_resources_read", {{"uri", "hub://docs/ai"}}); });
    std::ofstream(guide, std::ios::binary) << body;
    require(invoke("cy_resources_read", {{"uri", "hub://docs/ai"}}).dump().find("ERROR first") != std::string::npos, "lazy document read");
    // The MCP server uses exactly the same ResourceRegistry as the gateway.
    cymcp::McpServerOptions server_options;
    server_options.resources = access.resources;
    cymcp::McpServer server(*tools, "gateway-test", server_options);
    server.handle({{"jsonrpc", "2.0"}, {"id", 0}, {"method", "initialize"},
        {"params", {{"protocolVersion", "2025-11-25"}, {"capabilities", Json::object()},
                    {"clientInfo", {{"name", "gateway-test"}, {"version", "1"}}}}}}, owner);
    const auto rpc = server.handle({{"jsonrpc", "2.0"}, {"id", 1}, {"method", "resources/read"},
        {"params", {{"uri", "hub://docs/ai"}}}}, owner);
    require(rpc.contains("result"), "MCP resource dispatch");
    if (code_mode) {
        const auto result = invoke("cy_tools_execute", {{"code",
            "const a = await tools.call('test.double', {value: input});"
            "const b = await tools.call('test.double', a); return b.value;"}, {"input", 3}});
        require(result.at("result") == 12 && result.at("calls") == 2, "embedded API chain");
        const auto filtered = invoke("cy_tools_execute", {{"code",
            "const p = await tools.call('test.write', {}, {grep:{text:'error',ignore_case:true,limit:1,context_lines:1}});"
            "const q = resources.grep({uri:p.resource.uri,text:'error',ignore_case:true,limit:1,context_lines:1,cursor:p.nextCursor});"
            "return [p.matches[0].line,q.matches[0].line];"}});
        require(filtered.at("result") == Json::array({2, 4}) && filtered.at("calls") == 1, "native grep in VM, once");
        const auto isolation = invoke("cy_tools_execute", {{"code", "return [typeof require,typeof process,typeof fetch];"}});
        require(isolation.at("result") == Json::array({"undefined", "undefined", "undefined"}), "no Node shell or network globals");
        const auto denied = invoke("cy_tools_execute", {{"code",
            "try { await tools.call('test.denied', {}); } catch (error) { return error.code; }"}});
        require(denied.at("result") == "AccessDenied", "original denial is available inside JavaScript");
        const auto before_failure = calls.load();
        error("CodeModeScriptError", [&] { invoke("cy_tools_execute", {{"code",
            "await tools.call('test.write', {}); throw new Error('fixture failure');"}}); });
        require(calls == before_failure + 1, "script failure never replays a completed mutation");
    }
    // Actual Hub registry, including both names for compatibility, uses the same policy.
    auto hub_native = hub::make_hub_registry(options, std::make_shared<hub::Journal>(), true);
    const auto hub_access = hub::make_tool_access(hub_native, options);
    auto controlled = owner;
    controlled.principal = hub::controlled_mcp_principal;
    for (const auto* name : {"skills.import", "mcp_import_skill"})
        error("AccessDenied", [&] { hub_access.tools->invoke("cy_tools_call", {{"name", name}, {"arguments", {{"path", "SKILL.md"}}}}, controlled); });
    const auto found = hub_access.tools->invoke("cy_tools_search", {{"category", "sdk"}, {"query", "scan"}}, owner);
    require(found.at("tools").size() == 1, "actual Hub categories");
    std::cout << "Verified gateway " << (code_mode ? "with" : "without") << " Code Mode\n";
}
} // namespace
int main() {
    try {
#if CYMCP_INSIGHT_ENABLED
        cymcp::PrivateFile capture("gateway.cytrace", "");
#ifdef _WIN32
        _wputenv_s(L"CYMCP_HUB_TRACE_FILE", capture.path().c_str());
#else
        setenv("CYMCP_HUB_TRACE_FILE", capture.path().c_str(), 1);
#endif
#endif
        {
            hub::TraceSession session;
            check(false);
#ifdef CYMCP_HAS_CODE_MODE
            check(true);
#else
            hub::Options options;
            options.code_mode = true;
            error("Unsupported", [&] { hub::make_tool_access(std::make_shared<cymcp::Registry>(), options); });
#endif
        }
#if CYMCP_INSIGHT_ENABLED
        struct Visitor : cyi::TraceVisitor {
            std::set<std::string> sites;
            void Site(const cyi::SiteInfo& site) override { sites.insert(site.name); }
            void Event(const cyi::TraceEvent& event) override {
                require(event.payload.empty(), "trace contains no application payload");
                for (const auto* secret : {"hub://docs", "example.invalid", "test.double", "test.write", "ERROR first", "const p ="})
                    require(event.text.find(secret) == std::string::npos, "trace contains no arguments scripts links or results");
            }
        } visitor;
        cyi::TraceSummary summary;
        std::string diagnostic;
        require(cyi::ReadTrace(cymcp::path_utf8(capture.path()), visitor, summary, diagnostic, false), "read shared capture");
        require(summary.complete && !summary.dropped && !summary.scope_errors, "complete capture without scope misuse");
        require(visitor.sites.contains("Hub/Gateway/Create"), "application and SDK share the session");
        for (const auto& site : visitor.sites)
            require(site.find("test.") == std::string::npos && site.find("hub://") == std::string::npos, "static trace names");
        std::cout << "Verified shared CyInsight capture and payload privacy\n";
#endif
        return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}

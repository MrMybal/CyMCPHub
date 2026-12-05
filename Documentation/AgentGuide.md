# CyMCPHub agent guide

Discover only the capabilities you need. `cy_tools_search({view:"categories"})`
lists categories and function counts. Use `category` and `query` to narrow the
search, then `cy_tools_describe({name})` to load a full schema and
`cy_tools_call({name,arguments})` to invoke it. Follow `nextCursor` with the same
search options. Discovery does not execute application operations.

The canonical categories are `mcp` (connectors, catalogues, calls and resources),
`skills` (library, collection, import and authoring), `sdk` (software scanning)
and `diagnostics` (the process journal). The assistant additionally provides
`hub` and `connector`. Legacy underscore names remain callable through the
gateway and appear in `general`; category counts include these aliases.

Start with `mcp.list`, then `mcp.get` and `mcp.tools` for the chosen connector ID.
Read the exact downstream tool schema before invoking `mcp.call`. Its response
contains `result`; inspect `result.isError` too. A read-only profile blocks all
downstream tool calls because their effects are unknown to the Hub. Never retry
a mutation merely to recover an expired result or cursor.

For large command results, pass `grep:{text,ignore_case?,limit?,context_lines?}`
to `cy_tools_call`. The SDK retains the complete result and returns matching
lines, bounded context, `resource.uri` and possibly `nextCursor`. Continue with
`cy_resources_grep` using that URI, cursor and exactly the same grep options.
Do not invoke the command again for pagination. Matching is literal, with ASCII
case folding only. Limits are 1–100 matches and 0–5 context lines. Results are
private to the principal, held in memory with the SDK's default five-minute TTL
and bounded quotas. A cursor expires after 60 seconds. `ResultFilterFailed`
means execution completed; do not replay it automatically.

If available, `cy_tools_execute({code,input?})` runs an async JavaScript function
body in the application's embedded interpreter. For example:

```js
const listed = await tools.call('mcp.list', {query: input.query});
const details = [];
for (const server of listed.servers) {
  const item = await tools.call('mcp.get', {id: server.id});
  details.push({id: item.id, name: item.name, status: item.status});
}
return details;
```

Only the returned JSON and completed call count reach the agent; intermediate
results remain in the application. Use `tools.call(name,args,{grep:{...}})` to
filter before a result enters JavaScript. No Node.js, shell, filesystem, network
or process API is provided by the interpreter. Application operations retain
their schemas, access policy, cancellation and ownership rules. Completed
operations are never rolled back or replayed after a later failure.

Code Mode and the documentation index are enabled by default in distributed builds.
`--no-code-mode` and `--no-documentation` disable them independently. The bundled
index is located relative to the executable, including in moved portable copies.
No document body is read until requested. When indexed,
`cy_tools_search({view:"documentation",kind:"ai"})` locates this guide;
`kind:"app"` locates the complete manual. `readable:true` explicitly identifies
a registered resource. Use `cy_resources_read` and follow `firstUri`/`nextUri`
for large documents, or grep their URI. Links without registered resources are
metadata only and are never downloaded by the SDK. No document is preloaded.

Codex app-server and API transports accept dynamic gateway tools. External CLI
adapters without dynamic tools (including codex-exec, Claude Code and ACP) use
their own native MCP configuration to connect to CyMCPHubMcp or the Hub's HTTP
service. An Unsupported error does not select another connection automatically.

CyInsight is opt-in. The application owns one shared session and traces only
static names and execution metadata. Never put arguments, scripts, links,
credentials, results or dynamic error text into trace labels or payloads.

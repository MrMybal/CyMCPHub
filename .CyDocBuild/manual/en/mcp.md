---
id: mcp
title: MCP connection and tools
description: Connect another AI client over stdio or local Streamable HTTP.
section: Using CyMCPHub
order: 4
revision: 5
kind: guide
parent: welcome
previous: inventory#actions
next: assistant#chat
---

## Connect an AI client {#connect}

**Goal:** let another MCP client search the Hub's catalogue. Have an MCP-capable client and at least one [connector in the inventory](doc:inventory#connectors). Choose the transport before copying the generated `mcpServers` configuration from **AI setup**.

| Mode | Who starts the server? | Use it when… |
| --- | --- | --- |
| **stdio** | The client launches `CyMCPHubMcp` as needed | You want a dedicated MCP process without keeping the desktop Hub open. |
| **MCP service (HTTP)** | The desktop Hub hosts a local service | You want to connect to the running Hub in the background. |

For **stdio**, copy the configuration with the current executable path. The macOS target places the binary inside `CyMCPHub.app/Contents/MacOS/`.

For **HTTP**, open **AI setup → MCP service (HTTP)**, choose the port and access profile, and enable the service. The default endpoint is `http://127.0.0.1:48786/mcp`; use the displayed address if you change the port. Copy the configuration after applying changes. Enable **Start with the app** if you want the service on the next Hub launch. Starting the Hub at sign-in is a [separate setting](doc:desktop#background).

| HTTP access profile | Bearer token required | MCP operations allowed |
| --- | --- | --- |
| **Free (local)** — default for new settings | No | All exposed operations |
| **Local controlled** | No | Operations marked as read-only |
| **Token only** | Yes | All exposed operations |
| **Protected** | Yes | Operations marked as read-only |

The copied HTTP configuration includes an Authorization header only when the profile requires it. Keep that configuration private. All profiles expose public identity metadata at `/.well-known/cymcp`.

After saving the configuration, reconnect or reload the client. **Success:** it exposes `cy_tools_search`, `cy_tools_describe`, `cy_tools_call`, `cy_resources_read` and `cy_resources_grep`. Discover `mcp.list` and `mcp.catalog`, load their schemas, then invoke them through `cy_tools_call`. If it cannot connect, follow [Client connection checks](doc:troubleshooting#client).

Both executables accept `--workspace <directory>` and `--config <file>`. Use `--no-port-scan` to disable TCP discovery. The server also supports `--list` to print a JSON snapshot and exit.

## Public tools {#tools}

The table below retains the historical names. Call them through `cy_tools_call({name,arguments})`. Canonical names use dots: `mcp.list`, `mcp.catalog`, `mcp.get`, `mcp.annotate`, `mcp.tools`, `mcp.call`, `mcp.resources`, `mcp.read_resource`, `mcp.disconnect`, `diagnostics.journal`, `skills.list`, `skills.read`, `skills.collect`, `skills.import`, `skills.save` and `sdk.scan`. Both forms have identical schemas and permissions. Historical names appear in `general` and are counted as aliases.

Read-only profiles still allow listing schemas and reading resources; they block `mcp_call`, annotations, Skill collection/import/save and `mcp_disconnect`. A read operation such as `mcp_tools` may start a dedicated stdio session. The profile's read-only classification does not mean that every upstream request is free of side effects.

| Tool | What it does |
| --- | --- |
| `mcp_list` | List and filter connectors. Use `refresh: true` to rescan, and `groupKey` to identify connectors that share a name. |
| `mcp_catalog` | Search applications and tools. Set `format: "markdown"` to get an overview. Use `id` or `includeStdio` to request stdio catalogue access. |
| `mcp_get` | Read the source, connection metadata and annotation by connector ID. |
| `mcp_annotate` | Replace an annotation. Submit an empty string to clear it. |
| `mcp_tools` and `mcp_call` | Get a connector’s input schemas and run a selected tool with arguments. |
| `mcp_resources` and `mcp_read_resource` | List and read resources on the selected connector. |
| `mcp_disconnect` | Close the session established by the Hub. |
| `mcp_journal` | Retrieve the current process journal in JSON Lines. |
| `mcp_list_skills` and `mcp_read_skill` | Find and read Skills in the Hub library. |
| `mcp_collect_skills` and `mcp_import_skill` | Collect Skills from a connector or import a file from the workspace. |
| `mcp_save_skill` | Validate and save a new Skill for the chosen connector. |
| `sdk_scan` | Scan software by a workspace-relative `path`. Set `includePath: false` to limit results to that target. |

## Run your first query {#tools-example}

First call `cy_tools_search({view:"categories"})` for category names and function counts. Use `cy_tools_search({category:"mcp",query:"catalog"})` to search names and descriptions without receiving every schema. Load just the needed schema with `cy_tools_describe({name:"mcp.catalog"})`. If `nextCursor` is returned, repeat the same filters with that cursor. In the steps below, invoke the named operation through `cy_tools_call`.

**Goal:** obtain a tool catalogue without calling a downstream tool. Complete the connection above first. The example name `notes` is a search term; use a name from your inventory or omit `query`.

```steps
{"items":[{"title":"Find the connector","body":"Call `mcp_list` with `{\"query\":\"notes\",\"limit\":10,\"refresh\":true}`.","result":"The `servers` array contains a matching connector and its `id`. When `nextOffset` is present, pass it as `offset` to load another page.","troubleshooting":"Remove `query` to widen the search, then follow [inventory checks](doc:troubleshooting#inventory) if no connector appears."},{"title":"Inspect its tools","body":"Call `mcp_get`, then `mcp_tools`, each with `{\"id\":\"<connector-id>\"}`. Replace `<connector-id>` with the returned ID.","result":"The source and transport match your intended server, and the tool list includes JSON input schemas. A stdio connector starts a dedicated session.","troubleshooting":"If schemas cannot be loaded, use [transport and authentication checks](doc:troubleshooting#tools)."},{"title":"Read the catalogue","body":"Call `mcp_catalog` with `{\"format\":\"markdown\",\"toolLimit\":10}`. Add `id` to include a specific stdio connector when needed.","result":"The response includes a Markdown summary. By default, the catalogue queries verified HTTP connectors.","troubleshooting":"Tool discovery and tool execution are separate operations. Check the profile before attempting `mcp_call`."}]}
```

## From discovery to an action {#workflow}

This graph links the inspection sequence to the reference above. Calling a tool is optional: select its exact name and arguments from `mcp_tools`, and inspect `result.isError` as well as transport errors. See [calling tools in the desktop Hub](doc:inventory#actions) for the equivalent UI task.

```graph
{"id":"mcp-workflow","title":"Find, inspect, optionally call, diagnose","nodes":[{"id":"list","title":"Find a connector","description":"mcp_list returns connector IDs.","x":0,"y":0,"outputs":[{"id":"next","label":"ID","type":"exec"}],"link":"doc:mcp#tools-example"},{"id":"schema","title":"Inspect schemas","description":"mcp_get and mcp_tools confirm the source and inputs.","x":0,"y":110,"inputs":[{"id":"in","label":"ID","type":"exec"}],"outputs":[{"id":"next","label":"Schema","type":"exec"}],"link":"doc:mcp#tools"},{"id":"call","title":"Call a chosen tool","description":"mcp_call requires an allowed profile and schema-valid arguments.","x":0,"y":220,"inputs":[{"id":"in","label":"Schema","type":"exec"}],"outputs":[{"id":"next","label":"Result","type":"exec"}],"link":"doc:inventory#actions"},{"id":"journal","title":"Read the journal","description":"mcp_journal covers the process handling this connection.","x":0,"y":330,"inputs":[{"id":"in","label":"Result","type":"exec"}],"link":"doc:troubleshooting#tools"}],"links":[{"from":["list","next"],"to":["schema","in"]},{"from":["schema","next"],"to":["call","in"]},{"from":["call","next"],"to":["journal","in"]}]}
```

If the list or schemas are missing, see [Troubleshoot MCP connections](doc:troubleshooting#inventory).

## Filter a large result {#result-grep}

Pass `grep` when invoking a command:

```json
{"name":"cy_tools_call","arguments":{"name":"mcp.catalog","arguments":{},"grep":{"text":"description","ignore_case":true,"limit":10,"context_lines":1}}}
```

The command runs once. The SDK keeps the complete result and returns matching lines with context, a `resource.uri` and possibly `nextCursor`. To continue, call `cy_resources_grep` with that URI, cursor and exactly the same grep options. Do not execute the command again for another page. Matching is literal, with ASCII case folding; `limit` is 1–100 and context is 0–5 lines. Results expire after five minutes and cursors after 60 seconds. A `ResultFilterFailed` error means the command already finished; do not retry a write automatically. This filter works with both gateway modes and needs no external executable.

## Optional Code Mode {#code-mode}

Code Mode is enabled by default in distributed builds. It adds `cy_tools_execute`; `--no-code-mode` keeps the five discovery tools, and `--code-mode` enables it again. A build compiled with `CYMCP_BUILD_CODE_MODE=OFF` remains usable without the interpreter. Code Mode runs inside the Hub and keeps intermediate values there:

```js
const listed = await tools.call('mcp.list', {query: input.query});
const names = [];
for (const server of listed.servers) {
  const item = await tools.call('mcp.get', {id: server.id});
  names.push(item.name);
}
return names;
```

Pass this function body as `code` and an object such as `{"query":"notes"}` as `input`. The response contains only `result` and the completed `calls` count, or a retained resource for a large result. Existing access rules and cancellation still apply. A later error does not undo earlier actions. No Node.js, shell or JavaScript helper process is needed.

## Optional documentation index {#documentation}

The documentation index is enabled by default in both executables. The bundled `examples/documentation.json` is located relative to the executable, including after moving a portable copy. Use `cy_tools_search({view:"documentation"})`, with `kind:"ai"` or `kind:"app"` filters. The index exposes an agent guide and the full bilingual CyDoc manual as explicitly registered resources. Their contents are read only when requested. Read entries marked `readable:true` with `cy_resources_read`; follow `firstUri` and `nextUri` for large documents, or grep their URI.

The JSON index is configurable with `--documentation-index FILE` or `CYMCP_HUB_DOCUMENTATION_INDEX`. Each entry has `id`, `title`, `uri`, optional `kind`, `format`, `mime_type`, `description`, `language` and `version`. An optional `path`, relative to the index file, authorizes that exact file as a readable resource. Files are loaded only when read, with a 16 MiB limit, then held as an immutable snapshot. Restart the service after changing documents. Without `path`, the entry is a link only: the SDK does not download it. CyDoc, Markdown, HTML, PDF, OpenAPI and custom format labels are supported as metadata; the index does not convert formats. `--no-documentation` or `enabled:false` disables the index.

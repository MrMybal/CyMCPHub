---
id: inventory
title: Explore the inventory
description: Find local MCP connectors, inspect their tools and scan installed software.
section: Using CyMCPHub
order: 1
revision: 2
kind: guide
parent: welcome
previous: welcome#start
next: mcp#connect
---

## Servers and connectors {#connectors}

**MCP servers** groups connectors that share a name. Each source, transport and annotation stays attached to its own connector. Use the search and active-groups filter to narrow the list.

**Verified MCP** means a local HTTP endpoint answered MCP initialization. TCP discovery checks `/mcp` on local loopback listeners. A configured local HTTP path can also be verified. **Process observed** means the command of a configured stdio connector matches a readable local process. Authentication and process visibility can affect these results.

The Hub reads common settings for Codex, Claude Desktop, Claude Code, VS Code, Cursor, Gemini CLI, Windsurf and OpenCode. Connection details mask values of configured credentials. Resolve them locally through their source config.

## Call tools and read resources {#actions}

**Goal:** run one intended action on a selected connector. First [find its connection](doc:welcome#start) and start the target HTTP server if it uses HTTP.

```steps
{"items":[{"title":"Load the schemas","body":"Open **Tools** on the selected connector and load its list. Choose an action and read its description and input schema.","result":"You know the exact action and required JSON fields. A stdio connection launches a dedicated process.","troubleshooting":"If the list does not load, check the [transport and credentials](doc:troubleshooting#tools)."},{"title":"Run the intended action","body":"Enter a JSON object with the fields and types required by that schema, then run the action.","result":"The response appears. Check its content and any tool error before treating the action as successful.","troubleshooting":"For invalid arguments, compare the JSON with the schema. For connection errors, open **Journal**."},{"title":"Read a resource or close the session","body":"Use **Resources** to list and read an available URI. Choose **Disconnect** when you want to close this connector’s session.","result":"The resource content is displayed, or the selected session is closed. Disconnecting stops a stdio process started for that session."}]}
```

The **Journal** reports operations, HTTP statuses and assistant diagnostics. Copy it as JSON Lines when sharing a diagnostic; review it first for information you do not want to disclose. A separate MCP client has its [own process journal](doc:troubleshooting#tools).

## Search SDKs and CLIs {#software}

In **SDK** or **CLI**, choose a file or folder. The Hub looks for CyMCPSDK build references, library names, binary markers and known CLI names. It reads files without launching them. The CLI inventory can include executables detected on the `PATH`. Each result shows its path and the evidence for the detection.

**Success:** the result identifies a path and a detection clue. A marker is evidence of a component, not proof that it is configured or currently running. To reuse discovered `SKILL.md` files, continue with [collecting Skills](doc:assistant#skills).

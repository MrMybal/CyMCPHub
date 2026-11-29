---
id: welcome
title: Get started
description: Understand the Hub, find a connector and choose your next task.
section: Using CyMCPHub
order: 0
revision: 3
kind: guide
previous:
next: inventory#connectors
---

CyMCPHub is a desktop explorer for local MCP servers, SDKs and AI CLIs. It brings connection details, tool schemas, resources and reusable Skills into one place. Inspect a connector in the Hub, use its contextual assistant, or expose the catalogue to another AI client.

A **server** provides tools or resources. A **connector** is one configured or discovered way to reach it. Several connectors can share a name while using different sources or transports. The Hub groups them without merging their settings.

```diagram
{"type":"flow","title":"Where the Hub fits","description":"The Hub discovers connectors from local configuration and listening services. Its inventory can be used in the desktop window or by an AI client.","nodes":[{"id":"sources","label":"Local sources","x":0,"y":0},{"id":"hub","label":"Hub inventory","x":230,"y":0},{"id":"desktop","label":"Desktop inspection","x":460,"y":0},{"id":"client","label":"AI client via MCP","x":460,"y":130}],"edges":[{"from":"sources","to":"hub"},{"from":"hub","to":"desktop"},{"from":"hub","to":"client"}]}
```

## Open the Hub {#start}

On Windows, open **CyMCPHub.exe** and keep **CyMCPHubMcp.exe** next to it in a portable copy. On Ubuntu 24.04 x64, install `libcurl4t64`, extract the native package and start `./CyMCPHub`. Keep both Linux executables together. See [installation and updates](doc:desktop#updates) for managed installations and migration.

**Goal:** find a connector and inspect its connection details. Have a project with an MCP configuration or a local MCP service available. You do not need an assistant provider for this task.

```steps
{"items":[{"title":"Choose your sources","body":"Open **Settings → Sources**. Choose the project or add its JSON, JSONC or TOML configuration file.","result":"The intended project or extra configuration is selected.","troubleshooting":"If no configuration exists yet, configure the server in your MCP client first, or start a local HTTP MCP service."},{"title":"Refresh the inventory","body":"Open **MCP servers**, clear the search and click **Refresh**.","result":"A server group appears for the configured connector or discovered endpoint.","troubleshooting":"Follow [A connector is missing](doc:troubleshooting#inventory) if the list remains empty."},{"title":"Inspect one connector","body":"Select the server group, choose its source/transport and open **Connection**.","result":"You can identify the connector’s source, transport and status. Continue with [tools and resources](doc:inventory#actions).","troubleshooting":"A configured stdio connector can be used even when its original process is stopped. Read [what the statuses mean](doc:inventory#connectors)."}]}
```

```image
{"id":"hub-window","src":"assets/images/hub-main.png","alt":"CyMCPHub desktop window with the MCP inventory, SDK, CLI, Skills and Journal tabs.","title":"Main window: select a group, then its connector","controls":"minimal"}
```

## Find your way {#sections}

| Your goal | Start here |
| --- | --- |
| Inspect a server, call a tool or read a resource | [Explore the inventory](doc:inventory#connectors) |
| Connect an AI client to the Hub | [Choose stdio or HTTP](doc:mcp#connect), then [run a first query](doc:mcp#tools-example) |
| Use contextual chat or collect a Skill | [Assistant and Skills](doc:assistant#chat) |
| Keep the service available, update or find saved data | [Background service and data](doc:desktop#background) |
| Resolve a missing connector or a failed connection | [Troubleshooting](doc:troubleshooting#inventory) |

## Use this manual {#reader}

Open `Documentation.html` with its complete `DocData` folder beside it. Reading needs no server or Node.js. Choose English or French in the reader; both editions cover the same pages.

Use the page tree for topics and **Previous/Next** for the guided path. Search in the header or press **Ctrl+K**; clear content/language filters when results are too narrow. **My space** holds your bookmarks and notes in this browser. Their persistence depends on its local-file storage policy.

Enlarge screenshots and diagrams inside the reader, then press **Escape** to return. Interactive graphs scroll with the page until you choose **Explore graph**; their text view offers the same nodes and documentation links.

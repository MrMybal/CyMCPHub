---
id: troubleshooting
title: Troubleshoot MCP connections
description: Diagnose inventory, authentication, access-profile and update problems.
section: Using CyMCPHub
order: 5
revision: 3
kind: guide
parent: welcome
previous: desktop#background
next:
---

Start with the symptom. After changing a configuration, refresh or reconnect the affected client before testing again.

| Symptom | Check and remedy | Success looks like |
| --- | --- | --- |
| No connector in the list | [Clear filters and check sources](doc:troubleshooting#inventory) | The expected source and transport appear. |
| Connector present, tools unavailable | [Check transport, credentials and Journal](doc:troubleshooting#tools) | `mcp_tools` returns schemas. |
| Client cannot connect to the Hub | [Check executable or HTTP settings](doc:troubleshooting#client) | The client lists the Hub's public tools. |
| Reading works, an action is denied | [Check the access profile](doc:troubleshooting#access) | An intentionally permitted operation succeeds. |
| Update controls are unavailable | [Check the managed installation](doc:troubleshooting#updates) | The expected version is installed and starts. |

## A connector is missing {#inventory}

1. Clear the search and the **Active groups only** filter in **MCP servers**.
2. In **Sources**, select the connector's project and check that its JSON, JSONC or TOML configuration is selected. Enable **Probe local TCP ports** to look for loopback listeners.
3. Click **Refresh** and open the group. Each connector has its own source, transport and status. A configured stdio entry can be opened from **Tools** even when the original process is stopped.

The standalone MCP executable can print an inventory. Run it from the unpacked directory on Windows.

```powershell
.\CyMCPHubMcp.exe --workspace . --no-port-scan --list
```

On Linux, run `./CyMCPHubMcp --workspace . --no-port-scan --list`. Add `--config <file>` to include a separate configuration. Drop `--no-port-scan` to include discovered TCP listeners.

**Verify:** the connector appears with the intended source and transport. **Process observed** is a process observation; only **Verified MCP** indicates a successful HTTP initialization. Continue with [loading its schemas](doc:inventory#actions).

## The connector opens but tools fail to load {#tools}

1. Select the intended connector and open **Connection**. Check the transport and its source file. For HTTP, confirm the path and bring the server up before repeating the request.
2. For HTTP 401 or 403, check that the configuration supplies the connector's expected Bearer authentication. If it names an environment variable, set it in the environment inherited by the Hub and reopen the Hub.
3. If the journal reports invalid JSON or an HTTP request rejection, inspect the reported request method and status. Check that the URL is the server's Streamable HTTP endpoint and that it accepts MCP initialization. After correcting the source configuration, use **Disconnect**, refresh the inventory and load the tools again.

Open **Journal** in the desktop Hub to inspect its operations. When diagnosing a request sent through a separate MCP process, call `mcp_journal` through that same connection. Each journal covers its own process.

**Verify:** loading the tool list returns schemas. If a later tool call fails, inspect its arguments and returned `result.isError`; a successful HTTP request alone does not establish tool success.

## A client cannot reach the Hub {#client}

For **stdio**, confirm that the copied configuration points to the current `CyMCPHubMcp` executable and that the client can launch it. Keep executable paths and arguments in their separate JSON fields.

For **HTTP**, check these items in order:

1. The Hub is running and **MCP service (HTTP)** shows that it is running.
2. The client uses the displayed port and `/mcp` endpoint, rather than an old copied address. If startup fails, read the service error and choose an available port.
3. For **Token only** or **Protected**, use the Authorization header from the newly copied configuration. **Free (local)** and **Local controlled** do not require a token.
4. Reconnect or reload the client after saving the configuration.

**Verify:** the client lists `mcp_list` and `mcp_catalog`. [Connection and tools](doc:mcp#connect) explains the transport choice and profiles.

## Reads work but an operation is denied {#access}

If `mcp_list` works but `mcp_call` or saving a Skill is denied, check the service's access profile. **Local controlled** and **Protected** allow only operations marked as read-only. A valid token does not remove that restriction. Keep the profile suited to your intended use; choose **Token only** or **Free (local)** if you intend to allow all exposed MCP operations, then save and recopy the client configuration.

**Verify:** the intended operation is permitted, or the client stays within the read-only tool set. If the target connector itself returns an authorization error, check [its own credentials](doc:troubleshooting#tools).

## Updates are unavailable or cannot complete {#updates}

| Symptom | What to do |
| --- | --- |
| The Hub asks you to install or repair with CyInstaller | Use the offline setup for your platform. A portable copy is not a managed installation. |
| A first setup rejects an occupied directory | Choose the new suggested directory or an empty one; follow the [migration guide](doc:desktop#updates). |
| Online discovery/download fails | Check network access and the availability of the complete release. Use the offline setup if necessary. |
| SHA-256 or verification-policy check fails | Do not apply that package; obtain a complete release from the project's distribution source. |
| macOS update controls are unavailable | CyInstaller updates are unavailable on that target. |

**Verify:** the Hub restarts with the expected version and retains the annotations and Skills in its [data folder](doc:desktop#data).

An old local Ed25519 installation cannot update directly to GitHub mode. Follow the [trust migration](doc:desktop#trust-migration) without deleting its receipt.

<table width="100%">
  <tr>
    <td width="300" align="left" valign="top">
      <a href="Documentation/Documentation.html#/en/welcome">Offline manual</a><br>
      <a href="https://github.com/MrMybal/CyMCPHub">Repository</a><br>
      <a href="https://github.com/MrMybal/CyMCPHub/issues">Report an issue</a><br><br>
      <sub>README</sub><br>
      <a href="README.md">English</a> · <a href="README.fr.md">Français</a>
    </td>
    <td width="400" align="center" valign="middle">
      <img src="Documentation/DocData/assets/cymcphub-logo.png" alt="CyMCPHub logo" width="128">
    </td>
    <td width="300" align="right" valign="top">
      <p><sub>Application licence</sub><br><a href="LICENSE"><strong>GPL-3.0-only</strong></a></p>
      <p><sub>Version</sub><br><a href="VERSION.md"><strong>0.3.6</strong></a></p>
      <p><strong>Windows x64 · Linux x64</strong><br><sub>macOS build target</sub></p>
    </td>
  </tr>
</table>

<h1 align="center">CyMCPHub</h1>

A desktop explorer for local MCP servers, SDKs and AI CLIs, with a searchable tool catalogue and contextual assistant. Use the Hub to find connections and share the catalogue with another AI client.

Read the [version notes](VERSION.md) for platform coverage and current limits.

[![CyMCPHub showing the local inventory, SDK, CLI, Skills and Journal tabs](Documentation/DocData/assets/images/hub-main.png)](Documentation/DocData/assets/images/hub-main.png)

## What you can do

- **Inspect a connector.** Group servers by name, select a source and transport, read its connection details and add an annotation. Load its tools and resources, run an action with JSON arguments and check the journal.
- **Scan local software.** Select a file or directory to find CyMCPSDK markers and known CLIs. Collect any `SKILL.md` files found in scans or exposed by a connector.
- **Work in the assistant.** Open the chat in a separate window that follows the active tab. Connect a supported provider, attach a connector and draft a Skill for it.
- **Share the catalogue.** Connect a client through stdio or local Streamable HTTP. `mcp_catalog` searches the applications and their tools and can return Markdown.

---

## Run CyMCPHub

| Platform | Launch from the native package |
| --- | --- |
| Windows x64 | Run the installer or open `CyMCPHub.exe` from a portable build. Keep `CyMCPHubMcp.exe` beside it in portable mode. The distributed packages include the Visual C++ runtime DLLs. |
| Ubuntu 24.04 x64 | Install `libcurl4t64`, then run `./CyMCPHub` beside `CyMCPHubMcp`. The tray requires an AppIndicator-compatible desktop and `libayatana-appindicator3-1`. |
| macOS 14+ · Intel and Apple Silicon | The universal `CyMCPHub.app` target is available in the build workflow. A macOS build and desktop validation are pending. |

Open [Documentation.html](Documentation/Documentation.html#/en/welcome) from the unpacked project or package in a browser. Keep the `DocData` folder alongside it. **AI setup** in the Hub generates the client configuration and enables the background HTTP service.

Windows x64 and Ubuntu 24.04 x64 distributions use CyInstaller 0.1.1 in explicit **GitHub mode**: HTTPS and SHA-256 integrity, without an Ed25519 publisher signature. Choose the Windows `.exe`, the Linux `.run`/`.deb`, or the complete `*-portable.zip`. Each portable has its own `UserData` and local updater and can be moved as a complete folder. Configure installed sign-in startup in **Settings**. [Update and migration guide](Documentation/Documentation.html#/en/desktop/updates). Local Ed25519 0.3.4 installations require the [separate migration procedure](Documentation/Documentation.html#/en/desktop/trust-migration).

## Downloads

CyMCPHub 0.3.6 uses CyMCPSDK 0.8.0 with on-demand discovery, category counts and native paginated result grep. Embedded Code Mode and the bundled documentation index are enabled by default; document bodies are read only when requested. Use `--no-code-mode` or `--no-documentation` to disable them independently. See [MCP usage](Documentation/Documentation.html#/en/mcp/tools-example) and [build options](BUILD.md).

The 0.3.6 packages contain rebuilt binaries and update existing GitHub-mode installations while preserving their location and user data. New installations propose `CyMCPHub` and allow a custom destination. See [changing an installed location](Documentation/Documentation.html#/en/desktop/install-location) when relocation is needed.

- [Windows x64 setup](https://github.com/MrMybal/CyMCPHub/releases/download/v0.3.6/CyMCPHub-0.3.6-win-x64-setup.exe)
- [Windows x64 portable](https://github.com/MrMybal/CyMCPHub/releases/download/v0.3.6/CyMCPHub-0.3.6-win-x64-portable.zip)
- [Linux x64 setup](https://github.com/MrMybal/CyMCPHub/releases/download/v0.3.6/CyMCPHub-0.3.6-linux-x64-setup.run)
- [Ubuntu 24.04 x64 package](https://github.com/MrMybal/CyMCPHub/releases/download/v0.3.6/CyMCPHub-0.3.6-linux-x64.deb)
- [Linux x64 portable](https://github.com/MrMybal/CyMCPHub/releases/download/v0.3.6/CyMCPHub-0.3.6-linux-x64-portable.zip)

## Connect an AI client

Use the **Settings** page in the sidebar to choose inventory sources, set the refresh interval, and copy AI client configuration. The MCP inventory refreshes every minute by default, including when the window is hidden in the tray. The local HTTP service has a configurable port. New configurations use **Free (local)**, which lets local MCP clients use all exposed operations without a token. **Local controlled** limits MCP to read operations, **Token only** requires a token and allows all operations, and **Protected** requires a token and limits MCP to read operations. Each profile publishes public identity metadata at `/.well-known/cymcp`. The service's **Start with the app** option and **Start at login** are independent.

1. In **Sources**, select the project and add its MCP configuration if needed.
2. Open **AI setup**. Choose **stdio** to let your client launch the Hub's MCP server, or enable **MCP service (HTTP)** to use the running desktop Hub.
3. Copy the configuration into your client. Call `mcp_list` to find a connector ID, then call `mcp_tools` with that ID to see the tool schemas. Use `mcp_catalog` with `format: "markdown"` for a summary across applications.

The offline manual includes a [worked MCP example](Documentation/Documentation.html#/en/mcp/tools-example) and [troubleshooting steps](Documentation/Documentation.html#/en/troubleshooting/inventory) for missing connectors and errors while loading tools.

## Find help

Start with the [guided first launch](Documentation/Documentation.html#/en/welcome/start), then follow **Next** through inventory, MCP connection, assistant, background service and troubleshooting. The [connection guide](Documentation/Documentation.html#/en/mcp/connect) compares stdio/HTTP and all four access profiles; [access troubleshooting](Documentation/Documentation.html#/en/troubleshooting/access) explains why reading can work while an action is denied.

The complete English/French manual uses the **CyDoc 0.2.0 reader** with local search, illustrated steps, enlarged diagrams and an explorable MCP workflow. [Reader controls](Documentation/Documentation.html#/en/welcome/reader) explain search, bookmarks and navigation. Open the HTML from a local copy and keep the complete `DocData` folder alongside it; GitHub's file preview does not run the reader.

## Build from source

See the [local build and packaging commands](BUILD.md). The toolchain uses CMake 3.24+, a C++20 compiler, Git and Python 3.11+ for integration tests and packaging. Node.js 22+ regenerates the manual. The repository also includes a [manual packaging workflow](https://github.com/MrMybal/CyMCPHub/blob/main/.github/workflows/native-packages.yml).

---

## Licence

CyMCPHub is licensed under the [GNU General Public License, version 3 only](LICENSE) (`GPL-3.0-only`).

### Dependency licences

The native packages include the notices for their bundled components.

| Component | Licence | Purpose |
| --- | --- | --- |
| [CyUI](https://github.com/MrMybal/CyUI) and Dear ImGui | MIT | Interface and native widgets |
| [CyMCPSDK](https://github.com/MrMybal/CyMCPSDK), nlohmann/json, cpp-httplib, PicoSHA2 and toml++ | MIT | MCP, assistant, JSON, HTTP and configuration |
| [QuickJS-NG](https://github.com/quickjs-ng/quickjs) | MIT | Embedded Code Mode interpreter |
| [CyInsightLib](https://github.com/MrMybal/CyInsightLib) | MIT | Optional shared tracing runtime |
| [QuickJS-NG](https://github.com/quickjs-ng/quickjs) | MIT | Embedded Code Mode interpreter |
| [CyInsightLib](https://github.com/MrMybal/CyInsightLib) | MIT | Optional shared tracing runtime |
| MD4C | MIT | Markdown rendering |
| Lexilla and Scintilla | [Lexilla/Scintilla licence](https://www.scintilla.org/License.txt) | Text and code views |
| JetBrains Mono | SIL Open Font License 1.1 | Interface font |
| [SDL3](https://github.com/libsdl-org/SDL) | zlib | Linux and macOS windows, renderer and tray |
| [CyDoc](https://github.com/MrMybal/CyDoc) | [MIT](Documentation/DocData/CyDoc.LICENSE.txt) | Documentation generator and offline reader |
| [CyInstaller](https://github.com/MrMybal/CyInstaller), CLI11, miniz and Monocypher | [MIT and component notices](https://github.com/MrMybal/CyMCPHub/tree/v0.3.6/.cyinstaller/licenses) | Installed and portable update engine; notices included in packages |

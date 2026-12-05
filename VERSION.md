# CyMCPHub 0.3.6

- Code Mode is built and enabled by default, with an embedded JavaScript interpreter and explicit opt-out.
- The bundled documentation index is enabled by default; its agent guide and complete bilingual manual load only when requested, including from moved portable copies.
- ToolGateway adds deferred schemas, category counts and native paginated result grep without replaying commands.

- Windows/Linux installers and autonomous portable archives use explicit GitHub verification with HTTPS and SHA-256; no Ed25519 signature is claimed. Set installed sign-in startup in Settings.

- Redesigned desktop interface with CyUI sidebar navigation, a dedicated settings page and a status bar.
- Configurable inventory refresh in the background, HTTP port and access mode, and separate startup options for the app and the MCP service.
- Searchable journal with a problem filter and authentication refusals during MCP discovery.
- Markdown previews for collected skills and an inventory filter for connectors that need attention.

- Windows/Linux updates, startup confirmation and rollback use each installation’s or portable copy’s local CyInstaller engine. Linux includes .run and .deb formats without adding an APT repository.
- CyMCPSDK 0.8.0 retains local MCP advertisements, four access profiles and the Hub's existing HTTP compatibility.
- Per-user Windows installer with Start menu integration and uninstallation.

- Inventory of local HTTP and configured stdio MCP servers, grouped by connector name.
- SDK and CLI scanning, annotations, journal and a shared `SKILL.md` library.
- Separate AI chat window with the active tab and selected item as context.
- Local MCP service with a searchable catalogue and Markdown output.
- Windows x64 and Ubuntu 24.04 x64 builds. The native package workflow also targets macOS 14+ on Intel and Apple Silicon. That target still needs a build and desktop validation on macOS.

Linux tray availability depends on the desktop’s AppIndicator support. The inventory only sees processes and sockets accessible to the current user. MCP prompts and the legacy SSE transport are outside the connector interface.

Managed portables keep settings, annotations, Skills and service credentials in their own UserData folder. The locally prepared Ed25519 0.3.4 installer requires a separate-folder migration to GitHub mode; an ordinary trust downgrade is refused.

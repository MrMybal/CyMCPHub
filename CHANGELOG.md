# Changelog

## [0.3.6] - 2026-12-05
<!-- cyinstaller: severity=recommended -->

- Upgrade to CyMCPSDK 0.8.0 with on-demand tool discovery, category counts and native paginated result grep.
- Enable embedded Code Mode by default; scripts chain application APIs and return only useful results without a JavaScript helper process.
- Enable the bundled documentation index by default, with the AI guide and complete bilingual manual read only when requested.
- Keep explicit opt-outs, access profiles, cancellation, private result ownership and existing HTTP compatibility.
- Integrate an optional application-owned shared CyInsight session with static trace names and no application payloads.
- Rebuild Windows and Linux packages locally, including offline documentation, examples and required licence notices.

## [0.3.5] - 2026-11-29
<!-- cyinstaller: severity=recommended -->

- Correct the 0.3.5 packaging default to the real `CyMCPHub` folder, retaining custom destinations and existing installation locations; reuse the validated application binaries without changing their version.
- Ship Windows x64 and Ubuntu 24.04 x64 installers and complete autonomous portable archives.
- Use CyInstaller GitHub mode explicitly: HTTPS and SHA-256, without a publisher signing key.
- Keep each portable copy’s data, service credentials and updater independent after folder moves.
- Include Linux .run and .deb packages; updates install the verified local .deb without a publisher APT repository.
- Keep startup confirmation, normal shutdown, relaunch and available rollback through the local engine.
- Refresh the complete English/French offline manual with CyDoc 0.2.0, stable routes, task-based tutorials and accessible diagrams.
- Preserve legacy installed data paths and document the separate migration required for local Ed25519 0.3.4 installations.

## [0.3.4] - 2026-11-26
<!-- cyinstaller: severity=recommended -->

- Windows setup and signed updates now use CyInstaller.
- Use CyMCPSDK 0.7.5 for local MCP discovery and configurable access profiles.
- Integrate the Windows title bar into the Hub window.

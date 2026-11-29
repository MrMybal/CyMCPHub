# Maintaining the CyMCPHub manual

This workspace contains documentation inputs and tooling. Ship only the complete sibling `Documentation/` directory. The generated `Documentation/DocAI.md` is assistant guidance; never import it into the six human-facing pages or their search index. Working records belong in ignored `internal/`.

## Version and references

CyDoc **0.2.0**, main commit **9837f815cdaa67e3206f68e15d04f4700f040dbf**, is built from the [official repository](https://github.com/MrMybal/CyDoc/tree/9837f815cdaa67e3206f68e15d04f4700f040dbf). The package is not fetched by name from npm. Its archive, MIT licence and SHA-256 provenance are in `vendor/`; transitive dependencies are locked by `package-lock.json`.

Read the installed guides before editing: `node_modules/cydoc/ai/README.md`, `UPDATE.md`, `INTEGRATION.md` and `AUTHORING.md`. They are also available at the pinned commit under [ai/](https://github.com/MrMybal/CyDoc/tree/9837f815cdaa67e3206f68e15d04f4700f040dbf/ai).

## Generate and verify locally

From the application root with Node.js 22+:

```sh
npm ci --prefix .CyDocBuild
npm --prefix .CyDocBuild run build
npm --prefix .CyDocBuild run check
node .CyDocBuild/browser-check.mjs
```

Both CLI commands write the export. `check.mjs` verifies the application version, archive provenance, language and navigation parity, stable routes, public MCP names, README help links and local exported dependencies. The browser check uses a headless Chromium executable (Chrome on Windows by default; set `CYDOC_BROWSER` to override). It reads the actual `file://` export without a content server or desktop control. Screenshots and its report go to ignored `internal/browser-check/`. It does not establish native Hub help, non-Chromium or other-platform compatibility.

## Authoring contract

Keep English originals and full French translations in `manual/en/` and `manual/fr/`. Advance an original's `revision` on a meaning change and its French `sourceRevision` only after translation. Preserve page IDs, explicit anchors and media/node/port IDs across languages. `compatibility.json` records the public routes present before the 0.2.0 reader migration; extend it when new routes become public rather than removing old entries.

The six pages are retained. `welcome` is the overview and quickstart; `inventory` covers direct use and contains the assistant page in its tree. An explicit learning path connects welcome → inventory → MCP → assistant → desktop → troubleshooting, independently of sidebar ordering. Use `kind: guide` so illustrated task pages remain findable with the guide search filter. Keep result and recovery text in `steps` translated. Diagrams need descriptions and short labels; graphs need meaningful descriptions and links as well as a readable text view.

Only `image` and `graph` are needed. Static SVG diagrams need no optional module. Preserve logical `assets/` paths and in-window enlargement; do not add network runtime dependencies or raw application source listings. CMake already installs the entire `Documentation/` directory. The Hub currently has no native Documentation/F1 binding; README help links target the real locale/page/anchor routes.

`reader.html` is the application-owned entry shell, copied by `check.mjs` after each CLI generation. It preserves the stock `#app` root and classic `data.js`/`viewer.js` bootstrap, while supplying the CyMCPHub title, metadata and existing PNG logo as favicon. The upstream shell references a demo `favicon.svg` absent from this application's assets. Edit this input, never the exported HTML or bundled reader by hand.

## Updating the local archive

In an ignored checkout of the exact upstream commit, use `npm ci` and `npm pack` (its prepack builds the library). Rename the archive with its version and short commit, update `vendor/provenance.json` with its actual SHA-256, and update the local dependency with npm to regenerate the lockfile. Keep the licence. Rebuild from that installed archive and verify a second build produces identical output. No GitHub Actions or publication is needed.

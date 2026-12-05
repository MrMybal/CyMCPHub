# Compiler CyMCPHub / Build CyMCPHub

Git, Python 3.11 ou plus récent pour les tests et le paquetage, et CMake 3.24 ou plus récent sont nécessaires. CMake récupère les versions épinglées de CyUI, CyMCPSDK et des autres bibliothèques. CyMCPSDK 0.8.0 est épinglé à `721df76c33e49d7d7b05bb55dc388e2b2207184b`, qui comprend le correctif amont des délais HTTP lors de tests en parallèle. Le dépôt voisin `../CyMCPSDK` est utilisé s’il contient cette révision, sinon GitHub. Le patch de compatibilité du Hub reste appliqué à la copie de compilation : protocole client 2025-03-26, notifications HTTP 204, refus HTTP avec identifiant RPC incorrect, mesures HTTP et diagnostic Codex expurgé.

## Options SDK / SDK options

La découverte via ToolGateway est toujours active. Les schémas sont chargés à la demande ; catégories et grep natif paginé fonctionnent sans Code Mode. / ToolGateway discovery is always active. Schemas load on demand; categories and native paginated grep work without Code Mode.

| Configuration | Effet / Effect |
| --- | --- |
| `-DCYMCP_BUILD_CODE_MODE=ON` | Activé par défaut. Compile et lie `CyMCP::CodeMode`, QuickJS-NG statique, C11 requis ; `OFF` reste pris en charge. / Enabled by default; build and link the embedded interpreter, requiring C11. `OFF` remains supported. |
| `--code-mode` / `--no-code-mode` | `cy_tools_execute` est activé par défaut si le module est compilé. Erreur explicite si on l’exige sans module. / Enabled by default when compiled; explicit error if requested without the module. |
| `-DCYMCP_QUICKJS_SOURCE_DIR=/path/quickjs` | Source locale optionnelle ; sinon commit SDK figé `d7215b0ad3fc2c562e8317fd9bca058fd4863804`. / Optional offline interpreter sources. |
| `--documentation-index FILE` / `--no-documentation` | L’index livré est activé par défaut et trouvé à côté de l’exécutable ; ces options le remplacent ou le désactivent. Contenu lu à la demande. / Bundled index enabled by default, relative to the executable; override or disable it. Bodies load lazily. |
| `CYMCP_HUB_DOCUMENTATION_INDEX` | Même chemin de configuration ; l’argument CLI est prioritaire. / Same configuration path; the CLI flag takes precedence. |
| `-DCYMCP_ENABLE_INSIGHT=ON` | Runtime partagé CyInsightLib 0.1.1, commit SDK figé `bc844721f2c1be0d037cc506be4f7d0d921329a4`. / Shared tracing runtime. |
| `CYMCP_HUB_TRACE_FILE` | Capture optionnelle possédée par l’application, avant ses workers et après leur arrêt. / Application-owned capture around producer lifetimes. |
| `-DFETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB=/path/source` | Surcharge locale explicite. `CYMCP_INSIGHT_FETCH=OFF` exige cette source ou un package partagé compatible. / Explicit local override, or use an ABI-compatible shared installed package. |

Sans instrumentation, aucune dépendance CyInsight n’est téléchargée ni chargée. Les traces utilisent des noms statiques et ne contiennent pas les arguments, scripts, liens ou résultats. Les paquets installés incluent le runtime partagé lorsqu’il est activé et les notices QuickJS/CyInsight nécessaires. / Disabled tracing has no runtime dependency. Static trace names exclude application payloads; installed packages include the enabled shared runtime and licence notices.

Le Hub cible Windows, Linux et macOS. Les nouvelles capacités Core/CodeMode sont portables sur Android, mais le Hub de bureau et ses transports ne constituent pas une application Android : aucun port Android n’est ajouté implicitement. / The Hub targets Windows, Linux and macOS. Core/CodeMode support Android independently; the desktop Hub is not an Android application.

Codex app-server et les API reçoivent les gateways comme outils dynamiques. Les CLI sans cette capacité (codex-exec, Claude Code, ACP) utilisent leur configuration MCP native vers le serveur stdio ou le service HTTP du Hub, avec le profil d’accès choisi. / Use dynamic tools for app-server/API connections and native MCP for CLI adapters without dynamic tool support.

Pour vérifier les deux variantes, configurez deux dossiers distincts avec `CYMCP_BUILD_CODE_MODE=ON` et `OFF`, compilez, puis exécutez `ctest --test-dir <build> -C Release --parallel 4 --output-on-failure --no-tests=error`. `gateway_check` couvre les schémas, politiques, annulations, catégories, grep paginé sans rejeu et documentation différée ; `gateway_stdio` exerce les API réelles et leur enchaînement. / Build both variants separately and run the suites in parallel, including real stdio API chains.

### Windows

Installez Visual Studio 2022 avec les outils C++ et le SDK Windows, ainsi que libcurl pour MSVC x64. Indiquez le répertoire d’installation de libcurl avec `CURL_ROOT` si CMake ne le trouve pas.

```powershell
cmake -S . -B build -G 'Visual Studio 17 2022' -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure --no-tests=error
cmake --install build --config Release --component Hub --prefix stage
```

Le runtime Microsoft Visual C++ x64 est requis pour exécuter la version Release.

### Installateur et releases Windows / Windows setup and releases

Téléchargez les moteurs de la release CyInstaller indiquée dans `.cyinstaller/engine-lock.json` et vérifiez leurs SHA-256 avant exécution. Placez la CLI et l’interface Windows correspondantes dans le même dossier. / Download the pinned CyInstaller release, verify its SHA-256, and keep the matching Windows CLI/UI together.

Lancez le paquetage dans une invite développeur x64 Visual Studio. / Run packaging from a Visual Studio x64 Developer PowerShell or command prompt.

```powershell
./Build-Installer.ps1 -BuildDirectory build/release-0.3.6/windows -CMake /chemin/vers/cmake.exe -CyInstaller build/release-0.3.6/tools/cyinstaller-win/cyinstall.exe
```

Le script vérifie aussi les empreintes des binaires du moteur, compile les sources et produit les distributions natives et portables. Il embarque les DLL redistribuables Visual C++ trouvées dans Visual Studio. Le manifeste commun utilise explicitement `signing.mode: github` : aucune clé, aucun paramètre `--key`, aucune signature Ed25519. / The script verifies the engine, builds the app and emits installed and portable distributions with the redistributable Visual C++ DLLs. GitHub mode uses no signing key or Ed25519 signature.

### Linux

Commandes pour Ubuntu 24.04 x64. SDL3 fournit le backend graphique.

```bash
sudo apt-get install build-essential ninja-build libcurl4-openssl-dev libx11-dev libxext-dev libxrandr-dev \
  libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxtst-dev libwayland-dev wayland-protocols libxkbcommon-dev \
  libegl1-mesa-dev libgl1-mesa-dev libdbus-1-dev libdecor-0-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCURL_NO_CURL_CMAKE=ON -DCURL_LIBRARY=/usr/lib/x86_64-linux-gnu/libcurl.so \
  -DCURL_INCLUDE_DIR=/usr/include/x86_64-linux-gnu
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
cmake --install build --component Hub --prefix stage
```

### Installateur Linux x64 / Linux x64 setup

Compilez sous Ubuntu 24.04 x64 (WSL existant possible), avec le moteur Linux x64 vérifié. / Build on Ubuntu 24.04 x64, including an existing WSL distribution, using the verified Linux x64 engine.

```sh
sh Build-Installer.sh build/release-0.3.6/linux build/release-0.3.6/tools/cyinstaller-linux/cyinstall out/cyinstaller/linux/v0.3.6
```

Le même manifeste produit `.run`, `.deb`, archive portable complète et payloads. Aucun dépôt APT n’est ajouté. Le `.deb` se met à jour via le fichier GitHub vérifié, installé localement par APT. / The shared manifest emits .run/.deb installers and complete portable/update assets. No publisher APT repository is added.

Après les deux builds natifs, fusionnez les fichiers et régénérez les métadonnées communes : / After both native builds, merge the assets and regenerate common metadata:

```sh
python packaging/release.py merge --engine build/release-0.3.6/tools/cyinstaller-win/cyinstall.exe --out out/cyinstaller/v0.3.6 out/cyinstaller/windows/v0.3.6 out/cyinstaller/linux/v0.3.6
```

Gardez l’ancien setup local Ed25519 0.3.4 pour récupération. Ne le donnez pas comme `--previous` pour forcer un retour de confiance au mode GitHub. Voir le manuel pour la migration par dossier distinct. / Retain the local Ed25519 0.3.4 setup for recovery; never use it to force a trust downgrade. See the manual’s separate-folder migration instructions.

### macOS

Utilisez Xcode ou ses outils en ligne de commande, avec une version de libc++ qui prend en charge `std::jthread`. La configuration ci-dessous produit une application universelle.

```bash
sdk="$(xcrun --sdk macosx --show-sdk-path)"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64' -DCMAKE_OSX_DEPLOYMENT_TARGET=14.0 \
  -DCURL_NO_CURL_CMAKE=ON "-DCURL_LIBRARY=$sdk/usr/lib/libcurl.tbd" \
  "-DCURL_INCLUDE_DIR=$sdk/usr/include"
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
cmake --install build --component Hub --prefix stage
```

Le workflow manuel [Native packages](https://github.com/MrMybal/CyMCPHub/blob/main/.github/workflows/native-packages.yml) construit et teste les trois paquets sur leurs systèmes respectifs. Le paquet macOS de ce workflow utilise une signature locale ad hoc.

## Corriger seulement le paquetage / Packaging-only corrections

Réutilisez le payload normal d’une release vérifiée pour corriger les métadonnées ou la documentation sans recompiler l’application. La version applicative, les exécutables et leurs dépendances sont conservés. Le moteur doit correspondre à l’OS courant ; utilisez le WSL existant pour Linux. Les rapports restent hors des livrables. / Reuse a verified release's normal payload for packaging or documentation corrections without recompiling. Application version, executables and runtime dependencies remain unchanged. Use the native engine on each OS, including existing WSL for Linux, and keep reports outside deliverables.

```sh
python packaging/release.py repack --from-release out/cyinstaller/v0.3.6 --engine /path/to/native/cyinstall --out out/repack/native --report build/repack/native-report.json
```

Régénérez d’abord le manuel, produisez les deux sorties natives, puis fusionnez-les avec la commande `merge` ci-dessus. Vérifiez les binaires réutilisés, les installateurs, les destinations par défaut/personnalisées et les sommes avant de remplacer les fichiers de la release existante. Le dossier final proposé est `CyMCPHub`, avec emplacement personnalisé autorisé. Une installation déjà présente garde son emplacement ; le [manuel](Documentation/Documentation.html#/fr/desktop/install-location) décrit la désinstallation/réinstallation avec conservation des données. / Regenerate the manual, create both native outputs and merge them as above. Verify reused binaries, installers, default/custom destinations and hashes before replacing the existing release assets. The suggested final folder is `CyMCPHub`, with custom destinations enabled. Existing installations keep their location; the [manual](Documentation/Documentation.html#/en/desktop/install-location) explains data-preserving uninstall/reinstall.

## Manuel / Manual

Avec Node.js 22+, régénérez le lecteur après avoir modifié les sources de `.CyDocBuild`.

Use Node.js 22+ and regenerate the reader after editing the `.CyDocBuild` sources.

```sh
npm ci --prefix .CyDocBuild
npm --prefix .CyDocBuild run build
npm --prefix .CyDocBuild run check
```

Ouvrez `Documentation/Documentation.html` dans votre navigateur. Le paquet généré par `cmake --install` inclut le lecteur hors ligne complet.

Open `Documentation/Documentation.html` in a browser. The package produced by `cmake --install` includes the complete offline reader.

Le lecteur est épinglé à CyDoc 0.2.0, commit `9837f81`, via l’archive locale de `.CyDocBuild/vendor/`. `build` et `check` réécrivent tous deux l’export. Les [consignes de maintenance](.CyDocBuild/README.md) décrivent la provenance, les contrôles et le test en navigateur sans interface.

The reader is pinned to CyDoc 0.2.0, commit `9837f81`, through the local archive in `.CyDocBuild/vendor/`. Both `build` and `check` rewrite the export. The [maintenance notes](.CyDocBuild/README.md) cover provenance, checks and headless browser verification.

## Archiver un paquet local / Archive a local package

Les commandes ci-dessous archivent le dossier `stage` généré par CMake. / These commands archive the `stage` directory produced by CMake.

**Windows**

```powershell
Compress-Archive -Path stage/* -DestinationPath CyMCPHub-windows-x64.zip
```

**Linux**

```bash
tar -C stage -czf CyMCPHub-linux-x64.tar.gz .
```

**macOS**

```bash
ditto -c -k --sequesterRsrc stage CyMCPHub-macos-universal.zip
```

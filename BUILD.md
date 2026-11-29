# Compiler CyMCPHub / Build CyMCPHub

Git, Python 3.11 ou plus récent pour les tests et le paquetage, et CMake 3.24 ou plus récent sont nécessaires. CMake récupère les versions épinglées de CyUI, CyMCPSDK et des autres bibliothèques. Pour CyMCPSDK 0.7.5, CMake utilise le dépôt voisin `../CyMCPSDK` s’il contient la révision `35d2d4fd85982d3d0ba278594e85fa37f325b4f2`, puis se rabat sur GitHub si nécessaire. Le correctif Streamable HTTP du projet s’applique à la copie de compilation.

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
./Build-Installer.ps1 -BuildDirectory build/release-0.3.5/windows -CMake /chemin/vers/cmake.exe -CyInstaller build/release-0.3.5/tools/cyinstaller-win/cyinstall.exe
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
sh Build-Installer.sh build/release-0.3.5/linux build/release-0.3.5/tools/cyinstaller-linux/cyinstall out/cyinstaller/linux/v0.3.5
```

Le même manifeste produit `.run`, `.deb`, archive portable complète et payloads. Aucun dépôt APT n’est ajouté. Le `.deb` se met à jour via le fichier GitHub vérifié, installé localement par APT. / The shared manifest emits .run/.deb installers and complete portable/update assets. No publisher APT repository is added.

Après les deux builds natifs, fusionnez les fichiers et régénérez les métadonnées communes : / After both native builds, merge the assets and regenerate common metadata:

```sh
python packaging/release.py merge --engine build/release-0.3.5/tools/cyinstaller-win/cyinstall.exe --out out/cyinstaller/v0.3.5 out/cyinstaller/windows/v0.3.5 out/cyinstaller/linux/v0.3.5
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
python packaging/release.py repack --from-release out/cyinstaller/v0.3.5 --engine /path/to/native/cyinstall --out out/repack/native --report build/repack/native-report.json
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

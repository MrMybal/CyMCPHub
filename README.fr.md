<table width="100%">
  <tr>
    <td width="300" align="left" valign="top">
      <a href="Documentation/Documentation.html#/fr/welcome">Manuel hors ligne</a><br>
      <a href="https://github.com/MrMybal/CyMCPHub">Dépôt</a><br>
      <a href="https://github.com/MrMybal/CyMCPHub/issues">Signaler un problème</a><br><br>
      <sub>README</sub><br>
      <a href="README.md">English</a> · <a href="README.fr.md">Français</a>
    </td>
    <td width="400" align="center" valign="middle">
      <img src="Documentation/DocData/assets/cymcphub-logo.png" alt="Logo de CyMCPHub" width="128">
    </td>
    <td width="300" align="right" valign="top">
      <p><sub>Licence de l’application</sub><br><a href="LICENSE"><strong>GPL-3.0-only</strong></a></p>
      <p><sub>Version</sub><br><a href="VERSION.fr.md"><strong>0.3.6</strong></a></p>
      <p><strong>Windows x64 · Linux x64</strong><br><sub>Cible de compilation macOS</sub></p>
    </td>
  </tr>
</table>

<h1 align="center">CyMCPHub</h1>

Un explorateur de bureau pour les serveurs MCP locaux, les SDK et les CLI d’IA, avec un catalogue d’outils consultable et un assistant contextuel. Le Hub retrouve les connexions et partage le catalogue avec un autre client IA.

Les [notes de version](VERSION.fr.md) décrivent les plateformes et les limites actuelles.

[![CyMCPHub avec les onglets d’inventaire local, SDK, CLI, Skills et Journal](Documentation/DocData/assets/images/hub-main.png)](Documentation/DocData/assets/images/hub-main.png)

## Ce que vous pouvez faire

- **Inspecter un connecteur.** Regroupez les serveurs par nom, choisissez une source et un transport, consultez les données de connexion et ajoutez une annotation. Chargez ses outils et ressources, exécutez une action avec des arguments JSON et consultez le journal.
- **Analyser les logiciels locaux.** Choisissez un fichier ou un dossier pour rechercher des marqueurs CyMCPSDK et des CLI connues. Collectez les fichiers `SKILL.md` trouvés dans les analyses ou exposés par un connecteur.
- **Travailler avec l’assistant.** Ouvrez le chat dans une fenêtre séparée qui suit l’onglet actif. Connectez un fournisseur pris en charge, attachez un connecteur et rédigez un Skill pour celui-ci.
- **Partager le catalogue.** Connectez un client en stdio ou en HTTP Streamable local. `mcp_catalog` recherche les applications et leurs outils et peut renvoyer du Markdown.

---

## Lancer CyMCPHub

| Plateforme | Lancement depuis le paquet natif |
| --- | --- |
| Windows x64 | Lancez l’installateur ou ouvrez `CyMCPHub.exe` depuis une version portable. Gardez `CyMCPHubMcp.exe` à côté en mode portable. Les paquets distribués incluent les DLL du runtime Visual C++. |
| Ubuntu 24.04 x64 | Installez `libcurl4t64`, puis lancez `./CyMCPHub` à côté de `CyMCPHubMcp`. L’icône de notification nécessite un bureau compatible AppIndicator et le paquet `libayatana-appindicator3-1`. |
| macOS 14+ · Intel et Apple Silicon | Le workflow de compilation prévoit une cible universelle `CyMCPHub.app`. La compilation et la validation sur un bureau macOS restent à faire. |

Ouvrez [Documentation.html](Documentation/Documentation.html#/fr/welcome) dans votre navigateur depuis le projet ou le paquet extrait. Gardez le dossier `DocData` à côté. Dans le Hub, **Connexion IA** génère la configuration client et permet d’activer le service HTTP en arrière-plan.

Les distributions Windows x64 et Ubuntu 24.04 x64 utilisent CyInstaller 0.1.1 en **mode GitHub explicite** : HTTPS et intégrité SHA-256, sans signature d’éditeur Ed25519. Choisissez le `.exe` Windows, le `.run`/`.deb` Linux ou l’archive `*-portable.zip` complète. Chaque portable possède son propre `UserData` et son updater local ; son dossier complet peut être déplacé. Réglez le démarrage à l’ouverture de session dans **Réglages** pour une installation. [Guide des mises à jour et de migration](Documentation/Documentation.html#/fr/desktop/updates). Les installations locales Ed25519 0.3.4 nécessitent la [procédure de migration distincte](Documentation/Documentation.html#/fr/desktop/trust-migration).

## Téléchargements

CyMCPHub 0.3.6 utilise CyMCPSDK 0.8.0 avec découverte à la demande, comptes par catégorie et grep natif paginé. Code Mode embarqué et l’index documentaire livré sont activés par défaut ; le contenu des documents est lu uniquement à la demande. `--no-code-mode` et `--no-documentation` les désactivent indépendamment. Voir [l’utilisation MCP](Documentation/Documentation.html#/fr/mcp/tools-example) et les [options de compilation](BUILD.md).

Les paquets 0.3.6 contiennent des binaires recompilés et mettent à jour les installations en mode GitHub en préservant leur emplacement et leurs données. Une nouvelle installation propose `CyMCPHub` et autorise une destination personnalisée. Consultez la [procédure de changement d’emplacement](Documentation/Documentation.html#/fr/desktop/install-location) si un déplacement est nécessaire.

- [Installateur Windows x64](https://github.com/MrMybal/CyMCPHub/releases/download/v0.3.6/CyMCPHub-0.3.6-win-x64-setup.exe)
- [Portable Windows x64](https://github.com/MrMybal/CyMCPHub/releases/download/v0.3.6/CyMCPHub-0.3.6-win-x64-portable.zip)
- [Installateur Linux x64](https://github.com/MrMybal/CyMCPHub/releases/download/v0.3.6/CyMCPHub-0.3.6-linux-x64-setup.run)
- [Paquet Ubuntu 24.04 x64](https://github.com/MrMybal/CyMCPHub/releases/download/v0.3.6/CyMCPHub-0.3.6-linux-x64.deb)
- [Portable Linux x64](https://github.com/MrMybal/CyMCPHub/releases/download/v0.3.6/CyMCPHub-0.3.6-linux-x64-portable.zip)

## Connecter un client IA

La page **Réglages**, dans la barre latérale, regroupe les sources d’inventaire, l’intervalle d’actualisation des MCP et la configuration à copier dans un client IA. Par défaut, l’inventaire se relance toutes les minutes, y compris quand la fenêtre est masquée dans la zone de notification. Le service HTTP local propose un port configurable. Le profil **Libre (local)** est sélectionné par défaut et autorise toutes les opérations MCP exposées sans jeton. **Local contrôlé** limite le MCP aux opérations de lecture, **Jeton seul** exige un jeton et autorise toutes les opérations, et **Protégé** exige un jeton et limite le MCP aux opérations de lecture. Chaque profil publie son identité à l’adresse `/.well-known/cymcp`. L’option **Démarrer avec l’application** du service et **Démarrer avec Windows** sont deux réglages indépendants.

1. Dans **Sources**, choisissez le projet et ajoutez sa configuration MCP si nécessaire.
2. Ouvrez **Connexion IA**. Choisissez **stdio** pour laisser le client lancer le serveur MCP du Hub, ou activez **Service MCP (HTTP)** pour utiliser l’application de bureau en cours d’exécution.
3. Copiez la configuration vers votre client. Appelez `mcp_list` pour retrouver l’identifiant du connecteur, puis `mcp_tools` avec cet identifiant pour consulter les schémas. Utilisez `mcp_catalog` avec `format: "markdown"` pour obtenir une synthèse des applications.

Le manuel hors ligne propose un [exemple MCP](Documentation/Documentation.html#/fr/mcp/tools-example) et des [étapes de dépannage](Documentation/Documentation.html#/fr/troubleshooting/inventory) quand un connecteur manque ou que le chargement des outils échoue.

## Trouver de l’aide

Commencez par le [premier lancement guidé](Documentation/Documentation.html#/fr/welcome/start), puis suivez **Suivant** à travers l’inventaire, la connexion MCP, l’assistant, l’arrière-plan et le dépannage. Le [guide de connexion](Documentation/Documentation.html#/fr/mcp/connect) compare stdio/HTTP et les quatre profils d’accès ; le [dépannage des accès](Documentation/Documentation.html#/fr/troubleshooting/access) explique pourquoi la lecture peut fonctionner alors qu’une action est refusée.

Le manuel anglais/français complet utilise le **lecteur CyDoc 0.2.0**, avec recherche locale, étapes illustrées, schémas agrandissables et parcours MCP explorable. Les [commandes du lecteur](Documentation/Documentation.html#/fr/welcome/reader) expliquent la recherche, les favoris et la navigation. Ouvrez le HTML depuis une copie locale en gardant le dossier `DocData` complet à côté ; l’aperçu de fichier GitHub n’exécute pas le lecteur.

## Compiler les sources

Voir les [commandes de compilation et de paquetage en local](BUILD.md). La chaîne utilise CMake 3.24+, un compilateur C++20, Git et Python 3.11+ pour les tests d’intégration et le paquetage. Node.js 22+ permet de régénérer le manuel. Le dépôt contient aussi un [workflow de paquetage manuel](https://github.com/MrMybal/CyMCPHub/blob/main/.github/workflows/native-packages.yml).

---

## Licence

CyMCPHub est distribué sous la [licence publique générale GNU, version 3 uniquement](LICENSE) (`GPL-3.0-only`).

### Licences des dépendances

Les paquets natifs contiennent les notices de leurs composants.

| Composant | Licence | Utilisation |
| --- | --- | --- |
| [CyUI](https://github.com/MrMybal/CyUI) et Dear ImGui | MIT | Interface et composants natifs |
| [CyMCPSDK](https://github.com/MrMybal/CyMCPSDK), nlohmann/json, cpp-httplib, PicoSHA2 et toml++ | MIT | MCP, assistant, JSON, HTTP et configuration |
| [QuickJS-NG](https://github.com/quickjs-ng/quickjs) | MIT | Interpréteur embarqué de Code Mode |
| [CyInsightLib](https://github.com/MrMybal/CyInsightLib) | MIT | Runtime partagé de traces optionnel |
| [QuickJS-NG](https://github.com/quickjs-ng/quickjs) | MIT | Interpréteur embarqué de Code Mode |
| [CyInsightLib](https://github.com/MrMybal/CyInsightLib) | MIT | Runtime partagé de traces optionnel |
| MD4C | MIT | Rendu Markdown |
| Lexilla et Scintilla | [Licence Lexilla/Scintilla](https://www.scintilla.org/License.txt) | Vues texte et code |
| JetBrains Mono | SIL Open Font License 1.1 | Police d’interface |
| [SDL3](https://github.com/libsdl-org/SDL) | zlib | Fenêtres, rendu et zone de notification sous Linux et macOS |
| [CyDoc](https://github.com/MrMybal/CyDoc) | [MIT](Documentation/DocData/CyDoc.LICENSE.txt) | Générateur de documentation et lecteur hors ligne |
| [CyInstaller](https://github.com/MrMybal/CyInstaller), CLI11, miniz et Monocypher | [MIT et notices des composants](https://github.com/MrMybal/CyMCPHub/tree/v0.3.6/.cyinstaller/licenses) | Moteur de mise à jour installé et portable ; notices incluses dans les paquets |

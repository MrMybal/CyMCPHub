---
id: welcome
title: Premiers pas
description: Comprendre le Hub, trouver un connecteur et choisir la suite du parcours.
section: Utiliser CyMCPHub
order: 0
revision: 3
sourceRevision: 3
kind: guide
previous:
next: inventory#connectors
---

CyMCPHub est un explorateur de bureau pour les serveurs MCP locaux, les SDK et les CLI d’IA. Il rassemble les données de connexion, les schémas d’outils, les ressources et les Skills réutilisables. Inspectez un connecteur dans le Hub, utilisez son assistant contextuel ou exposez son catalogue à un autre client IA.

Un **serveur** fournit des outils ou des ressources. Un **connecteur** est un moyen configuré ou découvert de le joindre. Plusieurs connecteurs peuvent partager un nom tout en utilisant des sources ou des transports différents. Le Hub les regroupe sans fusionner leurs réglages.

```diagram
{"type":"flow","title":"Le rôle du Hub","description":"Le Hub découvre les connecteurs depuis les configurations locales et les services en écoute. Son inventaire s’utilise dans la fenêtre de bureau ou depuis un client IA.","nodes":[{"id":"sources","label":"Sources locales","x":0,"y":0},{"id":"hub","label":"Inventaire du Hub","x":230,"y":0},{"id":"desktop","label":"Inspection de bureau","x":460,"y":0},{"id":"client","label":"Client IA via MCP","x":460,"y":130}],"edges":[{"from":"sources","to":"hub"},{"from":"hub","to":"desktop"},{"from":"hub","to":"client"}]}
```

## Ouvrir le Hub {#start}

Sous Windows, ouvrez **CyMCPHub.exe** et gardez **CyMCPHubMcp.exe** à côté pour une copie portable. Sous Ubuntu 24.04 x64, installez `libcurl4t64`, extrayez le paquet natif et lancez `./CyMCPHub`. Conservez les deux exécutables Linux ensemble. Consultez [l’installation et les mises à jour](doc:desktop#updates) pour les installations gérées et la migration.

**Objectif :** trouver un connecteur et consulter ses données de connexion. Préparez un projet avec une configuration MCP ou un service MCP local disponible. Aucun fournisseur d’assistant n’est nécessaire pour ce parcours.

```steps
{"items":[{"title":"Choisir les sources","body":"Ouvrez **Réglages → Sources**. Choisissez le projet ou ajoutez son fichier JSON, JSONC ou TOML de configuration.","result":"Le projet ou la configuration supplémentaire souhaitée est sélectionné.","troubleshooting":"Si aucune configuration n’existe encore, configurez d’abord le serveur dans votre client MCP ou démarrez un service MCP HTTP local."},{"title":"Actualiser l’inventaire","body":"Ouvrez **Serveurs MCP**, effacez la recherche et cliquez sur **Actualiser**.","result":"Un groupe apparaît pour le connecteur configuré ou l’endpoint découvert.","troubleshooting":"Suivez [Un connecteur manque](doc:troubleshooting#inventory) si la liste reste vide."},{"title":"Inspecter un connecteur","body":"Sélectionnez le groupe, choisissez sa source et son transport, puis ouvrez **Connexion**.","result":"Vous identifiez la source, le transport et l’état du connecteur. Poursuivez avec [les outils et les ressources](doc:inventory#actions).","troubleshooting":"Un connecteur stdio configuré reste utilisable lorsque son processus d’origine est arrêté. Consultez [la signification des états](doc:inventory#connectors)."}]}
```

```image
{"id":"hub-window","src":"assets/images/hub-main.png","alt":"Fenêtre de CyMCPHub avec les onglets d’inventaire MCP, SDK, CLI, Skills et Journal.","title":"Fenêtre principale : choisir un groupe, puis son connecteur","controls":"minimal"}
```

## Se repérer {#sections}

| Votre objectif | Point de départ |
| --- | --- |
| Inspecter un serveur, appeler un outil ou lire une ressource | [Explorer l’inventaire](doc:inventory#connectors) |
| Connecter un client IA au Hub | [Choisir stdio ou HTTP](doc:mcp#connect), puis [faire une première requête](doc:mcp#tools-example) |
| Utiliser le chat contextuel ou collecter un Skill | [Assistant et Skills](doc:assistant#chat) |
| Garder le service accessible, mettre à jour ou retrouver les données | [Arrière-plan et données](doc:desktop#background) |
| Résoudre une absence dans l’inventaire ou un échec de connexion | [Dépannage](doc:troubleshooting#inventory) |

## Utiliser ce manuel {#reader}

Ouvrez `Documentation.html` avec le dossier `DocData` complet à côté. La lecture ne nécessite ni serveur ni Node.js. Choisissez l’anglais ou le français dans le lecteur ; les deux éditions couvrent les mêmes pages.

Utilisez l’arbre pour explorer les sujets et **Précédent/Suivant** pour suivre le parcours guidé. Recherchez dans l’en-tête ou appuyez sur **Ctrl+K** ; effacez les filtres de contenu ou de langue si les résultats sont trop restreints. **Mon espace** conserve vos favoris et notes dans ce navigateur. Leur persistance dépend de sa politique de stockage des fichiers locaux.

Agrandissez les captures et les schémas dans le lecteur, puis appuyez sur **Échap** pour revenir. Les graphes interactifs défilent avec la page jusqu’à l’activation d’**Explorer le graphe** ; leur vue textuelle propose les mêmes nœuds et liens documentaires.

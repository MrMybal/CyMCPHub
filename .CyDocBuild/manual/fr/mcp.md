---
id: mcp
title: Connexion et outils MCP
description: Connecter un client IA en stdio ou en HTTP Streamable local.
section: Utiliser CyMCPHub
order: 4
revision: 3
sourceRevision: 3
kind: guide
parent: welcome
previous: inventory#actions
next: assistant#chat
---

## Connecter un client IA {#connect}

**Objectif :** permettre à un autre client MCP de rechercher dans le catalogue du Hub. Préparez un client compatible MCP et au moins un [connecteur dans l’inventaire](doc:inventory#connectors). Choisissez le transport avant de copier la configuration `mcpServers` générée dans **Connexion IA**.

| Mode | Qui lance le serveur ? | À choisir pour… |
| --- | --- | --- |
| **stdio** | Le client lance `CyMCPHubMcp` à la demande | Utiliser un processus MCP dédié sans garder le Hub de bureau ouvert. |
| **Service MCP (HTTP)** | Le Hub de bureau héberge un service local | Se connecter au Hub en cours d’exécution en arrière-plan. |

En **stdio**, copiez la configuration avec le chemin actuel de l’exécutable. La cible macOS place ce binaire dans `CyMCPHub.app/Contents/MacOS/`.

En **HTTP**, ouvrez **Connexion IA → Service MCP (HTTP)**, choisissez le port et le profil d’accès, puis activez le service. L’endpoint par défaut est `http://127.0.0.1:48786/mcp` ; utilisez l’adresse affichée si vous changez le port. Copiez la configuration après avoir appliqué vos changements. Activez **Démarrer avec l’application** pour relancer le service au prochain démarrage du Hub. Le démarrage du Hub à l’ouverture de session est un [réglage distinct](doc:desktop#background).

| Profil d’accès HTTP | Jeton Bearer requis | Opérations MCP autorisées |
| --- | --- | --- |
| **Libre (local)** — par défaut pour les nouveaux réglages | Non | Toutes les opérations exposées |
| **Local contrôlé** | Non | Opérations marquées en lecture seule |
| **Jeton seul** | Oui | Toutes les opérations exposées |
| **Protégé** | Oui | Opérations marquées en lecture seule |

La configuration HTTP copiée inclut un en-tête Authorization uniquement lorsque le profil l’exige. Conservez-la dans un emplacement privé. Tous les profils exposent les métadonnées publiques d’identité à `/.well-known/cymcp`.

Après avoir enregistré la configuration, reconnectez ou rechargez le client et demandez-lui de lister les outils du Hub. **Réussite :** il expose `mcp_list` et `mcp_catalog`. En cas d’échec, suivez les [vérifications côté client](doc:troubleshooting#client).

Les deux exécutables acceptent `--workspace <dossier>` et `--config <fichier>`. Utilisez `--no-port-scan` pour désactiver la découverte TCP. Le serveur accepte aussi `--list` pour afficher l’inventaire en JSON puis quitter.

## Outils publics {#tools}

Les profils en lecture seule permettent de lister les schémas et de lire les ressources ; ils bloquent `mcp_call`, les annotations, la collecte, l’importation et l’enregistrement des Skills ainsi que `mcp_disconnect`. Une opération de lecture comme `mcp_tools` peut lancer une session stdio dédiée. Ce classement ne garantit pas l’absence d’effets de bord pour chaque requête au serveur distant.

| Outil | Opération |
| --- | --- |
| `mcp_list` | Lister et filtrer les connecteurs. Utilisez `refresh: true` pour actualiser et `groupKey` pour retrouver les connecteurs qui partagent un nom. |
| `mcp_catalog` | Rechercher des applications et leurs outils. Choisissez `format: "markdown"` pour obtenir une synthèse. Utilisez `id` ou `includeStdio` pour demander l’accès à un catalogue stdio. |
| `mcp_get` | Lire la source, les données de connexion et l’annotation à partir de l’identifiant du connecteur. |
| `mcp_annotate` | Remplacer une annotation. Fournissez une chaîne vide pour l’effacer. |
| `mcp_tools` et `mcp_call` | Obtenir les schémas des actions d’un connecteur et exécuter l’action choisie avec ses arguments. |
| `mcp_resources` et `mcp_read_resource` | Lister et lire les ressources du connecteur sélectionné. |
| `mcp_disconnect` | Fermer la session établie par le Hub. |
| `mcp_journal` | Récupérer le journal du processus courant en JSON Lines. |
| `mcp_list_skills` et `mcp_read_skill` | Rechercher et lire les Skills enregistrés dans le Hub. |
| `mcp_collect_skills` et `mcp_import_skill` | Collecter les Skills d’un connecteur ou importer un fichier du projet. |
| `mcp_save_skill` | Valider et enregistrer un nouveau Skill pour le connecteur choisi. |
| `sdk_scan` | Analyser un logiciel via un `path` relatif au projet. Utilisez `includePath: false` pour limiter les résultats à cette cible. |

## Faire une première requête {#tools-example}

**Objectif :** obtenir un catalogue d’outils sans appeler d’outil du serveur cible. Terminez d’abord la connexion ci-dessus. Le nom `notes` est un terme de recherche d’exemple ; utilisez un nom de votre inventaire ou omettez `query`.

```steps
{"items":[{"title":"Trouver le connecteur","body":"Appelez `mcp_list` avec `{\"query\":\"notes\",\"limit\":10,\"refresh\":true}`.","result":"Le tableau `servers` contient un connecteur correspondant et son `id`. Lorsque `nextOffset` est présent, passez sa valeur dans `offset` pour obtenir la page suivante.","troubleshooting":"Retirez `query` pour élargir la recherche, puis suivez les [vérifications d’inventaire](doc:troubleshooting#inventory) si aucun connecteur n’apparaît."},{"title":"Consulter ses outils","body":"Appelez `mcp_get`, puis `mcp_tools`, chacun avec `{\"id\":\"<connector-id>\"}`. Remplacez `<connector-id>` par l’identifiant renvoyé.","result":"La source et le transport correspondent au serveur voulu, et la liste d’outils contient les schémas JSON d’entrée. Un connecteur stdio lance une session dédiée.","troubleshooting":"Si les schémas restent indisponibles, vérifiez [le transport et l’authentification](doc:troubleshooting#tools)."},{"title":"Lire le catalogue","body":"Appelez `mcp_catalog` avec `{\"format\":\"markdown\",\"toolLimit\":10}`. Ajoutez `id` pour inclure un connecteur stdio précis si nécessaire.","result":"La réponse contient une synthèse Markdown. Par défaut, le catalogue interroge les connecteurs HTTP confirmés.","troubleshooting":"La découverte et l’exécution des outils sont distinctes. Vérifiez le profil avant d’essayer `mcp_call`."}]}
```

## De la découverte à l’action {#workflow}

Ce graphe relie les étapes d’inspection à la référence ci-dessus. L’appel d’un outil reste facultatif : reprenez son nom exact et ses arguments depuis `mcp_tools`, puis vérifiez `result.isError` en plus des erreurs de transport. Consultez [l’appel d’outils dans le Hub](doc:inventory#actions) pour la tâche équivalente dans l’interface.

```graph
{"id":"mcp-workflow","title":"Trouver, inspecter, appeler si besoin, diagnostiquer","nodes":[{"id":"list","title":"Trouver un connecteur","description":"mcp_list renvoie les identifiants des connecteurs.","x":0,"y":0,"outputs":[{"id":"next","label":"ID","type":"exec"}],"link":"doc:mcp#tools-example"},{"id":"schema","title":"Consulter les schémas","description":"mcp_get et mcp_tools confirment la source et les entrées.","x":0,"y":110,"inputs":[{"id":"in","label":"ID","type":"exec"}],"outputs":[{"id":"next","label":"Schéma","type":"exec"}],"link":"doc:mcp#tools"},{"id":"call","title":"Appeler l’outil choisi","description":"mcp_call exige un profil autorisé et des arguments conformes au schéma.","x":0,"y":220,"inputs":[{"id":"in","label":"Schéma","type":"exec"}],"outputs":[{"id":"next","label":"Résultat","type":"exec"}],"link":"doc:inventory#actions"},{"id":"journal","title":"Consulter le journal","description":"mcp_journal couvre le processus qui traite cette connexion.","x":0,"y":330,"inputs":[{"id":"in","label":"Résultat","type":"exec"}],"link":"doc:troubleshooting#tools"}],"links":[{"from":["list","next"],"to":["schema","in"]},{"from":["schema","next"],"to":["call","in"]},{"from":["call","next"],"to":["journal","in"]}]}
```

Si la liste ou les schémas manquent, consultez [Dépanner les connexions MCP](doc:troubleshooting#inventory).

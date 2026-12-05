---
id: mcp
title: Connexion et outils MCP
description: Connecter un client IA en stdio ou en HTTP Streamable local.
section: Utiliser CyMCPHub
order: 4
revision: 5
sourceRevision: 5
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

Après avoir enregistré la configuration, reconnectez ou rechargez le client. **Réussite :** il expose `cy_tools_search`, `cy_tools_describe`, `cy_tools_call`, `cy_resources_read` et `cy_resources_grep`. Découvrez `mcp.list` et `mcp.catalog`, chargez leurs schémas, puis appelez-les via `cy_tools_call`. En cas d’échec, suivez les [vérifications côté client](doc:troubleshooting#client).

Les deux exécutables acceptent `--workspace <dossier>` et `--config <fichier>`. Utilisez `--no-port-scan` pour désactiver la découverte TCP. Le serveur accepte aussi `--list` pour afficher l’inventaire en JSON puis quitter.

## Outils publics {#tools}

Le tableau conserve les noms historiques. Appelez-les via `cy_tools_call({name,arguments})`. Les noms canoniques utilisent des points : `mcp.list`, `mcp.catalog`, `mcp.get`, `mcp.annotate`, `mcp.tools`, `mcp.call`, `mcp.resources`, `mcp.read_resource`, `mcp.disconnect`, `diagnostics.journal`, `skills.list`, `skills.read`, `skills.collect`, `skills.import`, `skills.save` et `sdk.scan`. Les deux formes ont les mêmes schémas et permissions. Les noms historiques apparaissent dans `general` et sont comptés comme alias.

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

Appelez d’abord `cy_tools_search({view:"categories"})` pour obtenir les catégories et leurs nombres de fonctions. Utilisez `cy_tools_search({category:"mcp",query:"catalog"})` pour rechercher les noms et descriptions sans recevoir tous les schémas. Chargez uniquement le schéma nécessaire avec `cy_tools_describe({name:"mcp.catalog"})`. Si `nextCursor` est présent, reprenez les mêmes filtres avec ce curseur. Dans les étapes ci-dessous, appelez l’opération nommée via `cy_tools_call`.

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

## Filtrer un résultat volumineux {#result-grep}

Fournissez `grep` lors de l’appel :

```json
{"name":"cy_tools_call","arguments":{"name":"mcp.catalog","arguments":{},"grep":{"text":"description","ignore_case":true,"limit":10,"context_lines":1}}}
```

La commande s’exécute une fois. Le SDK conserve le résultat complet et renvoie les lignes trouvées avec leur contexte, `resource.uri` et éventuellement `nextCursor`. Pour continuer, appelez `cy_resources_grep` avec cet URI, ce curseur et exactement les mêmes options de recherche. Ne relancez pas la commande pour obtenir une autre page. La recherche est littérale, avec repli des lettres ASCII ; `limit` vaut 1 à 100 et le contexte 0 à 5 lignes. Les résultats expirent après cinq minutes et les curseurs après 60 secondes. L’erreur `ResultFilterFailed` indique que la commande s’est déjà terminée ; ne rejouez pas une écriture automatiquement. Le filtre fonctionne avec les deux gateways, sans exécutable externe.

## Code Mode optionnel {#code-mode}

Code Mode est activé par défaut dans les versions distribuées. Il expose `cy_tools_execute` ; `--no-code-mode` conserve les cinq outils de découverte et `--code-mode` le réactive. Une version compilée avec `CYMCP_BUILD_CODE_MODE=OFF` reste utilisable sans l’interpréteur. Le JavaScript s’exécute dans le Hub et y conserve les valeurs intermédiaires :

```js
const listed = await tools.call('mcp.list', {query: input.query});
const names = [];
for (const server of listed.servers) {
  const item = await tools.call('mcp.get', {id: server.id});
  names.push(item.name);
}
return names;
```

Passez ce corps de fonction dans `code` et un objet comme `{"query":"notes"}` dans `input`. La réponse contient seulement `result` et le nombre d’appels terminés `calls`, ou une ressource conservée si elle est volumineuse. Les règles d’accès et l’annulation restent appliquées. Une erreur ultérieure n’annule pas les actions précédentes. Aucun Node.js, shell ou processus JavaScript auxiliaire n’est nécessaire.

## Index documentaire optionnel {#documentation}

L’index documentaire est activé par défaut dans les deux exécutables. Le fichier livré `examples/documentation.json` est recherché relativement à l’exécutable, y compris après déplacement d’une copie portable. Utilisez `cy_tools_search({view:"documentation"})`, avec les filtres `kind:"ai"` ou `kind:"app"`. L’index expose un guide IA et le manuel CyDoc bilingue complet comme ressources explicitement enregistrées. Leur contenu est lu uniquement à la demande. Lisez les entrées `readable:true` avec `cy_resources_read` ; suivez `firstUri` et `nextUri` pour les documents volumineux, ou recherchez dans leur URI avec le grep.

L’index JSON est configurable avec `--documentation-index FILE` ou `CYMCP_HUB_DOCUMENTATION_INDEX`. Chaque entrée possède `id`, `title`, `uri` et, facultativement, `kind`, `format`, `mime_type`, `description`, `language` et `version`. Un `path` optionnel, relatif au fichier d’index, autorise ce fichier précis comme ressource lisible. Les fichiers sont chargés à la première lecture, avec une limite de 16 Mio, puis conservés comme instantanés immuables. Redémarrez le service après modification des documents. Sans `path`, l’entrée reste un lien : le SDK ne la télécharge pas. CyDoc, Markdown, HTML, PDF, OpenAPI et les étiquettes de format personnalisées sont acceptés comme métadonnées ; l’index ne convertit pas les formats. `--no-documentation` ou `enabled:false` désactive l’index.

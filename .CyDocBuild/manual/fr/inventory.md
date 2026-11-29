---
id: inventory
title: Explorer l’inventaire
description: Trouver les connecteurs locaux, consulter leurs outils et analyser les logiciels.
section: Utiliser CyMCPHub
order: 1
revision: 2
sourceRevision: 2
kind: guide
parent: welcome
previous: welcome#start
next: mcp#connect
---

## Serveurs et connecteurs {#connectors}

**Serveurs MCP** regroupe les connecteurs de même nom. Chaque source, transport et annotation reste associé à son connecteur. La recherche et le filtre d’activité affinent la liste des groupes.

**MCP confirmé** indique qu’un endpoint HTTP local a répondu à l’initialisation MCP. La découverte TCP teste `/mcp` sur les ports en écoute sur la boucle locale. Le Hub peut aussi vérifier un chemin HTTP local configuré. **Processus repéré** signifie que la commande d’un connecteur stdio configuré correspond à un processus local lisible. L’authentification et les droits d’accès aux processus peuvent influer sur ces résultats.

Le Hub lit les réglages courants de Codex, Claude Desktop, Claude Code, VS Code, Cursor, Gemini CLI, Windsurf et OpenCode. Les données de connexion masquent les valeurs des identifiants configurés. Récupérez-les localement depuis leur fichier source.

## Appeler les outils et lire les ressources {#actions}

**Objectif :** exécuter une action choisie sur un connecteur précis. Commencez par [retrouver sa connexion](doc:welcome#start) et démarrez le serveur cible s’il utilise HTTP.

```steps
{"items":[{"title":"Charger les schémas","body":"Ouvrez **Outils** sur le connecteur sélectionné et chargez sa liste. Choisissez une action, puis lisez sa description et son schéma d’entrée.","result":"Vous connaissez l’action exacte et les champs JSON requis. Une connexion stdio lance un processus dédié.","troubleshooting":"Si la liste ne se charge pas, vérifiez [le transport et les identifiants](doc:troubleshooting#tools)."},{"title":"Exécuter l’action choisie","body":"Saisissez un objet JSON avec les champs et les types exigés par le schéma, puis exécutez l’action.","result":"La réponse apparaît. Vérifiez son contenu et les éventuelles erreurs de l’outil avant de considérer l’action comme réussie.","troubleshooting":"Pour des arguments invalides, comparez le JSON au schéma. Pour une erreur de connexion, ouvrez **Journal**."},{"title":"Lire une ressource ou fermer la session","body":"Utilisez **Ressources** pour lister et lire une URI disponible. Choisissez **Déconnecter** pour fermer la session de ce connecteur.","result":"Le contenu de la ressource s’affiche ou la session sélectionnée se ferme. La déconnexion arrête le processus stdio lancé pour cette session."}]}
```

Le **Journal** indique les opérations, les statuts HTTP et les diagnostics de l’assistant. Copiez-le en JSON Lines pour partager un diagnostic ; relisez-le d’abord pour retirer les informations que vous ne souhaitez pas divulguer. Un client MCP séparé possède son [propre journal de processus](doc:troubleshooting#tools).

## Rechercher des SDK et des CLI {#software}

Dans **SDK** ou **CLI**, choisissez un dossier ou un fichier. Le Hub recherche des références de compilation CyMCPSDK, des noms de bibliothèques, des marqueurs binaires et des noms de CLI connues. Il lit les fichiers sans les exécuter. L’inventaire CLI peut inclure les exécutables trouvés dans le `PATH`. Chaque résultat affiche son chemin et les indices de détection.

**Réussite :** le résultat indique un chemin et un indice de détection. Un marqueur révèle la présence d’un composant sans prouver qu’il est configuré ou en cours d’exécution. Pour réutiliser les fichiers `SKILL.md` découverts, poursuivez avec [la collecte des Skills](doc:assistant#skills).

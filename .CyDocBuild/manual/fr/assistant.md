---
id: assistant
title: Assistant et Skills
description: Ouvrir le chat séparé et collecter ou rédiger des Skills réutilisables.
section: Utiliser CyMCPHub
order: 2
revision: 2
sourceRevision: 2
kind: guide
parent: inventory
previous: mcp#tools-example
next: desktop#background
---

## Travailler avec l’onglet courant {#chat}

**Objectif :** interroger l’assistant sur le connecteur sélectionné avec son contexte. Vous devez disposer d’un fournisseur pris en charge, installé et configuré, par exemple la CLI Codex.

1. Choisissez un connecteur dans **Serveurs MCP**, puis ouvrez **Assistant**. Une fenêtre de chat séparée apparaît.
2. Sélectionnez et connectez un fournisseur disponible. Le chat reçoit l’onglet actif et la sélection du Hub ; vérifiez qu’ils correspondent à votre tâche.
3. Utilisez **Ouvrir dans l’assistant** sur le connecteur pour attacher ses outils. Demandez à l’assistant d’en consulter les schémas, puis décrivez l’action souhaitée.

**Réussite :** le fournisseur est connecté et le chat se réfère au bon connecteur. Si le fournisseur est indisponible, vérifiez son installation et sa connexion au compte en dehors du Hub. Si les outils du connecteur ne se chargent pas, suivez les [étapes de dépannage MCP](doc:troubleshooting#tools).

```image
{"id":"chat-window","src":"assets/images/hub-assistant.png","alt":"Fenêtre séparée de l’assistant CyMCPHub qui affiche l’onglet Serveurs MCP en contexte.","title":"Fenêtre de l’assistant et onglet courant du Hub","controls":"minimal"}
```

## Collecter ou rédiger un Skill {#skills}

Après une analyse de logiciel, consultez les fichiers `SKILL.md` détectés. Depuis le sous-onglet **Skills** d’un connecteur, collectez le Markdown fourni comme ressource ou via `search_skills` et `get_skill`. La bibliothèque **Skills** permet d’ouvrir et de copier les documents collectés.

Utilisez **Créer avec l’assistant** pour préparer une demande de Skill pour le connecteur sélectionné. Demandez à l’assistant de consulter les descriptions des outils et d’enregistrer un Markdown avec les champs YAML `name` et `description`. Relisez le texte enregistré avant de l’utiliser dans un autre client.

**Réussite :** le Skill apparaît dans la bibliothèque et son Markdown décrit le connecteur voulu. Collecter ou rédiger un Skill enregistre des instructions ; cela n’exécute pas la tâche décrite. Vos documents collectés utilisent le [dossier de données partagé](doc:desktop#data).

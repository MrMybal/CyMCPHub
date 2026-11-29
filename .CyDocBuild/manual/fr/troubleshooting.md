---
id: troubleshooting
title: Dépanner les connexions MCP
description: Résoudre les problèmes d’inventaire, d’authentification, de profil d’accès et de mise à jour.
section: Utiliser CyMCPHub
order: 5
revision: 3
sourceRevision: 3
kind: guide
parent: welcome
previous: desktop#background
next:
---

Partez du symptôme. Après une correction de configuration, actualisez ou reconnectez le client concerné avant de réessayer.

| Symptôme | Vérification et solution | Résultat attendu |
| --- | --- | --- |
| Aucun connecteur dans la liste | [Effacer les filtres et vérifier les sources](doc:troubleshooting#inventory) | La source et le transport attendus apparaissent. |
| Connecteur présent, outils indisponibles | [Vérifier le transport, les identifiants et le Journal](doc:troubleshooting#tools) | `mcp_tools` renvoie les schémas. |
| Le client ne peut pas joindre le Hub | [Vérifier l’exécutable ou les réglages HTTP](doc:troubleshooting#client) | Le client liste les outils publics du Hub. |
| La lecture fonctionne, une action est refusée | [Vérifier le profil d’accès](doc:troubleshooting#access) | Une opération volontairement autorisée réussit. |
| Les commandes de mise à jour sont indisponibles | [Vérifier l’installation gérée](doc:troubleshooting#updates) | La version attendue est installée et démarre. |

## Un connecteur manque dans l’inventaire {#inventory}

1. Effacez la recherche et désactivez **Groupes actifs uniquement** dans **Serveurs MCP**.
2. Dans **Sources**, sélectionnez le projet du connecteur et vérifiez que son fichier JSON, JSONC ou TOML est pris en compte. Activez **Rechercher sur les ports TCP locaux** pour détecter les services en écoute sur la boucle locale.
3. Cliquez sur **Actualiser** et ouvrez le groupe. Chaque connecteur possède sa propre source, son transport et son état. Vous pouvez ouvrir une entrée stdio configurée depuis **Outils**, même si le processus d’origine est arrêté.

L’exécutable MCP peut afficher l’inventaire. Sous Windows, lancez-le depuis le dossier extrait.

```powershell
.\CyMCPHubMcp.exe --workspace . --no-port-scan --list
```

Sous Linux, lancez `./CyMCPHubMcp --workspace . --no-port-scan --list`. Ajoutez `--config <fichier>` pour inclure une configuration séparée. Retirez `--no-port-scan` pour inclure les ports TCP détectés.

**Vérifier :** le connecteur apparaît avec la source et le transport voulus. **Processus repéré** indique une observation de processus ; seul **MCP confirmé** atteste d’une initialisation HTTP réussie. Poursuivez avec [le chargement des schémas](doc:inventory#actions).

## Le connecteur s’ouvre mais ses outils restent indisponibles {#tools}

1. Sélectionnez le connecteur voulu et ouvrez **Connexion**. Vérifiez son transport et son fichier source. En HTTP, confirmez le chemin et démarrez le serveur avant de réessayer.
2. Pour un statut HTTP 401 ou 403, vérifiez que la configuration fournit l’authentification Bearer attendue. Si elle indique une variable d’environnement, définissez-la dans l’environnement qui lance le Hub et rouvrez l’application.
3. Si le journal signale un JSON invalide ou une requête HTTP rejetée, relevez la méthode et le statut. Vérifiez que l’URL est celle de l’endpoint HTTP Streamable et qu’il accepte l’initialisation MCP. Après avoir corrigé la configuration, utilisez **Déconnecter**, actualisez l’inventaire et rechargez les outils.

Ouvrez **Journal** dans l’application de bureau pour consulter ses opérations. Pour diagnostiquer une requête envoyée par un processus MCP séparé, appelez `mcp_journal` depuis cette même connexion. Chaque journal couvre son propre processus.

**Vérifier :** le chargement de la liste renvoie les schémas des outils. Si un appel ultérieur échoue, consultez ses arguments et son champ `result.isError` ; une requête HTTP réussie ne prouve pas à elle seule la réussite de l’outil.

## Un client ne parvient pas à joindre le Hub {#client}

En **stdio**, vérifiez que la configuration copiée cible l’exécutable `CyMCPHubMcp` actuel et que le client peut le lancer. Gardez le chemin de l’exécutable et ses arguments dans leurs champs JSON distincts.

En **HTTP**, vérifiez dans cet ordre :

1. Le Hub tourne et le **Service MCP (HTTP)** indique qu’il est démarré.
2. Le client utilise le port affiché et l’endpoint `/mcp`, plutôt qu’une ancienne adresse copiée. Si le démarrage échoue, consultez l’erreur du service et choisissez un port disponible.
3. Pour **Jeton seul** ou **Protégé**, utilisez l’en-tête Authorization de la configuration nouvellement copiée. **Libre (local)** et **Local contrôlé** n’exigent pas de jeton.
4. Reconnectez ou rechargez le client après avoir enregistré la configuration.

**Vérifier :** le client liste `mcp_list` et `mcp_catalog`. La page [Connexion et outils](doc:mcp#connect) détaille le choix du transport et les profils.

## La lecture fonctionne mais une opération est refusée {#access}

Si `mcp_list` fonctionne mais que `mcp_call` ou l’enregistrement d’un Skill est refusé, vérifiez le profil d’accès du service. **Local contrôlé** et **Protégé** autorisent uniquement les opérations marquées en lecture seule. Un jeton valide ne supprime pas cette restriction. Gardez un profil adapté à votre usage ; choisissez **Jeton seul** ou **Libre (local)** pour autoriser volontairement toutes les opérations MCP exposées, puis enregistrez et recopiez la configuration client.

**Vérifier :** l’opération voulue est autorisée, ou le client utilise uniquement les outils de lecture. Si le connecteur cible renvoie lui-même une erreur d’autorisation, vérifiez [ses propres identifiants](doc:troubleshooting#tools).

## Les mises à jour sont indisponibles ou échouent {#updates}

| Symptôme | Solution |
| --- | --- |
| Le Hub demande une installation ou une réparation avec CyInstaller | Utilisez le setup hors ligne de votre plateforme. Une copie portable n’est pas une installation gérée. |
| Une première installation refuse un dossier occupé | Choisissez le nouveau dossier proposé ou un dossier vide ; suivez le [guide de migration](doc:desktop#updates). |
| La recherche ou le téléchargement en ligne échoue | Vérifiez le réseau et la disponibilité de la release complète. Utilisez le setup hors ligne si nécessaire. |
| La vérification SHA-256 ou de politique de confiance échoue | N’appliquez pas ce paquet ; récupérez une release complète depuis la source de distribution du projet. |
| Les mises à jour sont indisponibles sous macOS | Les mises à jour CyInstaller sont indisponibles sur cette cible. |

**Vérifier :** le Hub redémarre avec la version attendue et conserve les annotations et les Skills dans son [dossier de données](doc:desktop#data).

Une ancienne installation locale Ed25519 ne peut pas se mettre à jour directement vers le mode GitHub. Suivez la [migration de confiance](doc:desktop#trust-migration) sans effacer son reçu.

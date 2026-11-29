---
id: desktop
title: Arrière-plan et données
description: Garder le Hub accessible et retrouver les annotations et Skills.
section: Utiliser CyMCPHub
order: 3
revision: 7
sourceRevision: 7
kind: guide
parent: welcome
previous: assistant#skills
next: troubleshooting#inventory
---

## Garder le Hub accessible {#background}

Quand l’icône de la zone de notification est disponible, fermer la fenêtre principale laisse le Hub actif. Le menu de l’icône permet de rouvrir la fenêtre principale ou l’assistant, d’activer le démarrage à l’ouverture de session et de quitter l’application. `--tray` démarre avec la fenêtre principale masquée. Sous Ubuntu, l’affichage de l’icône nécessite un bureau qui prend en charge AppIndicator et le paquet `libayatana-appindicator3-1`.

Dans **Réglages**, **Démarrer avec Windows** lance le Hub à l’ouverture de session ; **Démarrer avec l’application** lance son service HTTP au démarrage du Hub. Activez les deux pour rendre ce service disponible après ouverture de session. L’inventaire MCP s’actualise toutes les minutes par défaut, même lorsque la fenêtre est masquée ; modifiez l’intervalle dans **Réglages**. Ces réglages ne contrôlent pas un processus stdio séparé lancé par un autre client.

## Retrouver le dossier de données {#data}

| Système | Par défaut |
| --- | --- |
| Windows | `%LOCALAPPDATA%\CyMCPHub` |
| Linux | `$XDG_DATA_HOME/cymcphub` ou `~/.local/share/cymcphub` |
| macOS | `~/Library/Application Support/CyMCPHub` |
| Portable gérée (Windows/Linux) | `UserData` à côté des exécutables |

La fenêtre et le serveur stdio partagent les annotations et les Skills de ce dossier. Les versions installées et de développement acceptent `CYMCP_HUB_DATA` pour utiliser un autre dossier. Une portable gérée utilise toujours son propre `UserData`. Le journal est conservé en mémoire pour le processus courant.

## Installer ou mettre à jour CyMCPHub {#updates}

L’installateur personnel propose un dossier nommé `CyMCPHub` sous l’emplacement des programmes déjà prévu pour votre compte. Vous pouvez choisir un autre dossier si votre compte dispose des droits d’écriture nécessaires ; Program Files n’est pas imposé. Les réglages, annotations et Skills restent dans le [dossier de données](doc:desktop#data) séparé.

Avant une migration depuis Inno Setup ou un autre installateur, sauvegardez les données hors du dossier du programme et fermez le Hub, son service d’arrière-plan et son updater. Si la destination est occupée, utilisez le désinstalleur pris en charge par l’ancienne installation en conservant la configuration et les données, puis vérifiez que la cible est disponible avant de lancer le setup hors ligne. Ne contournez pas un dossier occupé en ajoutant un suffixe d’installateur ou en supprimant des fichiers non identifiés. Désactivez l’ancien démarrage à l’ouverture de session et vérifiez la nouvelle installation avant de le réactiver.

1. Dans une installation gérée, ouvrez **Mises à jour → Rechercher une mise à jour**. CyInstaller consulte le canal configuré. La recherche automatique suit l’intervalle du moteur.
2. Choisissez **Télécharger la mise à jour**. CyInstaller consulte la release du dépôt GitHub public configuré via HTTPS et vérifie l’intégrité SHA-256. La version 0.3.5 utilise explicitement le mode GitHub, sans signature d’éditeur Ed25519.
3. Enregistrez vos modifications et choisissez **Quitter et mettre à jour**. CyInstaller attend la fermeture du Hub et le relance. Après une mise à jour, le moteur suit le bon démarrage et peut proposer de revenir à la version précédente.

Sous Ubuntu 24.04 x64, choisissez le setup `.run` pour une installation personnelle, ou installez le `.deb` téléchargé avec `sudo apt install ./CyMCPHub-0.3.5-linux-x64.deb`. Rendez le `.run` exécutable avant de le lancer. La bibliothèque libcurl du système reste nécessaire. Une mise à jour `.deb` télécharge et vérifie le paquet GitHub, puis confie l’installation du fichier local à APT avec les droits administrateur. Aucun dépôt APT éditeur n’est ajouté. Les deux formats utilisent les mêmes commandes de mise à jour dans l’application. La cible de compilation macOS ne dispose pas des mises à jour CyInstaller.

Les mises à jour en ligne nécessitent une release complète et accessible sans connexion GitHub. Installez une copie portable ou réparez un moteur manquant avec le setup hors ligne. **Réussite :** le Hub redémarre avec la version installée attendue et vos annotations et Skills restent accessibles. Si les mises à jour sont indisponibles, consultez [le dépannage des mises à jour](doc:troubleshooting#updates).

Le setup n’active pas le démarrage à l’ouverture de session par défaut. Réglez cette préférence dans **Réglages** après installation.

### Conserver ou changer l’emplacement d’une installation {#install-location}

Les paquets 0.3.5 corrigés conservent les mêmes binaires applicatifs et la même version. Une nouvelle installation propose `CyMCPHub` ; changer cette valeur par défaut ne déplace aucune installation existante, y compris celle installée dans `CyMCPHub-CyInstaller`. Elle peut continuer à fonctionner et à se mettre à jour dans son emplacement actuel. La seule correction du paquetage ne constitue pas une nouvelle version applicative pour la recherche de mises à jour.

Pour déplacer une copie installée, sauvegardez ses données hors des deux dossiers du programme, fermez le Hub et son service d’arrière-plan, puis désactivez le démarrage à l’ouverture de session. Utilisez son désinstalleur normal en conservant la configuration et les données. Une fois son enregistrement retiré normalement et la destination disponible, lancez le setup corrigé avec le même périmètre personnel/machine et choisissez le dossier souhaité. Vérifiez le démarrage, les réglages, les annotations et les Skills, puis réactivez le démarrage à l’ouverture de session si souhaité. Ne renommez pas un dossier installé et ne modifiez pas les reçus ou le registre. Pour un `.deb`, utilisez APT pour retirer/réinstaller le paquet ; son emplacement est fixé par le paquet. Les copies portables suivent la [procédure distincte de déplacement du dossier complet](doc:desktop#portable).

## Utiliser une copie portable autonome {#portable}

Téléchargez l’archive utilisateur `*-portable.zip`, extrayez-la entièrement et ouvrez le Hub qu’elle contient. Gardez `_cyinstall`, `UserData` et tous les fichiers d’exécution ensemble. Le fichier `*-portable-payload.zip` est destiné à l’updater ; ce n’est pas l’archive initiale à extraire pour utiliser l’application.

Chaque copie conserve ses réglages, annotations, Skills et identifiants du service dans son propre `UserData`. Déplacez le dossier complet après fermeture du Hub et de l’updater. Ses commandes de mise à jour utilisent le moteur `_cyinstall` de cette copie et préservent ses données lors des mises à jour et retours arrière, sans enregistrer d’installation ni modifier une autre copie. Le démarrage à l’ouverture de session est indisponible en mode portable. Si deux copies hébergent un service HTTP, choisissez des ports différents.

Les comptes des fournisseurs et les sources d’inventaire restent ceux de vos clients externes. Sous Windows, l’identifiant HTTP portable est chiffré pour le compte Windows ; sur un autre ordinateur ou compte, recopiez la configuration client générée si l’identifiant change.

Pour une ancienne portable non gérée, extrayez la nouvelle archive dans un dossier distinct. Après fermeture de l’ancien Hub, copiez les réglages, annotations et Skills souhaités de son ancien dossier de données vers le nouveau `UserData` ; ne copiez pas l’état de l’updater. Vérifiez la nouvelle copie avant de retirer l’ancienne.

## Migrer une installation locale Ed25519 {#trust-migration}

L’installateur local 0.3.4 préparé précédemment utilisait Ed25519. Une installation ayant adopté cette politique refuse un retour au mode GitHub par une mise à jour ordinaire. C’est attendu, même si l’identifiant de l’application reste identique. Les releases publiques jusqu’à la 0.3.3 utilisaient l’ancien installateur.

Sauvegardez le [dossier de données](doc:desktop#data) et fermez l’ancienne copie. Pour une copie installée, utilisez son désinstalleur existant en conservant la configuration et les données, puis installez la 0.3.5 dans un autre dossier vide ; l’ancien enregistrement CyInstaller doit être retiré normalement avant de réutiliser le même identifiant applicatif. Vous pouvez aussi extraire séparément l’archive portable gérée. Réutilisez les chemins des données installées, ou copiez explicitement les données portables dans `UserData`, puis vérifiez la nouvelle version et les données conservées. Gardez la sauvegarde et l’ancien installateur de confiance pour une récupération ; n’effacez et ne modifiez jamais un reçu de confiance pour forcer une mise à jour.

## Licence de l’application {#license}

CyMCPHub est distribué sous la licence publique générale GNU, version 3 uniquement (`GPL-3.0-only`). Le fichier `LICENSE` à la racine de chaque paquet contient le texte de la licence. Le paquet contient aussi les notices des dépendances.

# CyMCPHub 0.3.6

- Code Mode est compilé et activé par défaut, avec un interpréteur JavaScript embarqué et une option de désactivation.
- L’index documentaire livré est activé par défaut ; son guide IA et son manuel bilingue complet sont lus à la demande, y compris depuis une copie portable déplacée.
- ToolGateway apporte les schémas différés, les comptes par catégorie et le grep natif paginé sans rejouer les commandes.

- Les installateurs Windows/Linux et les archives portables autonomes utilisent le mode GitHub explicite avec HTTPS et SHA-256, sans signature Ed25519 annoncée. Le démarrage à l’ouverture de session se règle dans Réglages.

- Interface revue avec une barre latérale CyUI, une page Réglages et une barre d’état.
- Actualisation de l’inventaire en arrière-plan, port et mode d’accès HTTP configurables, et réglages de démarrage distincts pour l’application et son service MCP.
- Journal avec recherche et filtre des problèmes, dont les refus d’authentification pendant la découverte des MCP.
- Aperçu Markdown des Skills collectés et filtre des connecteurs à vérifier dans l’inventaire.

- CyInstaller gère les mises à jour Windows/Linux en mode GitHub, les recherches en arrière-plan, la confirmation du démarrage et le retour arrière.
- CyMCPSDK 0.8.0 conserve l’annonce MCP locale, les quatre profils d’accès et la compatibilité HTTP du Hub.
- Installation Windows par utilisateur avec raccourci du menu Démarrer et désinstallation.

- Inventaire des serveurs MCP HTTP locaux et stdio configurés, regroupés par nom de connecteur.
- Analyse des SDK et CLI, annotations, journal et bibliothèque partagée de fichiers `SKILL.md`.
- Chat IA dans une fenêtre séparée avec l’onglet actif et l’élément sélectionné en contexte.
- Service MCP local avec catalogue consultable et export en Markdown.
- Versions Windows x64 et Ubuntu 24.04 x64. Le workflow de paquetage cible aussi macOS 14+ sur Intel et Apple Silicon. Cette cible reste à compiler et à valider sur un bureau macOS.

Sous Linux, la zone de notification dépend de la prise en charge d’AppIndicator par le bureau. L’inventaire voit les processus et ports accessibles au compte courant. L’interface des connecteurs couvre le transport stdio et HTTP Streamable pour les outils et ressources.

Les portables gérées conservent réglages, annotations, Skills et identifiants du service dans leur propre dossier UserData. L’installateur local Ed25519 0.3.4 nécessite une migration dans un dossier distinct vers le mode GitHub ; une rétrogradation ordinaire de confiance est refusée. Linux propose .run et .deb sans ajouter de dépôt APT.

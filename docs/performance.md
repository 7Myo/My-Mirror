# Migration native et performances

La version 1.6.0 utilise **C++17/GTK 3 sur Linux** et **C#/WinForms sur Windows**. Python, Tcl/Tk et le lanceur Go ont été retirés de l’application Linux, de son installation et des modules Flatpak. Quelques outils facultatifs de génération graphique et de maquette restent en Python ; ils ne sont ni lancés ni embarqués par l’application.

## Choix technique

| Solution | Conséquence pour cette application |
| --- | --- |
| C++17 + GTK 3 | Binaire natif compact, absence de GC et d’interpréteur, accès direct à GLib/GIO et aux bibliothèques du bureau. GTK est déjà présent dans le runtime GNOME de Flatpak. Solution retenue pour Linux. |
| Rust + GTK | Bon choix de sécurité mémoire ; même coût des bibliothèques graphiques. Apporterait une nouvelle chaîne Cargo et ses dépendances pour ce petit contrôleur de processus. |
| C# sur Linux | Réutilisation partielle du langage Windows, avec un runtime .NET et une interface graphique à ajouter. WinForms reste adapté à la version Windows existante. |

Le choix tient compte de la taille à distribuer, des dépendances et de la maintenance. La sécurité du nouveau code C++ repose sur les objets RAII, les API GLib, des journaux bornés, les tests de cycle de vie et les contrôles par sanitizers. Les tests n’établissent pas un classement universel des langages.

UxPlay/GStreamer effectue déjà le décodage vidéo en code natif. La cible de 60 images/s, le rendu Direct3D 11 Windows et la sélection automatique du décodeur Linux sont conservés. Une mesure de débit ou de latence AirPlay demande un iPhone et un réseau réels.

## Mesures comparatives

Mesures locales sur Ubuntu 24.04 dans un conteneur, sous le même serveur Xvfb, avec le vrai UxPlay et Avahi, sans flux vidéo. Trois essais alternés par version, construction C++ Release avec LTO. La référence Python provient du commit `7d946b0`, avant migration ; la construction C++ mesurée correspond au commit `3c88bc9`.

| Mesure | Python/Tkinter | C++/GTK |
| --- | ---: | ---: |
| Temps médian du début du programme au récepteur prêt | 367,5 ms | 277,3 ms |
| RSS médiane du lanceur prêt | 30 840 Kio | 36 700 Kio |
| CPU médian du lanceur pendant 3 s de repos | 0,351 % | 0,113 % |
| Exécutable direct à distribuer | 1 749 176 octets (ancien lanceur Go) | 109 008 octets (C++ après strip) |

Dans ces essais, le récepteur est prêt environ **25 % plus vite** et l’exécutable direct est environ **94 % plus petit**. GTK utilise environ **5,7 Mio de RSS supplémentaires** par rapport à Tkinter. Les bibliothèques système partagées sont à compter séparément de la taille de l’exécutable ; l’ancien script Python seul était plus petit que le nouveau binaire. Les RSS comptabilisent aussi des pages partagées. Les mesures CPU sur trois secondes sont courtes et bruitées. Ces résultats ne prédisent ni tous les bureaux ni le décodage vidéo.

Une première version GTK chargeait le pilote logiciel Mesa/LLVM pour initialiser OpenGL et utilisait environ 90 Mio de RSS. L’accueil ne contient aucun rendu GL : son initialisation est maintenant désactivée par défaut uniquement pendant l’ouverture de GTK, en respectant un choix explicite de l’utilisateur. L’environnement d’origine est rétabli avant de lancer UxPlay ; le moteur conserve ses options et son accélération graphique.

Pour reproduire la mesure actuelle :

```sh
cmake -S linux -B linux/build -DCMAKE_BUILD_TYPE=Release
cmake --build linux/build -j2
xvfb-run -a linux/build/benchmark-ui
```

L’outil mesure le début de son programme, la disponibilité des sockets du moteur, son CPU de repos et les RSS dans `/proc`. L’initialisation du chargeur dynamique précède son chronomètre. L’instrumentation Python utilisée pour la comparaison est extérieure au produit.

## Réactivité et validations

Le moteur C++ utilise GSubprocess pour le démarrage, l’attente de fin et la lecture non bloquante des journaux. La vérification progressive des sockets appartient à un worker, uniquement pendant le démarrage. Chaque tentative a sa génération et son annulation. Aucun rappel périodique n’est nécessaire après disponibilité du récepteur. Les journaux retiennent au plus 8 Kio et chaque passage dans la boucle graphique limite le volume lu pour qu’un moteur bavard ne monopolise pas l’interface.

Les tests CTest valident :

- codes de connexion aléatoires et arguments audio compatibles UxPlay 1.68 ;
- appartenance des sockets IPv4/IPv6 au bon processus ;
- démarrage raté, panne avec un million d’octets de journal, reprise et diagnostic final ;
- attente d’un port limitée à 15 s, annulation et refus des doubles lancements ;
- arrêt sans bloquer l’interface, escalade SIGKILL et récupération du processus ;
- événements GTK pendant une inspection simulée de 350 ms et un arrêt forcé ;
- fermeture pendant un redémarrage audio sans relancer un moteur ;
- installation, remplacement de l’exécutable en cours d’exécution, chemins complexes, XDG, migration et désinstallation conservant les fichiers utilisateur.

Le test de l’interface avec UxPlay 1.68 réel a réussi localement : démarrage, son, panne/reprise et fermeture. Dans une exécution, 121 événements ont été traités avec un intervalle maximal de 38,7 ms. C’est une observation du lanceur sans connexion iPhone, pas une mesure de fluidité vidéo.

```sh
sh scripts/check-linux.sh
sh scripts/check-linux.sh --real
# Contrôles supplémentaires du code C++ :
cmake -S linux -B linux/build-sanitize -DCMAKE_BUILD_TYPE=Debug -DMIRROR_SANITIZE=ON
cmake --build linux/build-sanitize -j2
ASAN_OPTIONS=detect_leaks=0 ctest --test-dir linux/build-sanitize --output-on-failure
```

La détection de fuites est désactivée dans cette dernière commande pour les caches persistants des bibliothèques graphiques ; AddressSanitizer et UndefinedBehaviorSanitizer continuent de contrôler les accès mémoire et les comportements indéfinis.

## Résultats GitHub Actions

La révision applicative `2ab5c9c` a passé les contrôles du 12 décembre 2026 :

| Contrôle | Résultat et preuve |
| --- | --- |
| Compilation C++ Linux et C# Windows, installation Windows, dix cycles d’arrêt Windows | [Réussi](https://github.com/7Myo/My-Mirror/actions/runs/48964804645) |
| Debian 13 et Ubuntu 24.04 : quatre suites CTest, vrai UxPlay, ASan/UBSan | [Réussi sur les deux distributions](https://github.com/7Myo/My-Mirror/actions/runs/48964804659) |
| Flatpak natif : construction, installation, absence de Python applicatif et vrai UxPlay | [Réussi](https://github.com/7Myo/My-Mirror/actions/runs/48964804648) |

Pendant les tests UxPlay réels, l’intervalle maximal entre événements GTK était de 21,1 ms sur Debian, 21,0 ms sur Ubuntu et 22,3 ms dans Flatpak. Les tests de stress et d’installation passent aussi sous AddressSanitizer et UndefinedBehaviorSanitizer, avec la détection des fuites des caches graphiques désactivée comme indiqué plus haut.

Le **bundle Flatpak natif pèse 573 480 octets**, contre **26 668 256 octets** pour le [dernier paquet Python validé](https://github.com/7Myo/My-Mirror/actions/runs/48794888971), soit environ **98 % de réduction du bundle applicatif**. Le runtime GNOME partagé est exclu de ces deux tailles ; son téléchargement initial reste nécessaire. La suppression des modules Python/Tcl/Tk explique l’essentiel du gain. Le paquet et le diagnostic UxPlay ont été exécutés dans le bac à sable, sans iPhone connecté.

## Photos et changements de format sur Windows — 1.6.1

La fenêtre du moteur pouvait se déplacer ou changer sa propre taille au passage à une photo ou à un autre format vidéo. My Mirror réglait sa taille à l’intégration initiale et au redimensionnement de l’hôte ; un changement initié par le moteur pouvait donc laisser une petite surface au milieu de l’hôte noir.

La version 1.6.1 surveille les événements Windows de déplacement et de taille de la surface intégrée, dans le processus du moteur. Elle remet cette surface à l’origine du client et aux dimensions de la fenêtre My Mirror. La vérification périodique existante assure une reprise si un événement est manqué. Les dimensions sont comparées avant d’agir, pour éviter de redimensionner en permanence. Les proportions de l’image continuent d’être gérées par le moteur vidéo.

`scripts/check-windows-renderer.ps1` lance une fenêtre native dans un autre processus, l’intègre à My Mirror puis lui impose successivement une petite taille de photo, des formats paysage et portrait et un déplacement. Le timer est arrêté pendant le test : les corrections doivent venir des événements natifs. Le test vérifie aussi le redimensionnement de l’hôte et le retrait de la surveillance à la fermeture. Ce scénario passe en CI ; la réception d’une photo depuis un iPhone physique reste à confirmer sur le matériel concerné.

## Windows et distribution

Les opérations lentes du lanceur Windows restent en arrière-plan : prérequis, lancement, arrêt, recherche de sockets et SHA-256 des mises à jour. La compilation active `/optimize+` et conserve le compilateur .NET Framework. `scripts/check-windows-responsiveness.ps1` exerce dix arrêts avec fermeture pendant l’opération et contrôle du son désactivé ; les tests d’installation/désinstallation sont conservés.

Les workflows construisent Windows, le binaire C++ Linux et Flatpak. La définition Nix a été adaptée mais sa construction n’est pas validée dans cet environnement. Les sessions Wayland physiques, HiDPI, GPU réels et la recopie iPhone restent à tester. Les anciens résultats Python sont archivés dans [le rapport historique](linux-validation.md).

Ces changements sont distribués à partir de la release 1.6.0. Les fichiers de la release historique 1.5.1 sont conservés.

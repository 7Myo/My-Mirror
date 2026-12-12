> Rapport historique de la version Python/Tkinter, avant la migration C++/GTK. Les commandes ci-dessous concernent cette ancienne version. Pour les sources actuelles, consulte [le guide Linux](../linux/README.md) et [les mesures natives](performance.md).

# Validation des améliorations Linux

Travail du 11 décembre 2026, à partir de `de49708` (version publiée 1.5.1), désormais intégré directement à `main`. Les 12 commits ont été réattribués à `7myo <myo.dev@proton.me>` en conservant exactement leurs fichiers, messages et dates. Le code applicatif et les paquets avaient été validés à `df2eee0` avant cette correction d’identité ; les changements suivants de ce bilan et du README sont documentaires. L’historique est disponible dans les [commits de main](https://github.com/7Myo/My-Mirror/commits/main). Aucune nouvelle release n’a été publiée pour ces correctifs.

## Résultats vérifiés

| Vérification | Debian 13 x86_64 | Ubuntu 24.04 x86_64 |
| --- | --- | --- |
| Moteur des dépôts | UxPlay 1.71 | UxPlay 1.68 |
| 14 tests automatisés | Réussis | Réussis |
| Interface Tk réelle sous Xvfb | Réussie | Réussie |
| Port TCP 7011 du moteur lancé | Vérifié | Vérifié |
| Changement du son et redémarrage | Réussi | Réussi |
| Arrêt brutal du moteur, erreur et reprise | Réussis | Réussis |
| Fermeture de l’accueil et arrêt du moteur | Réussis | Réussis |
| Rendu GStreamer `videotestsrc → videoconvert → autovideosink` | Réussi | Réussi |

Ces essais ont été exécutés localement dans deux images Docker distinctes, avec un bus D-Bus et Avahi dans chaque conteneur. Le workflow [Check native Linux receivers](https://github.com/7Myo/My-Mirror/actions/runs/48794888972) a aussi réussi sur les deux distributions, y compris le test de réactivité pendant un arrêt forcé.

Le workflow [Validate and release](https://github.com/7Myo/My-Mirror/actions/runs/48794889004) a réussi : compilation Go, `go vet`, tests Linux, compilation Windows, installation/désinstallation Windows et capture de son interface. Les sources C# et l’installateur Windows n’ont pas changé.

La compilation Go locale avec Go 1.24 a produit un ELF sans CGO de **1 749 176 octets**. L’installation native Python évite ce lanceur Go et ne copie que quatre petits fichiers, environ **18 Kio au total**, hors dépendances et taille des blocs du système de fichiers.

## Flatpak reconstruit et installé

Le workflow [Build Linux Flatpak](https://github.com/7Myo/My-Mirror/actions/runs/48794888971) a réussi sur Ubuntu 24.04 : compilation avec **GNOME 51**, installation du paquet, ouverture de Tk, démarrage d’UxPlay 1.73.7, changement de son, crash forcé, reprise et fermeture. Il vérifie aussi l’absence des en-têtes et des sources de compilation Tcl dans `/app`.

Le bundle pèse **26 668 256 octets (26,7 Mo)**. Celui de la release 1.5.1 pèse **38 285 664 octets (38,3 Mo)** : le nouveau fichier applicatif est environ **30,3 % plus petit**. Cette comparaison porte sur les bundles, pas sur l’installation complète : le runtime GNOME se télécharge séparément et peut être partagé. Le changement de runtime intervient aussi dans la comparaison ; elle n’isole pas le gain du seul nettoyage.

Le paquet de développement est disponible dans les artefacts du workflow. Aucun tag ni téléchargement stable n’a été remplacé. La CI a signalé la fin de support de GNOME 49, ce qui a motivé la migration. Un premier test supposait à tort qu’un SIGKILL produit forcément un journal : il vérifie désormais l’état arrêté et la possibilité de reprendre même si stdout était vide.

## Mesures de ressources

Mesures prises dans le test graphique instrumenté, sans iPhone connecté, après ouverture du port du récepteur. Le CPU est celui du lanceur Python, mesuré pendant trois secondes dans la boucle Tk normale. Les RSS proviennent de `/proc/PID/status` et incluent les pages partagées comptabilisées par Linux.

| Mesure | Debian 13 | Ubuntu 24.04 |
| --- | --- | --- |
| CPU du lanceur au repos | 0,02 % d’un cœur | 0,03 % d’un cœur |
| RSS du lanceur de test | 37 620 Kio | 37 560 Kio |
| RSS d’UxPlay séparément | 159 676 Kio | 165 708 Kio |

Ce sont des observations de courte durée sur ce serveur, pas des garanties de consommation ni des mesures pendant le décodage vidéo. Le lanceur et le moteur doivent être comptés séparément. Le test charge aussi les outils Python de validation ; ces chiffres ne représentent pas une mesure isolée du seul code de production.

Sur Debian, un processus de test ignorant SIGTERM a été arrêté par SIGKILL après le délai prévu. Pendant l’arrêt, Tk a traité **94 rappels**, avec un écart maximal observé de **24 ms**. Le test échoue si un écart dépasse 250 ms ou si le moteur ne termine pas.

Les journaux sont maintenant drainés dans un tampon borné à 8 Kio. Un test écrit réellement un million d’octets dans le tube : le processus termine, le diagnostic final est conservé et le tampon reste sous la limite. Le stockage temporaire illimité de l’ancien lanceur est supprimé.

## Échec trouvé puis corrigé

Le premier essai Ubuntu s’est arrêté avec :

```text
unknown option -nofreeze, stopping (for help use option "-h")
```

Cette option n’est pas comprise par UxPlay 1.68. Sa suppression dans les arguments Linux a permis de passer l’ensemble du scénario sur Ubuntu et Debian. Les paramètres Windows restent indépendants.

Un lancement de `xvfb-run` dans un conteneur local est aussi resté bloqué avant de créer le processus Python. Le même test a réussi avec un serveur Xvfb démarré explicitement ; les deux jobs CI avec `xvfb-run` ont ensuite réussi. Les commandes CI sont bornées par `timeout` pour éviter une attente indéfinie.

Le test de mire GStreamer a émis `XDG_RUNTIME_DIR is invalid or not set` dans les conteneurs sans session de bureau ; le rendu X11 a néanmoins terminé avec un code de sortie nul. Il ne valide pas le rendu Wayland.

## Captures réelles

Ces captures proviennent de l’application Tk exécutée sous Xvfb, avec le moteur UxPlay prêt. Aucun flux d’iPhone n’est simulé.

| Debian 13 | Ubuntu 24.04 |
| --- | --- |
| ![Accueil réel Debian 13](screenshots/linux-ready-debian13.png) | ![Accueil réel Ubuntu 24.04](screenshots/linux-ready-ubuntu24.png) |

Le code affiché est temporaire et n’appartient plus à une session active.

## Ce qui reste à vérifier

- La recopie depuis un iPhone physique, le son audible, la latence, les performances vidéo soutenues et les reconnexions réseau.
- Les sessions GNOME/KDE/Cinnamon et Wayland/XWayland, les pilotes Intel/AMD/NVIDIA, les écrans HiDPI et l’accélération vidéo matérielle. Le choix du décodeur reste automatique dans GStreamer.
- Les installations sur Fedora, Arch, Mint, Pop!_OS, openSUSE et NixOS ; la définition Nix et la cible ARM n’ont pas été construites ici.
- Le Flatpak a été testé automatiquement sur Ubuntu 24.04, pas sur les autres distributions ni sur un poste avec un iPhone réel. Sa publication comme nouvelle version stable reste à faire après ces essais matériels.

## Reproduction

Depuis un système de test disposant de Python/Tkinter, UxPlay, des plugins GStreamer, d’Avahi actif et de Xvfb :

```sh
python3 -m unittest discover -s tests -v
timeout 90 xvfb-run -a python3 linux/flatpak/smoke_test.py
timeout 20 xvfb-run -a python3 scripts/check-linux-responsiveness.py
```

Le manifeste CI contient la liste exacte des paquets et la préparation de D-Bus/Avahi pour les deux images de distribution. L’installation native, sa mise à jour et sa désinstallation sont détaillées dans le [guide Linux](../linux/README.md).

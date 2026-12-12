# My Mirror 1.6.0 — Linux natif et réactivité

Linux utilise désormais **C++17 et GTK 3**. L’application et son installation fonctionnent sans Python, Tcl/Tk ni lanceur Go. Le nom AirPlay, le code temporaire, le son et la fenêtre vidéo UxPlay sont conservés.

- Installation native avec `./MyMirror-Linux-x86_64 --install`, entrée dans le menu des applications et désinstallation avec `~/.local/bin/my-mirror --uninstall`.
- Interface réactive pendant le démarrage, le changement de son et l’arrêt. Journaux limités à 8 Kio, récupération après panne, arrêt forcé après deux secondes si le moteur ne répond pas.
- Flatpak reconstruit autour de l’application C++, sans embarquer Python/Tcl/Tk ; le runtime GNOME reste partagé et téléchargé séparément.
- Windows conserve C#/WinForms. Le lancement et l’arrêt du récepteur, la recherche des sockets et la vérification des mises à jour passent en arrière-plan ; compilation optimisée.
- Compilation Linux fiabilisée face aux dépôts tiers indisponibles des runners GitHub. Les fichiers de la release sont retéléchargés et contrôlés avant publication.

## Téléchargements

| Fichier | Utilisation |
| --- | --- |
| **MyMirror-Setup-x64.exe** | Installation Windows pour ton compte, raccourci Démarrer, raccourci bureau facultatif et désinstallation depuis les paramètres. |
| **MyMirror.exe** | Windows portable ; UxPlay Windows et Bonjour restent nécessaires. |
| **MyMirror-Linux-x86_64** | Application C++ native pour Ubuntu 24.04 / Debian 13 et systèmes compatibles. Nécessite GTK 3, UxPlay, ses codecs et Avahi. Après téléchargement : `chmod +x MyMirror-Linux-x86_64`, puis `./MyMirror-Linux-x86_64 --install`. |
| **MyMirror-Linux-x86_64.flatpak** | Linux avec interface et UxPlay inclus. Flatpak et Avahi restent nécessaires sur l’hôte ; recommandé pour les autres distributions et les systèmes plus anciens. |
| **SHA256SUMS** | Sommes SHA-256 des quatre fichiers applicatifs. |

Consulte le [guide Linux](https://github.com/7Myo/My-Mirror/blob/v1.6.0/linux/README.md) pour les dépendances, Flatpak, la migration depuis l’ancienne installation et le réseau. Les mises à jour intégrées restent disponibles sur Windows.

## Validation

Compilation et tests Windows/Linux, installation/désinstallation Windows, dix cycles d’arrêt Windows, tests natifs Debian 13 et Ubuntu 24.04, contrôles AddressSanitizer/UBSan, construction et installation Flatpak, essais avec UxPlay réel et vérification des téléchargements par SHA-256.

Les [mesures du lanceur](https://github.com/7Myo/My-Mirror/blob/v1.6.0/docs/performance.md) montrent environ 25 % de gain au démarrage dans l’environnement de test, avec un coût mémoire GTK légèrement supérieur à Tkinter. La fluidité vidéo et la latence AirPlay nécessitent encore un essai avec un iPhone réel ; les tests automatisés ne les mesurent pas.

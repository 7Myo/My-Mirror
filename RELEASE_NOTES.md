# My Mirror 1.6.1 — Photos et changements de format

## Correctif Windows

La surface vidéo pouvait se déplacer ou se réduire lors du passage à une photo ou à un autre format. Elle apparaissait alors trop petite au milieu d’une grande fenêtre noire.

My Mirror surveille maintenant les changements de taille et de position du rendu intégré et le remet automatiquement aux dimensions de la fenêtre vidéo. Le moteur conserve la gestion des proportions de l’image. Une vérification complémentaire couvre les événements manqués, sans redimensionnement permanent.

Un test Windows lance le rendu dans un autre processus et vérifie les petits formats de photo, le paysage, le portrait, les déplacements, le redimensionnement de l’hôte et le nettoyage à la fermeture.

## Captures et versions

- L’image Linux noire du README est remplacée par une vraie capture de l’application. La capture attend la fin du dessin GTK et refuse d’enregistrer une image vide.
- Les captures Windows et Linux proviennent des applications compilées, sans connexion iPhone simulée.
- Linux reste en C++17/GTK 3, avec installation intégrée sans Python ni Go. Windows reste en C#/WinForms.

## Télécharger et mettre à jour

| Fichier | Utilisation |
| --- | --- |
| **MyMirror-Setup-x64.exe** | Installation ou mise à jour Windows, raccourci Démarrer et désinstallation depuis les paramètres. |
| **MyMirror.exe** | Windows portable ; UxPlay Windows et Bonjour restent nécessaires. |
| **MyMirror-Linux-x86_64** | Linux natif pour Ubuntu 24.04 / Debian 13 et systèmes compatibles. GTK 3, UxPlay, ses codecs et Avahi sont nécessaires. |
| **MyMirror-Linux-x86_64.flatpak** | Linux avec l’interface et UxPlay inclus. Flatpak et Avahi sont nécessaires sur l’hôte. |
| **SHA256SUMS** | Sommes SHA-256 des quatre fichiers applicatifs. |

Sur Windows, relance My Mirror et utilise **Mettre à jour**, ou télécharge le nouvel installateur/binaire. Quitte l’application avant une mise à jour manuelle.

Le [guide Linux](https://github.com/7Myo/My-Mirror/blob/v1.6.1/linux/README.md) et le [rapport de validation](https://github.com/7Myo/My-Mirror/blob/v1.6.1/docs/performance.md) détaillent l’installation et les contrôles. Les tests reproduisent les changements de géométrie du rendu et les cycles du récepteur ; ils ne remplacent pas un essai photo/vidéo avec un iPhone réel.

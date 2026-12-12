## Développement — Linux natif C++

L’interface Linux et son installation passent à C++17/GTK 3. Python, Tcl/Tk et le lanceur Go ne sont plus nécessaires. Les paramètres AirPlay, l’audio et la fenêtre vidéo UxPlay sont conservés. Le récepteur fonctionne en arrière-plan avec des journaux limités à 8 Kio, un arrêt asynchrone et une reprise après panne. Windows reste en C#/WinForms. Voir [le guide Linux](linux/README.md) et [les mesures](docs/performance.md).

Ces changements sont sur `main` ; les téléchargements 1.5.1 existants restent ceux décrits ci-dessous.

## Version publiée 1.5.1

My Mirror 1.5.1 adopte le logo **Écrans**, en noir et blanc : un écran et un téléphone aux contours arrondis.

- Nouvelle icône Windows multi-résolution : exécutable, installateur, fenêtre, barre des tâches et zone de notification.
- Nouveau logo dans l’interface Linux et dans les menus d’applications Flatpak/Nix.
- Captures Windows et Linux renouvelées dans le README ; sources SVG et exports PNG disponibles dans le dépôt.
- Le Flatpak est désormais fourni dans la même release que les lanceurs Windows/Linux, avec les corrections du lanceur Linux et le nouveau logo.

## Quel fichier télécharger ?

- **MyMirror-Setup-x64.exe** : installation Windows pour ton compte, raccourci Démarrer permettant de retrouver My Mirror dans la recherche Windows, raccourci bureau facultatif et désinstallation depuis les paramètres.
- **MyMirror.exe** : lanceur Windows portable. Il ne crée pas de raccourci Démarrer. Les composants UxPlay Windows et Bonjour restent nécessaires sur le PC.
- **MyMirror-Linux-x86_64.flatpak** : paquet Linux incluant UxPlay et l’interface ; Flatpak et Avahi doivent être disponibles sur l’hôte.
- **MyMirror-Linux-x86_64** : lanceur Linux direct, nécessitant Python 3, Tkinter, UxPlay et Avahi sur le système.

Les deux formats Windows conservent la mise à jour intégrée. Pour passer du portable à l’installation, quitte My Mirror, exécute l’installateur puis supprime ton ancien exécutable et son ancien raccourci.

Validation automatisée : compilation Windows/Linux, installation Windows, cible du raccourci Démarrer, permissions pour les mises à jour, désinstallation, régressions Linux, construction/installation Flatpak et test de l’interface. Les captures montrent les véritables interfaces avant connexion. La réception depuis un iPhone et l’indexation effective par la recherche Windows restent à vérifier sur le matériel concerné.

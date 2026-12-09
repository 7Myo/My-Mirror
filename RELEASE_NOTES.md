Version de maintenance : fonctionnement AirPlay Windows conservé.

- Linux : le bouton Réessayer reste accessible après un échec au redémarrage du moteur.
- Linux : les erreurs affichées proviennent de la fin du journal, même lorsque celui-ci est long.
- Nettoyage de deux opérations redondantes dans la création des libellés Linux.
- README actualisé, tests de régression Linux et compilation Windows/Linux automatisés.

Télécharge **MyMirror.exe** sur Windows x64. Le fichier **MyMirror-Linux-x86_64** est le lanceur Linux direct : il nécessite Python 3, Tkinter, UxPlay et Avahi sur le système. Le Flatpak reste disponible dans la préversion **linux-v1.4.0** ; il n’intègre pas ces corrections Linux.

Validation : compilation Windows et Linux et tests de régression automatisés. La recopie réelle depuis un iPhone et l’exécution sur Windows restent à vérifier pour cette version.

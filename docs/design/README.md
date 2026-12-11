# Trois thèmes proposés pour My Mirror

Ces fichiers sont des **maquettes de conception**, sans connexion AirPlay. L’interface de production n’est pas remplacée. Le logo Écrans existant est conservé dans les trois propositions.

**Décision : conserver l’interface actuelle.** Aucun de ces thèmes n’est retenu pour l’application ; ces fichiers restent une étude visuelle.

Ouvre [themes.html](themes.html) dans un navigateur. Les boutons Windows/Linux changent le cadre illustratif de la fenêtre ; le sélecteur d’état présente un récepteur prêt, une recopie en cours ou une connexion interrompue. Le bouton de son et la copie du code servent uniquement à essayer les composants de la maquette.

## Comparaison Linux

![Trois propositions Linux : Lin, Sauge et Encre](themes-linux.png)

## Comparaison Windows

![Trois propositions Windows : Lin, Sauge et Encre](themes-windows.png)

Les cadres sont des illustrations, pas des captures de bureaux Windows/GNOME. Sous Linux, la barre de titre réelle dépendra du gestionnaire de fenêtres. Sous Windows, la police du système pourra être Segoe UI ; sous Linux, celle configurée par le bureau. Aucune police à télécharger n’est nécessaire.

| Proposition | Direction | Couleurs principales | Composition |
| --- | --- | --- | --- |
| **Lin** | Compacte et cosy | Crème `#FFFDF8`, sable `#E9DFD0`, terre cuite `#8B4E35` | Logo et état en en-tête, code dans une carte, son puis aide discrète. |
| **Sauge** | Calme et accompagnée | Brume `#F9FCF8`, vert doux `#DDE6DE`, forêt `#38664B` | En-tête centré, chiffres séparés et étapes de connexion visibles. |
| **Encre** | Sobre pour les bureaux sombres | Ardoise `#1D2527`, texte `#EDF1E9`, code tilleul `#DFEBCB` | Hiérarchie verticale, état écrit, grand code clair et commandes regroupées. |

Lin et son pendant sombre Encre étaient les pistes recommandées ; Sauge privilégiait le guidage de la première connexion. L’interface actuelle a finalement été conservée.

## Contrainte de légèreté

Ces maquettes HTML sont un support de comparaison. Leur présence n’ajoute aucune dépendance au lanceur Linux ou Windows : elles ne sont incluses ni par Go, ni par Flatpak, ni par le paquet Nix.

Une éventuelle adaptation conserverait les interfaces existantes : C#/WinForms sur Windows et Tkinter sur Linux, polices du système, surfaces simples et logo déjà embarqué. Pas d’animation permanente ni de flou en arrière-plan. Les commandes restent accessibles au clavier, et les états sont écrits plutôt que communiqués uniquement par une couleur. Le thème à contraste élevé de Windows doit continuer à prévaloir.

Les maquettes n’ajoutent pas de réglage vidéo ni de promesse de performance. Sous Linux, la vidéo resterait dans la fenêtre UxPlay ; sous Windows, le comportement d’intégration existant pourrait être conservé. Le changement de son continue à nécessiter une reconnexion.

## Vérification et reproduction

Le script [capture-themes.py](../../scripts/capture-themes.py) lance un serveur HTTP local temporaire et utilise Playwright/Chromium pour vérifier les images, les deux cadres, le son, les trois états et l’absence de débordement à 390, 768 et 1280 px. Il produit les deux comparaisons ci-dessus. Il ne fait pas partie des dépendances de l’application.

```sh
python3 scripts/capture-themes.py
```

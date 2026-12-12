# Réactivité du lanceur

Ces changements concernent les sources de développement. Ils ne remplacent pas les téléchargements 1.5.1.

## Windows

- La recherche des prérequis, les accès aux paramètres et le lancement du moteur passent dans un worker. Les messages et les contrôles WinForms restent sur le fil de l’interface.
- L’arrêt attend la fin du processus dans un worker, avec la même limite de 3 secondes. La fenêtre continue à traiter ses événements. Une fermeture demandée pendant un arrêt est mémorisée ; le changement de son ne peut pas lancer un second moteur pendant cette opération.
- La recherche des sockets au démarrage et le calcul SHA-256 des mises à jour passent également en arrière-plan. La vérification d’intégrité reste obligatoire.
- Le compilateur C# active `/optimize+`.

## Linux

- Le lanceur Go remplace directement son processus par Python. La vérification Tkinter utilise ce même interpréteur, avec le message de dépendance manquante conservé. Un lancement de Python et un import de Tkinter supplémentaires sont supprimés à chaque ouverture.
- Les sockets du processus UxPlay sont inspectés par un worker, toutes les 200 ms pendant le démarrage. La lecture des tables `/proc` est progressive, avec arrêt dès le socket trouvé. La vérification cesse dès que le récepteur est prêt, ou quand son arrêt est demandé.
- Chaque démarrage possède sa propre vérification : un ancien résultat ne peut pas annoncer le nouveau moteur comme prêt.
- L’arrêt et la préparation remplacent immédiatement le prochain rappel de surveillance par un rappel à 50 ms. Leur résultat n’attend plus le prochain rappel de repos, qui pouvait être distant d’une seconde. Un seul rappel est programmé à la fois. Au repos, le contrôle du processus reste limité à une fois par seconde.

## Choix des langages et vidéo

C#/WinForms et Python/Tkinter sont conservés pour garder les interfaces natives légères et leurs formats d’installation. Le petit exécutable Go est un lanceur facultatif, sans processus Go résident après son remplacement par Python. Réécrire ces interfaces dans un autre langage n’accélérerait pas à elle seule le décodage vidéo.

UxPlay et GStreamer effectuent déjà le traitement vidéo en code natif. La cible de 60 images/s, le rendu Direct3D 11 sur Windows et la sélection automatique du décodeur sur Linux sont conservés. Le débit réel et la latence AirPlay nécessitent un iPhone et un réseau réels ; les tests du lanceur ne mesurent pas ces performances.

## Vérification

```sh
python3 -m unittest discover -s tests -v
xvfb-run -a python3 scripts/check-linux-responsiveness.py
# Avec UxPlay, Avahi et les codecs installés :
xvfb-run -a python3 linux/flatpak/smoke_test.py
```

Le test de réactivité simule une inspection des sockets prenant 350 ms et vérifie que Tk continue de traiter ses événements. Il mesure aussi une fermeture demandée juste après un rappel de repos, puis l’arrêt forcé d’un processus ignorant SIGTERM.

Sur Windows, après `build.ps1` :

```powershell
powershell.exe -NoProfile -STA -File .\scripts\check-windows-responsiveness.ps1
```

Ce test exerce dix arrêts de processus réels, la désactivation du son pendant l’arrêt et la fermeture avant la reprise de la continuation WinForms. Il fait partie de la validation Windows dans GitHub Actions.

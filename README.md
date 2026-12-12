<div align="center">
  <img src="docs/brand/app-icon.svg" width="72" height="72" alt="Logo My Mirror">
  <h1>My Mirror</h1>
  <p>L’écran de ton iPhone sur ton PC, avec AirPlay.</p>
  <p><a href="https://github.com/7Myo/My-Mirror/releases/latest">Télécharger</a> · <a href="#première-connexion">Première connexion</a> · <a href="#dépannage">Dépannage</a> · <a href="linux/README.md">Guide Linux</a></p>
</div>

My Mirror reçoit la recopie d’écran d’un iPhone sur le réseau local. Sur Windows, la vidéo s’affiche dans la fenêtre de l’application. Le son AirPlay peut être activé ou désactivé. Aucun câble ni application iPhone supplémentaire n’est nécessaire.

## Télécharger pour Windows

**Windows x64 · Version 1.6.1**

| Format | Téléchargement | À choisir si… |
| --- | --- | --- |
| **Installation** | [MyMirror-Setup-x64.exe](https://github.com/7Myo/My-Mirror/releases/download/v1.6.1/MyMirror-Setup-x64.exe) | Tu veux ouvrir My Mirror depuis la recherche Windows ou le menu Démarrer. |
| **Portable** | [MyMirror.exe](https://github.com/7Myo/My-Mirror/releases/download/v1.6.1/MyMirror.exe) | Tu veux lancer directement le fichier, sans installer le lanceur. |

L’installateur ajoute **My Mirror** au menu Démarrer et propose un raccourci bureau facultatif. Il installe l’application pour ton compte dans `%LOCALAPPDATA%\Programs\My Mirror`, sans élévation pour le lanceur lui-même. Tu peux ensuite la désinstaller depuis **Paramètres → Applications → Applications installées**.

La version portable n’ajoute aucune entrée au menu Démarrer : c’est pour cela qu’un ancien `MyMirror.exe` posé sur le bureau peut ne pas apparaître dans la recherche Windows. Garde-le dans un dossier où ton compte peut écrire pour permettre les mises à jour.

> **Portable concerne le lanceur My Mirror.** Dans les deux formats, le moteur UxPlay Windows et Bonjour doivent être installés sur le PC. Leur préparation peut demander des droits administrateur.

**Tu utilisais déjà le portable ?** Quitte My Mirror depuis son icône près de l’horloge, lance l’installateur, puis supprime l’ancien exécutable et son ancien raccourci pour éviter les doublons. Tu n’as pas besoin de réinstaller UxPlay et Bonjour s’ils fonctionnent déjà.

## Aperçu

<p align="center">
  <img src="docs/screenshots/windows-home.png" width="436" alt="Accueil Windows de My Mirror : état du récepteur, zone du code AirPlay, option son et bouton Réessayer">
</p>

Capture de l’application Windows compilée, récepteur arrêté avant connexion. Le code apparaît au démarrage effectif du récepteur.

<p align="center">
  <img src="docs/screenshots/linux-home.png" width="410" alt="Accueil Linux natif C++/GTK de My Mirror, récepteur arrêté">
</p>

Capture de l’application Linux C++/GTK compilée, récepteur arrêté. Les deux images sont produites depuis les véritables applications, sans iPhone connecté. Les [sources du logo et les icônes](docs/brand/) sont disponibles dans le dépôt.

## Première connexion

1. **Ouvre My Mirror.** Après installation, tape `My Mirror` dans le menu Démarrer. Avec le portable, ouvre `MyMirror.exe`.
2. **Prépare AirPlay si demandé.** Clique sur **Préparer AirPlay**. L’application télécharge [UxPlay Windows](https://github.com/leapbtw/uxplay-windows/releases), vérifie le fichier et prépare Bonjour si nécessaire. Accepte les demandes Windows nécessaires à ces composants.
3. **Utilise le même réseau.** Connecte l’iPhone et le PC au même réseau local. Si Windows le demande, autorise UxPlay sur ton réseau privé.
4. **Sur l’iPhone**, ouvre **Centre de contrôle → Recopie de l’écran → My-Mirror**. Saisis le code affiché sur le PC si demandé.
5. **Profite de la recopie.** La vidéo remplace l’accueil et la fenêtre reprend les proportions initiales du rendu. Fermer la fenêtre vidéo arrête la recopie et quitte l’application.

### Son et code de connexion

**Son AirPlay** est coché par défaut. Décoche-le pour recevoir uniquement la vidéo. Changer cette option redémarre le récepteur, change le code et nécessite de reconnecter l’iPhone.

**Alt+C** permet d’accéder au code pour le copier. Les couleurs de contraste Windows sont prises en compte au démarrage.

### Mises à jour

My Mirror vérifie les nouvelles versions stables sur GitHub au lancement. Si **Mettre à jour** apparaît, un clic télécharge le nouvel exécutable, vérifie son empreinte GitHub, remplace le lanceur et le relance. Ce fonctionnement est commun aux versions portable et installée. Les sommes SHA-256 sont aussi disponibles dans chaque release.

## Dépannage

| Problème | Que faire |
| --- | --- |
| My Mirror n’apparaît pas dans la recherche Windows | Installe **MyMirror-Setup-x64.exe**, puis cherche `My Mirror`. Le portable ne crée pas de raccourci Démarrer. Windows peut prendre un moment pour actualiser les résultats. |
| L’iPhone ne voit pas **My-Mirror** | Vérifie le réseau commun, Bonjour et l’autorisation du pare-feu sur le réseau privé. Les réseaux invités ou isolés peuvent bloquer la communication entre appareils. |
| UxPlay est déjà en cours d’exécution | Quitte UxPlay depuis sa zone de notification, puis clique sur **Réessayer** dans My Mirror. |
| La préparation demande une autorisation administrateur | Elle concerne les composants UxPlay/Bonjour. Le lanceur fonctionne ensuite sans droits administrateur. |
| Le code a changé ou la recopie a été coupée après un changement de son | Sélectionne à nouveau **My-Mirror** sur l’iPhone et saisis le nouveau code. |
| Une mise à jour ne peut pas remplacer le portable | Place l’exécutable dans un dossier où ton compte peut écrire, ou utilise l’installateur. |

## Linux

La version **1.6.1** utilise **C++17/GTK 3 sur Linux**, avec installation intégrée, sans dépendance d’exécution Python, Tcl/Tk ou Go. Windows conserve C#/WinForms. Consulte le [guide Linux](linux/README.md) et les [mesures de performances](docs/performance.md).

| Format | Téléchargement | Prérequis |
| --- | --- | --- |
| **Binaire natif x86_64** | [MyMirror-Linux-x86_64](https://github.com/7Myo/My-Mirror/releases/download/v1.6.1/MyMirror-Linux-x86_64) | Ubuntu 24.04 / Debian 13 ou système compatible, GTK 3, UxPlay et Avahi. |
| **Flatpak x86_64** | [MyMirror-Linux-x86_64.flatpak](https://github.com/7Myo/My-Mirror/releases/download/v1.6.1/MyMirror-Linux-x86_64.flatpak) | Flatpak et Avahi sur l’hôte ; UxPlay et l’interface sont inclus. |

Le Flatpak est conseillé pour les autres distributions et les systèmes plus anciens. Après téléchargement du binaire natif :

```sh
chmod +x MyMirror-Linux-x86_64
./MyMirror-Linux-x86_64 --install
~/.local/bin/my-mirror
```

Les [sommes SHA-256](https://github.com/7Myo/My-Mirror/releases/download/v1.6.1/SHA256SUMS) permettent de vérifier les téléchargements. Pour installer les dépendances et le Flatpak, consulte le [guide Linux](linux/README.md).

Le Flatpak utilise la même interface C++ que le binaire natif. Sur Linux, UxPlay ouvre une fenêtre vidéo séparée ; l’accueil reste ouvert pour le code et le son. Fermer l’accueil arrête le moteur. Les mises à jour intégrées concernent Windows.

Consulte le **[guide Linux](linux/README.md)** pour choisir entre l’installation native, Flatpak et Nix, préparer les autres distributions et configurer le réseau.

## Thèmes proposés

Les pistes **Lin**, **Sauge** et **Encre** ont été étudiées ; l’interface actuelle est conservée. Les [comparaisons Windows/Linux et la maquette interactive](docs/design/README.md) restent disponibles comme étude visuelle et réutilisent le logo existant.

## Compilation et vérifications

Le code applicatif Linux est dans [linux/native/](linux/native/) en C++17 ; Windows utilise C#/WinForms. Python sert uniquement aux outils facultatifs [de génération des images](scripts/build-assets.py) et [de vérification de la maquette](scripts/capture-themes.py). Il ne fait pas partie des dépendances de l’application.

La version 1.6.0 améliore la réactivité du lanceur Windows et remplace l’interface Python Linux par une application native C++/GTK. Le [détail des optimisations et des tests](docs/performance.md) explique les changements, les langages conservés et les limites des mesures vidéo.

Sur Windows x64, compile le lanceur avec le compilateur .NET Framework fourni par Windows :

```powershell
powershell.exe -NoProfile -File .\build.ps1
```

Pour produire l’installateur, installe [Inno Setup 6](https://jrsoftware.org/isinfo.php), puis compile `installer/MyMirror.iss` avec `ISCC.exe`. Le résultat est `dist/MyMirror-Setup-x64.exe`.

[GitHub Actions](https://github.com/7Myo/My-Mirror/actions/workflows/release.yml) compile Windows et Linux, vérifie l’installation et la désinstallation Windows, la cible du raccourci Démarrer, les permissions nécessaires aux mises à jour et les régressions Linux. Le workflow [Captures](https://github.com/7Myo/My-Mirror/actions/workflows/screenshots.yml) renouvelle les images depuis les interfaces Windows et Linux. Les scripts sont dans [scripts/](scripts/).

```sh
sh scripts/check-linux.sh
```

Ces vérifications ne remplacent pas un essai de recopie depuis un iPhone réel. L’indexation par la recherche Windows et la réception vidéo/audio doivent encore être vérifiées sur le matériel concerné. Les tests natifs et les mesures de la migration sont décrits dans le [rapport actuel](docs/performance.md) ; les autres distributions et bureaux physiques restent à tester.

## Fonctionnement et licences

Le lanceur Windows démarre UxPlay avec le nom **My-Mirror** et un code temporaire. Bonjour annonce le récepteur sur le réseau local. UxPlay décode le flux AirPlay et My Mirror intègre son rendu vidéo dans une fenêtre.

My Mirror sauvegarde les paramètres UxPlay avant de les modifier et les restaure à l’arrêt normal ou au prochain démarrage après une fermeture forcée. Si les paramètres ont été modifiés entre-temps, les nouveaux réglages sont conservés.

Le lanceur et son logo sont sous [licence MIT](LICENSE). [UxPlay](https://github.com/FDH2/UxPlay) et [UxPlay Windows](https://github.com/leapbtw/uxplay-windows) sont distribués séparément et conservent leurs licences respectives.

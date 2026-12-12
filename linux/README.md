# My Mirror pour Linux — C++/GTK

La version 1.6.1 utilise **C++17 et GTK 3**, avec UxPlay/GStreamer pour AirPlay. L’application et son installation fonctionnent sans Python, Tcl/Tk, Go ou navigateur embarqué. Le nom du récepteur reste **My-Mirror**, le son est activé par défaut et la vidéo s’ouvre dans une fenêtre séparée.

Télécharge le [binaire natif 1.6.1](https://github.com/7Myo/My-Mirror/releases/download/v1.6.1/MyMirror-Linux-x86_64) ou le [Flatpak 1.6.1](https://github.com/7Myo/My-Mirror/releases/download/v1.6.1/MyMirror-Linux-x86_64.flatpak). Les anciens fichiers 1.5.1 restent disponibles dans leur release historique.

## Installer le binaire téléchargé

Le binaire publié cible Ubuntu 24.04 / Debian 13 et les systèmes compatibles. Sur ces distributions, installe les bibliothèques et le moteur :

```sh
sudo apt update
sudo apt install --no-install-recommends libgtk-3-0t64 libstdc++6 librsvg2-common uxplay avahi-daemon \
  gstreamer1.0-plugins-base gstreamer1.0-plugins-good gstreamer1.0-plugins-bad \
  gstreamer1.0-libav gstreamer1.0-gl gstreamer1.0-x
sudo systemctl enable --now avahi-daemon
```

Dans le dossier de téléchargement, après vérification avec `SHA256SUMS` de la release :

```sh
chmod +x MyMirror-Linux-x86_64
./MyMirror-Linux-x86_64 --install
~/.local/bin/my-mirror
```

Sur les systèmes plus anciens, utilise Flatpak ou reconstruis localement.

## Construire sur Debian et Ubuntu

```sh
sudo apt update
sudo apt install --no-install-recommends git cmake make g++ pkg-config libgtk-3-dev librsvg2-common \
  uxplay avahi-daemon gstreamer1.0-plugins-base gstreamer1.0-plugins-good \
  gstreamer1.0-plugins-bad gstreamer1.0-libav gstreamer1.0-gl gstreamer1.0-x
sudo systemctl enable --now avahi-daemon

git clone https://github.com/7Myo/My-Mirror.git
cd My-Mirror
cmake -S linux -B linux/build -DCMAKE_BUILD_TYPE=Release
cmake --build linux/build -j2
./linux/build/my-mirror --version
./linux/build/my-mirror
```

GTK 3 prend en charge X11 et Wayland. Les tests utilisent Xvfb ; les bureaux physiques, les pilotes GPU, HiDPI et Wayland doivent encore être vérifiés. Pour distribuer le binaire sur des systèmes plus anciens que celui de compilation, reconstruis sur une base compatible ou utilise Flatpak.

## Installer pour ton compte

Après la construction, ou avec le binaire téléchargé :

```sh
./linux/build/my-mirror --install
```

Ouvre **My Mirror** depuis le menu des applications ou `~/.local/bin/my-mirror`. Le binaire installe lui-même son icône et son entrée de menu, sans script Python ni droits administrateur. Les données respectent `$XDG_DATA_HOME`, et `--prefix /chemin/absolu` permet un autre emplacement.

Pour mettre à jour : quitte l’application, lance `git pull --ff-only`, reconstruis, puis relance `--install`. Le remplacement du binaire est atomique. L’ancien fichier `my_mirror.py` est supprimé lors de la migration d’une installation native ; les fichiers ajoutés par l’utilisateur sont conservés.

Pour désinstaller :

```sh
~/.local/bin/my-mirror --uninstall
# Avec un emplacement personnalisé :
./linux/build/my-mirror --uninstall --prefix /chemin/absolu
```

Seuls les fichiers de l’application sont supprimés. Les dépendances système partagées restent installées. L’installation standard CMake est également disponible : `cmake --install linux/build --prefix /chemin` ; conserve alors le manifeste CMake pour gérer ses fichiers.

## Utilisation

Sur l’iPhone, ouvre **Centre de contrôle → Recopie de l’écran → My-Mirror**, puis saisis le code affiché. **Alt+C** accède au code copiable et **Alt+S** change le son. Changer le son redémarre le moteur et impose une reconnexion avec le nouveau code.

Fermer l’accueil arrête le moteur sans figer la fenêtre. Un moteur qui ignore SIGTERM reçoit SIGKILL après deux secondes. Les journaux sont drainés sans bloquer l’interface et limités aux derniers 8 Kio. Les erreurs s’affichent dans l’accueil, avec des détails copiables ; **Réessayer** permet la reprise.

Le bouton **Préparer AirPlay** peut installer les dépendances sur les systèmes utilisant apt et Polkit. Les autres distributions utilisent leur gestionnaire de paquets. Seule la préparation des dépendances peut demander des droits administrateur.

## Flatpak

Le paquet 1.6.1 ne construit plus Python, Tcl ou Tk. Elle utilise GTK fourni par GNOME 51 et inclut le binaire C++, UxPlay et les dépendances AirPlay nécessaires. Sur l’hôte, installe Flatpak et active Avahi avec ton gestionnaire de paquets.

Après téléchargement du fichier `.flatpak` :

```sh
flatpak remote-add --user --if-not-exists flathub https://flathub.org/repo/flathub.flatpakrepo
flatpak install --user ./MyMirror-Linux-x86_64.flatpak
flatpak run io.github.SevenMyo.MyMirror
```

Pour reconstruire depuis les sources, avec Flatpak Builder disponible :

```sh
sh linux/flatpak/build.sh
flatpak install --user ./linux/flatpak/MyMirror-Linux-x86_64.flatpak
flatpak run io.github.SevenMyo.MyMirror
```

Pour désinstaller : `flatpak uninstall --user io.github.SevenMyo.MyMirror`. Les [artefacts GitHub Actions](https://github.com/7Myo/My-Mirror/actions/workflows/linux.yml) contiennent les constructions de développement ; ils ne remplacent pas automatiquement la release stable.

## Autres distributions et Nix

| Système | Dépendances et méthode |
| --- | --- |
| Debian 13 / Ubuntu 24.04 | Construction et installation natives ci-dessus ; tests automatisés avec UxPlay de la distribution. |
| Mint / dérivées Ubuntu | Même méthode si les paquets existent ; bureau non validé séparément. |
| Arch | `base-devel cmake pkgconf gtk3 avahi gst-plugins-base gst-plugins-good gst-plugins-bad gst-libav`, puis UxPlay via la méthode de ton choix. |
| Fedora / openSUSE | Flatpak, ou construction avec CMake, GCC/Clang, les fichiers de développement GTK 3 et UxPlay. Non validés ici. |
| NixOS | Définition `linux/package.nix` native, disponible avec `nix build .` et `nix run .`. Construction Nix non vérifiée dans cet environnement. |

Sur NixOS, active Avahi avec `services.avahi.enable = true; services.avahi.publish.enable = true; services.avahi.publish.userServices = true; services.avahi.openFirewall = true;` et ouvre les ports AirPlay ci-dessous sur le réseau de confiance.

## Réseau et dépannage

L’iPhone et le PC doivent partager le même réseau local. Autorise mDNS (**UDP 5353**) et AirPlay (**TCP/UDP 7010–7012**) sur le réseau de confiance. Les réseaux invités, l’isolation Wi-Fi et certains VPN peuvent bloquer la découverte.

| Symptôme | Vérification |
| --- | --- |
| L’interface ne s’ouvre pas | Session graphique, GTK 3 et bibliothèques correspondant au système de compilation. |
| Récepteur absent sur l’iPhone | Avahi actif, réseau commun et pare-feu. |
| Échec de démarrage | Consulte les détails du moteur ; vérifie les plugins GStreamer et les autres récepteurs. |
| Aucun port AirPlay ne répond | Le délai de démarrage est limité à 15 s, puis le moteur est arrêté. Vérifie Avahi avant de réessayer. |
| Code changé après modification du son | Reconnecte l’iPhone avec le nouveau code. |

## Tests et mesures

```sh
sudo apt install xvfb xauth
sh scripts/check-linux.sh
# Avec UxPlay, ses codecs et Avahi actif :
sh scripts/check-linux.sh --real
# Mesures locales sans flux vidéo :
xvfb-run -a linux/build/benchmark-ui
```

CTest couvre les codes de connexion, les options audio, les sockets IPv4/IPv6 appartenant au moteur, les journaux bornés, les pannes, les délais de démarrage, l’annulation des anciennes vérifications, l’arrêt forcé, la fermeture pendant un redémarrage et l’installation/désinstallation. Le [rapport de performances](../docs/performance.md) donne les mesures et leurs limites.

Depuis Windows, `linux/build.ps1` utilise WSL et les mêmes dépendances Linux. Windows lui-même conserve le lanceur C#/WinForms, compilé avec `build.ps1` à la racine.

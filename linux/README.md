# My Mirror pour Linux

My Mirror utilise UxPlay pour recevoir AirPlay, avec une petite interface Python/Tkinter. Le nom du récepteur est **My-Mirror**, le son est activé par défaut et la vidéo s’ouvre dans une fenêtre séparée. Fermer l’accueil arrête le moteur.

## Quel format choisir ?

| Besoin | Format conseillé | Espace occupé |
| --- | --- | --- |
| Installation légère sur Debian/Ubuntu, Python déjà présent | Installation native ci-dessous | Environ 18 Kio de fichiers My Mirror, plus les dépendances système manquantes. |
| Installation commune aux distributions, sans gérer Python et les codecs | Flatpak | Plus volumineux au premier téléchargement ; son runtime peut être partagé avec d’autres applications. |
| NixOS | Paquet Nix | Dépendances gérées par Nix. |
| Exécutable direct | Lanceur Go | Environ 1,7 Mio, avec Python/Tkinter et UxPlay du système. |

**Les corrections décrites ici sont sur la branche de développement, pas encore dans les téléchargements 1.5.1.** Les [releases publiées](https://github.com/7Myo/My-Mirror/releases/latest) restent disponibles. Ne réinstalle pas un ancien binaire en pensant recevoir les nouveaux correctifs.

## Installation native légère — Debian et Ubuntu

Sur Debian 13 et Ubuntu 24.04, installe les dépendances depuis les dépôts de ta distribution :

```sh
sudo apt update
sudo apt install --no-install-recommends git python3 python3-tk uxplay avahi-daemon \
  gstreamer1.0-plugins-base gstreamer1.0-plugins-good \
  gstreamer1.0-plugins-bad gstreamer1.0-libav gstreamer1.0-gl gstreamer1.0-x
sudo systemctl enable --now avahi-daemon
```

Depuis le dépôt contenant les correctifs :

```sh
git clone --branch improve-linux-and-theme-proposals https://github.com/7Myo/My-Mirror.git
cd My-Mirror
python3 linux/install.py
```

Ouvre **My Mirror** depuis le menu des applications. Tu peux aussi exécuter `~/.local/bin/my-mirror`, même si ce dossier n’est pas dans ton PATH. L’installation de l’application ne demande pas les droits administrateur.

Le script copie uniquement l’interface, le logo et les fichiers de lancement. Il réutilise Python/Tkinter et UxPlay, sans environnement Python privé, navigateur embarqué ou nouvelle bibliothèque graphique. Les données vont dans `$XDG_DATA_HOME` (par défaut `~/.local/share`) et le lanceur dans `~/.local/bin`.

Pour mettre à jour : quitte My Mirror, actualise le dépôt avec `git pull --ff-only`, puis relance `python3 linux/install.py`.

Pour désinstaller, depuis le dépôt :

```sh
python3 linux/install.py --uninstall
```

Les fichiers propres à l’application sont supprimés. Les dépendances partagées, les fichiers ajoutés par l’utilisateur et les données de Flatpak restent en place. `--prefix /chemin/absolu` permet une installation dans un autre dossier ; utilise le même argument à la désinstallation.

Pour essayer sans installer : `python3 linux/my_mirror.py`. Les raccourcis **Alt+C** (code) et **Alt+S** (son) sont disponibles. Changer le son redémarre AirPlay : reconnecte l’iPhone avec le nouveau code.

## Distributions et sessions graphiques

| Distribution | Chemin proposé | Validation de cette branche |
| --- | --- | --- |
| Debian 13 | Natif ou Flatpak | Natif testé dans Docker avec Xvfb et UxPlay des dépôts. |
| Ubuntu 24.04 LTS | Natif ou Flatpak | Même test réel ; démarrage corrigé avec UxPlay 1.68. |
| Linux Mint 22, Pop!_OS sur base Ubuntu 24.04 | Natif avec les paquets disponibles, sinon Flatpak | Non testés ici. Une base commune ne garantit pas le fonctionnement du bureau. |
| Autres Ubuntu LTS et Debian | Flatpak, ou paquets système si disponibles | Non testés ici ; les versions d’UxPlay et des codecs varient. |
| Fedora | Flatpak + Avahi sur l’hôte | Non testé ici ; évite d’imposer des dépôts de codecs tiers pour le lanceur natif. |
| openSUSE | Flatpak + Avahi sur l’hôte | Non testé ici. |
| Arch et dérivées | Flatpak, ou UxPlay depuis l’AUR | Non testés ici. |
| NixOS | Paquet Nix + service Avahi | Définition existante, construction non testée ici. |

Tk 8.6 utilise X11. Sous Wayland, **XWayland doit être disponible pour l’accueil**, même si GStreamer peut afficher la vidéo via Wayland. Les tests Xvfb ne valident pas GNOME, KDE, Cinnamon, les pilotes GPU, les écrans HiDPI ou les sessions Wayland physiques.

## Flatpak

Le [paquet 1.5.1](https://github.com/7Myo/My-Mirror/releases/download/v1.5.1/MyMirror-Linux-x86_64.flatpak) inclut Python, Tcl/Tk, UxPlay et les bibliothèques nécessaires. Il conserve le comportement de la version publiée ; les corrections de cette branche nécessitent une nouvelle construction.

Prépare Flatpak et Avahi sur l’hôte :

```sh
# Debian / Ubuntu / distributions compatibles apt
sudo apt install flatpak avahi-daemon
sudo systemctl enable --now avahi-daemon

# Fedora
sudo dnf install flatpak avahi
sudo systemctl enable --now avahi-daemon

# openSUSE
sudo zypper install flatpak avahi
sudo systemctl enable --now avahi-daemon

# Arch
sudo pacman -Syu flatpak avahi
sudo systemctl enable --now avahi-daemon
```

Exécute uniquement le groupe de commandes de ta distribution. Si Flatpak est déjà installé, conserve son installation existante.

```sh
flatpak remote-add --user --if-not-exists flathub https://flathub.org/repo/flathub.flatpakrepo
flatpak install --user ./MyMirror-Linux-x86_64.flatpak
flatpak run io.github.SevenMyo.MyMirror
```

Pour mettre à jour avec un nouveau fichier publié, relance `flatpak install --user ./MyMirror-Linux-x86_64.flatpak`. Pour désinstaller :

```sh
flatpak uninstall --user io.github.SevenMyo.MyMirror
```

La construction de développement utilise GNOME 51 et enlève les en-têtes, bibliothèques statiques, manuels et sources Tcl utilisés pendant la compilation. Elle conserve les bibliothèques partagées, ressources Tk et codecs. Le paquet reconstruit et testé en CI pèse **26,7 Mo**, contre 38,3 Mo pour celui de la release 1.5.1, hors runtime partagé. Il est disponible dans les [artefacts de validation](https://github.com/7Myo/My-Mirror/actions/runs/48794888971), sans remplacer le téléchargement stable. Le [rapport](../docs/linux-validation.md#flatpak-reconstruit-et-installé) détaille les mesures et leurs limites.

Pour construire : `sh linux/flatpak/build.sh`, avec Flatpak Builder et Flathub disponibles sur Linux x86_64. Le workflow [Build Linux Flatpak](../.github/workflows/linux.yml) construit, installe et lance le moteur dans le bac à sable sur les pull requests concernées.

## Arch en natif

```sh
sudo pacman -Syu --needed python tk avahi gst-plugins-base gst-plugins-good gst-plugins-bad gst-libav
```

Installe ensuite UxPlay depuis l’AUR avec ta méthode habituelle, après lecture du paquet ; le lanceur n’installe pas d’assistant AUR. Active `avahi-daemon`, puis exécute `python3 linux/install.py` depuis le dépôt.

## Nix et NixOS

Depuis le dépôt, `nix run .` lance l’application et `nix build .` construit le paquet. Les cibles déclarées sont x86_64 et aarch64. Sur NixOS :

```nix
services.flatpak.enable = true; # seulement si tu choisis Flatpak
services.avahi = {
  enable = true;
  publish.enable = true;
  publish.userServices = true;
  openFirewall = true;
};
networking.firewall.allowedTCPPorts = [ 7010 7011 7012 ];
networking.firewall.allowedUDPPorts = [ 7010 7011 7012 ];
```

Applique ensuite la configuration avec `sudo nixos-rebuild switch`.

## Réseau et dépannage

L’iPhone et le PC doivent partager le même réseau local. Le pare-feu doit permettre mDNS (**UDP 5353**) et AirPlay (**TCP/UDP 7010–7012**) sur le réseau de confiance. Ne désactive pas le pare-feu globalement. Les réseaux invités, l’isolation Wi-Fi et certains VPN peuvent empêcher la découverte.

| Symptôme | Vérification |
| --- | --- |
| Impossible d’ouvrir l’interface | Lance depuis une session graphique ; installe Tkinter et XWayland si nécessaire. |
| Le moteur s’arrête au démarrage | Le message affiche la fin du journal. Vérifie Avahi, les plugins GStreamer et les autres récepteurs utilisant les ports. |
| Aucun port AirPlay ne répond | My Mirror attend au maximum 15 s, puis arrête le moteur et propose de réessayer. Vérifie le service Avahi et les ports. |
| Le bouton de préparation ne peut pas installer les dépendances | Utilise les commandes de ta distribution ci-dessus. L’installation intégrée nécessite apt et un agent Polkit (`pkexec`). |
| Le code change après le changement de son | C’est un redémarrage du récepteur ; reconnecte l’iPhone. |
| Un récepteur refuse de s’arrêter | L’interface continue à répondre ; le moteur reçoit SIGTERM, puis SIGKILL après 2 s si nécessaire. |

Les journaux du moteur sont drainés en continu et limités à **8 Kio en mémoire**. Aucun journal moteur ne grossit sur disque. Un récepteur prêt est surveillé une fois par seconde ; la vérification de ses sockets s’arrête après confirmation du démarrage. La sélection du décodeur vidéo reste automatique dans GStreamer pour bénéficier du matériel disponible.

## Compilation et tests

Le binaire direct est facultatif. Avec Go 1.24 ou plus récent :

```sh
cd linux
CGO_ENABLED=0 GOOS=linux GOARCH=amd64 go build -trimpath -ldflags="-s -w" -o MyMirror-Linux-x86_64 .
./MyMirror-Linux-x86_64 --version
```

Il inclut le script, mais utilise Python/Tkinter et UxPlay du système. `linux/build.ps1` permet aussi de le produire depuis Windows.

```sh
python3 -m unittest discover -s tests -v
# Avec UxPlay, Avahi et un affichage X11 de test disponibles :
xvfb-run -a python3 linux/flatpak/smoke_test.py
xvfb-run -a python3 scripts/check-linux-responsiveness.py
```

Les tests automatisés couvrent installation/réinstallation/désinstallation, chemins contenant des espaces, isolation des sockets du récepteur, limites des journaux, reprise après crash, audio et arrêt forcé sans bloquer Tk. Le [rapport de validation](../docs/linux-validation.md) contient les mesures et les limites, ainsi que les captures réelles.

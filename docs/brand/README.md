# Identité My Mirror

Logo choisi : **Écrans**, en noir et blanc. Un écran et un téléphone aux contours arrondis représentent la recopie d’écran.

- [`../../logo.svg`](../../logo.svg) : symbole noir sur fond transparent, source vectorielle.
- [`app-icon.svg`](app-icon.svg) : symbole blanc sur un carré noir arrondi, pour les icônes d’application.
- [`logo.png`](logo.png) et [`app-icon.png`](app-icon.png) : exports transparents à 512 px.
- [`../../MyMirror.ico`](../../MyMirror.ico) : icône Windows contenant les tailles 16 à 256 px.

![Icône My Mirror](app-icon.png)

Les icônes Linux sont embarquées dans l’interface pour que le lanceur Go et le script Python puissent fonctionner sans fichier image supplémentaire. Flatpak et Nix utilisent la même icône SVG pour le menu des applications.

Pour régénérer les fichiers depuis `logo.svg`, utilise Python avec Cairo installé sur le système :

```sh
python3 -m pip install -r scripts/requirements-assets.txt
python3 scripts/build-assets.py
```

La compilation habituelle utilise les fichiers déjà générés dans le dépôt et ne nécessite pas ces outils graphiques.

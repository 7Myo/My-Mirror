#!/usr/bin/env python3
"""Install the small native launcher for the current user, using system dependencies."""
import argparse
import os
from pathlib import Path
import shutil
import sys

APP_ID = 'io.github.SevenMyo.MyMirror'


def desktop_argument(value):
    # Escape both Desktop Entry string parsing and Exec argument parsing.
    escaped = ''.join('\\' + char if char in '\\"`$' else char for char in str(value))
    return '"' + escaped.replace('\\', '\\\\') + '"'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--uninstall', action='store_true', help='Remove only the files installed by this script')
    parser.add_argument('--prefix', type=Path, help='Installation directory (default: ~/.local, with XDG_DATA_HOME)')
    args = parser.parse_args()
    prefix = (args.prefix or Path.home() / '.local').expanduser().resolve()
    xdg_data = Path(os.environ.get('XDG_DATA_HOME', str(prefix / 'share')))
    data = prefix / 'share' if args.prefix or not xdg_data.is_absolute() else xdg_data
    paths = {
        'source': data / 'my-mirror/my_mirror.py',
        'launcher': prefix / 'bin/my-mirror',
        'desktop': data / f'applications/{APP_ID}.desktop',
        'icon': data / f'icons/hicolor/scalable/apps/{APP_ID}.svg',
    }
    if any('\n' in str(path) or '\r' in str(path) for path in paths.values()):
        parser.error('Installation paths must not contain line breaks')
    if args.uninstall:
        for path in paths.values():
            path.unlink(missing_ok=True)
        try:
            paths['source'].parent.rmdir()
        except OSError:
            pass  # Keep any files the user added.
        print('My Mirror désinstallé. Les autres applications et dépendances sont conservées.')
        return
    try:
        import tkinter  # noqa: F401; the installation itself does not need a display.
    except ImportError:
        parser.exit(1, 'Tkinter manque. Debian/Ubuntu : sudo apt install python3-tk. Voir linux/README.md.\n')
    root = Path(__file__).resolve().parents[1]
    for path in paths.values():
        path.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(root / 'linux/my_mirror.py', paths['source'])
    shutil.copyfile(root / 'docs/brand/app-icon.svg', paths['icon'])
    paths['launcher'].write_text(
        '#!/usr/bin/env python3\nimport runpy\n'
        f'runpy.run_path({str(paths["source"])!r}, run_name="__main__")\n', encoding='utf-8')
    paths['launcher'].chmod(0o755)
    icon = str(paths['icon']).replace('\\', '\\\\')
    paths['desktop'].write_text(
        '[Desktop Entry]\nType=Application\nName=My Mirror\n'
        'Comment=Recevoir la recopie AirPlay sur le réseau local\n'
        f'Exec={desktop_argument(paths["launcher"])}\nIcon={icon}\n'
        'Terminal=false\nCategories=AudioVideo;Network;\nStartupNotify=false\n', encoding='utf-8')
    print(f'My Mirror installé. Ouvre-le depuis le menu des applications ou {paths["launcher"]}.')
    if not shutil.which('uxplay'):
        print('UxPlay manque encore. Installe les dépendances indiquées dans linux/README.md.')


if __name__ == '__main__':
    main()

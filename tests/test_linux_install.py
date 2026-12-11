import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
INSTALLER = ROOT / 'linux/install.py'
APP_ID = 'io.github.SevenMyo.MyMirror'


class UserInstallation(unittest.TestCase):
    def test_install_upgrade_and_uninstall_preserve_other_files(self):
        with tempfile.TemporaryDirectory(prefix="mirror user's ") as temporary:
            prefix = Path(temporary)
            command = [sys.executable, str(INSTALLER), '--prefix', str(prefix)]
            subprocess.run(command, check=True, capture_output=True)
            launcher = prefix / 'bin/my-mirror'
            result = subprocess.run([str(launcher), '--version'], check=True, capture_output=True, text=True)
            self.assertIn('My Mirror Linux', result.stdout)
            desktop = prefix / f'share/applications/{APP_ID}.desktop'
            self.assertIn('Exec="', desktop.read_text())
            # Reinstall replaces application files without accumulating copies.
            subprocess.run(command, check=True, capture_output=True)
            app_dir = prefix / 'share/my-mirror'
            extra = app_dir / 'keep-me.txt'
            extra.write_text('user data')
            subprocess.run(command + ['--uninstall'], check=True, capture_output=True)
            self.assertFalse(launcher.exists())
            self.assertFalse(desktop.exists())
            self.assertFalse((app_dir / 'my_mirror.py').exists())
            self.assertFalse((prefix / f'share/icons/hicolor/scalable/apps/{APP_ID}.svg').exists())
            self.assertEqual(extra.read_text(), 'user data')
            # Repeated uninstall must succeed as well.
            subprocess.run(command + ['--uninstall'], check=True, capture_output=True)

    def test_default_install_respects_xdg_data_home(self):
        with tempfile.TemporaryDirectory() as temporary:
            base = Path(temporary)
            env = dict(os.environ, HOME=str(base), XDG_DATA_HOME=str(base / 'data'))
            command = [sys.executable, str(INSTALLER)]
            subprocess.run(command, check=True, env=env, capture_output=True)
            self.assertTrue((base / '.local/bin/my-mirror').exists())
            self.assertTrue((base / 'data/my-mirror/my_mirror.py').exists())
            subprocess.run(command + ['--uninstall'], check=True, env=env, capture_output=True)
            self.assertFalse((base / '.local/bin/my-mirror').exists())


if __name__ == '__main__':
    unittest.main()

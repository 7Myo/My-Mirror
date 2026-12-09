import importlib.util
import io
from pathlib import Path
import unittest
from unittest.mock import Mock, patch

spec = importlib.util.spec_from_file_location('my_mirror', Path(__file__).parents[1] / 'linux/my_mirror.py')
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class ReceiverRecovery(unittest.TestCase):
    def app(self):
        app = module.Mirror.__new__(module.Mirror)
        app.preparing = app.closed = False
        app.process = app.log = app.result = None
        for name in ('root', 'action', 'status', 'code_value', 'audio'):
            setattr(app, name, Mock())
        app.audio.get.return_value = True
        return app

    def test_failed_restart_restores_retry_and_clears_code(self):
        app = self.app()
        with patch.object(module.shutil, 'which', return_value='/usr/bin/uxplay'), patch.object(module.subprocess, 'Popen', side_effect=OSError('launch failed')):
            app.start()
        app.action.pack.assert_called_once()
        app.code_value.set.assert_called_once_with('—')
        app.status.config.assert_called_with(text='launch failed')
        self.assertIsNone(app.process)
        self.assertIsNone(app.log)

    def test_missing_engine_restores_setup_button(self):
        app = self.app()
        with patch.object(module.shutil, 'which', return_value=None):
            app.start()
        app.action.pack.assert_called_once()
        app.action.config.assert_called_with(text='Préparer AirPlay', command=app.prepare)

    def test_crash_reports_end_of_long_log(self):
        app = self.app()
        app.process = Mock()
        app.process.poll.return_value = 1
        app.log = io.BytesIO(b'x' * 10000 + b'final diagnostic')
        with patch.object(module.messagebox, 'showerror') as error:
            app.poll()
        self.assertTrue(error.call_args.args[1].endswith('final diagnostic'))
        self.assertIsNone(app.process)
        self.assertIsNone(app.log)
        app.action.pack.assert_called_once()

    def test_audio_arguments(self):
        self.assertNotIn('-as', module.engine_arguments('1234', True))
        self.assertEqual(module.engine_arguments('1234', False)[-2:], ['-as', '0'])


if __name__ == '__main__':
    unittest.main()

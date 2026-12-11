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
        app.stopping = app.closing = app.restart_pending = False
        app.stop_result = None
        app.process = app.log = app.result = None
        for name in ('root', 'action', 'status', 'code_value', 'audio', 'audio_button'):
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

    def test_restart_waits_for_worker_without_blocking_tk(self):
        app = self.app()
        old_process = app.process = Mock()
        with patch.object(module.threading, 'Thread') as worker, patch.object(app, 'start') as start:
            app.restart()
            worker.assert_called_once_with(target=app.stop_worker, args=(old_process,), daemon=True)
            old_process.wait.assert_not_called()
            start.assert_not_called()
            # A second audio change must not spawn another stop or receiver.
            app.restart()
            worker.assert_called_once()
            app.stop_result = ''
            app.poll()
            start.assert_called_once()
        self.assertIsNone(app.process)
        self.assertFalse(app.stopping)

    def test_close_during_restart_does_not_start_another_receiver(self):
        app = self.app()
        app.process = Mock()
        with patch.object(module.threading, 'Thread'), patch.object(app, 'start') as start:
            app.restart()
            app.close()
            app.root.destroy.assert_not_called()
            app.stop_result = ''
            app.poll()
            start.assert_not_called()
        app.root.destroy.assert_called_once()
        self.assertTrue(app.closed)

    def test_failed_stop_keeps_process_for_another_close_attempt(self):
        app = self.app()
        process = app.process = Mock()
        process.poll.return_value = None
        app.stopping = app.closing = True
        app.stop_result = 'Arrêt du moteur impossible'
        app.poll()
        self.assertIs(app.process, process)
        self.assertFalse(app.closing)
        app.root.destroy.assert_not_called()
        app.status.config.assert_called_with(text='Arrêt du moteur impossible')

    def test_stop_escalates_for_unresponsive_receiver(self):
        process = Mock(pid=12345)
        process.wait.side_effect = [module.subprocess.TimeoutExpired('uxplay', 2), 0]
        with patch.object(module.os, 'killpg') as kill:
            module.terminate_receiver(process)
        self.assertEqual(kill.call_args_list, [
            unittest.mock.call(12345, module.signal.SIGTERM),
            unittest.mock.call(12345, module.signal.SIGKILL)])
        self.assertEqual(process.wait.call_count, 2)


if __name__ == '__main__':
    unittest.main()

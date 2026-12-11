import importlib.util
import os
from pathlib import Path
import socket
import subprocess
import sys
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
        app.ready = True
        app.started_at = 0
        app.exited_at = None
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
        app.log = Mock()
        app.log.thread.is_alive.return_value = False
        app.log.tail.return_value = 'x' * 10000 + 'final diagnostic'
        with patch.object(module.messagebox, 'showerror') as error, patch.object(module.threading, 'Thread'):
            app.poll()
            app.stop_result = ''
            app.poll()
        self.assertTrue(error.call_args.args[1].endswith('final diagnostic'))
        self.assertIsNone(app.process)
        self.assertIsNone(app.log)
        app.action.pack.assert_called_once()

    def test_audio_arguments(self):
        self.assertNotIn('-nofreeze', module.engine_arguments('1234', True))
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

    def test_startup_timeout_stops_without_announcing_ready(self):
        app = self.app()
        app.ready = False
        app.process = Mock()
        app.process.poll.return_value = None
        with patch.object(module, 'receiver_listening', return_value=False), patch.object(app, 'stop') as stop:
            app.poll()
        stop.assert_called_once()
        app.status.config.assert_called_with(text='Aucun port AirPlay ne répond. Vérifie Avahi puis réessaie.')

    def test_ready_status_requires_receiver_socket(self):
        app = self.app()
        app.ready = False
        app.process = Mock()
        app.process.poll.return_value = None
        with patch.object(module, 'receiver_listening', return_value=True):
            app.poll()
        self.assertTrue(app.ready)
        app.status.config.assert_called_with(text='Prêt à se connecter')


class RealProcessChecks(unittest.TestCase):
    def test_log_is_drained_and_bounded(self):
        with subprocess.Popen([sys.executable, '-c',
                "import sys; sys.stdout.buffer.write(b'x' * 1000000 + b'final diagnostic')"],
                stdout=subprocess.PIPE) as process:
            log = module.LogTail(process.stdout)
            process.wait(timeout=5)
            log.thread.join(timeout=2)
            self.assertFalse(log.thread.is_alive())
            self.assertLessEqual(len(log.tail()), 8192)
            self.assertTrue(log.tail().endswith('final diagnostic'))

    def test_readiness_belongs_to_child_not_another_receiver(self):
        with socket.socket() as occupied:
            try:
                occupied.bind(('127.0.0.1', 7011))
            except OSError:
                self.skipTest('Port 7011 already used in this environment')
            occupied.listen()
            # A different process must not be reported ready because our port is open.
            with subprocess.Popen([sys.executable, '-c', 'import time; time.sleep(10)']) as child:
                try:
                    self.assertFalse(module.receiver_listening(child))
                    self.assertTrue(module.receiver_listening(Mock(pid=os.getpid())))
                finally:
                    child.terminate()
                    child.wait(timeout=2)


if __name__ == '__main__':
    unittest.main()

"""Check real Tk event delivery while a receiver ignores graceful termination."""
from pathlib import Path
import runpy
import signal
import subprocess
import sys
import time
from unittest.mock import patch

module = runpy.run_path(str(Path(__file__).resolve().parents[1] / 'linux/my_mirror.py'))
root = module['tk'].Tk()
app = module['Mirror'](root)
child = subprocess.Popen([sys.executable, '-u', '-c',
    'import signal,time; signal.signal(signal.SIGTERM,signal.SIG_IGN); print("ready"); time.sleep(60)'],
    start_new_session=True, stdout=subprocess.PIPE)
assert child.stdout.readline() == b'ready\n'
app.process = child
app.log = module['LogTail'](child.stdout)
app.ready = True
beats = []


def heartbeat():
    beats.append(time.monotonic())
    if not app.closed:
        root.after(20, heartbeat)


try:
    root.after(20, heartbeat)
    started = time.monotonic()
    app.close()
    assert time.monotonic() - started < 0.1, 'Close blocked the caller'
    deadline = started + 5
    while not app.closed:
        assert time.monotonic() < deadline, 'Receiver was not force-stopped'
        root.update()
        time.sleep(0.005)
    assert len(beats) > 30, 'Tk did not process events while the receiver stopped'
    gaps = [right - left for left, right in zip(beats, beats[1:])]
    assert max(gaps) < 0.25, f'Tk froze for {max(gaps):.3f}s'
    assert child.poll() == -signal.SIGKILL
    print(f'Unresponsive receiver force-stopped; {len(beats)} Tk heartbeats, max gap {max(gaps):.3f}s')
finally:
    if child.poll() is None:
        module['terminate_receiver'](child)
    if not app.closed:
        root.destroy()

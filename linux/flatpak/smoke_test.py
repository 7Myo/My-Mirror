import os
from pathlib import Path
import runpy
import socket
import time
from unittest.mock import patch

source = Path('/app/share/my-mirror/my_mirror.py')
if not source.exists():
    source = Path(__file__).resolve().parents[1] / 'my_mirror.py'
module = runpy.run_path(str(source))
root = module["tk"].Tk()
app = module["Mirror"](root)
errors = []
# Unexpected startup errors must fail unattended tests, not open a modal dialog.
module['messagebox'].showerror = lambda title, detail, **kwargs: errors.append(detail)


def until(predicate, timeout=20):
    deadline = time.monotonic() + timeout
    while not predicate():
        assert not errors, errors[-1]
        assert time.monotonic() < deadline, 'Timed out waiting for receiver state'
        root.update()
        time.sleep(0.01)


try:
    root.update()
    assert app.audio.get()
    assert app.code_value.get().isdigit()
    until(lambda: app.ready)
    assert app.status.cget('text') == 'Prêt à se connecter'
    with socket.create_connection(('127.0.0.1', 7011), timeout=0.2):
        pass
    # Measure idle work using Tk's normal loop, without a test polling loop.
    cpu_start = time.process_time()
    wall_start = time.monotonic()
    root.after(3000, root.quit)
    root.mainloop()
    idle_cpu = 100 * (time.process_time() - cpu_start) / (time.monotonic() - wall_start)
    def rss(pid):
        return next(line.split(':', 1)[1].strip() for line in
                    Path(f'/proc/{pid}/status').read_text().splitlines() if line.startswith('VmRSS:'))
    print(f'Idle launcher CPU over 3s: {idle_cpu:.2f}%; RSS launcher: {rss(os.getpid())}; UxPlay: {rss(app.process.pid)}')
    capture = os.environ.get('MYMIRROR_CAPTURE_DIR')
    if capture:
        from PIL import ImageGrab
        root.update_idletasks()
        x, y = root.winfo_rootx(), root.winfo_rooty()
        Path(capture).mkdir(parents=True, exist_ok=True)
        ImageGrab.grab(bbox=(x, y, x + root.winfo_width(), y + root.winfo_height())).save(
            str(Path(capture) / 'linux-ready.png'))
    old_process = app.process
    app.audio.set(False)
    app.restart()
    assert app.stopping
    until(lambda: app.ready and app.process is not old_process)
    assert old_process.poll() is not None
    assert app.process.args[-2:] == ["-as", "0"]
    # Exercise a real crash, dismissing only the expected diagnostic dialog.
    with patch.object(module['messagebox'], 'showerror') as error:
        app.process.kill()
        until(lambda: app.process is None)
        assert app.code_value.get() == '—'
        until(lambda: app.action.winfo_ismapped())
        # SIGKILL need not produce output, particularly with buffered UxPlay builds.
        assert 's’est arrêté' in app.status.cget('text')
        if error.called:
            assert error.call_args.args[1]
    app.start()
    until(lambda: app.ready)
    print('Tk GUI, real UxPlay readiness, audio restart, crash recovery and retry OK')
finally:
    errors.clear()
    app.close()
    until(lambda: app.closed)
    assert app.process is None
    print('Receiver shutdown and window close OK')

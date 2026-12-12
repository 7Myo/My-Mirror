import fcntl
from collections import deque
import os
import secrets
import shutil
import signal
import subprocess
import sys
import threading
import time
from pathlib import Path

try:
    import tkinter as tk
    from tkinter import messagebox
except ImportError:
    message = "Tkinter manque. Ubuntu/Debian : installe python3-tk. Arch : installe tk. NixOS : utilise le paquet Nix My Mirror."
    print(message, file=sys.stderr)
    for program, arguments in (("zenity", ["--error", "--title=My Mirror", "--text=" + message]),
                               ("kdialog", ["--error", message, "--title", "My Mirror"])):
        path = shutil.which(program)
        if path:
            subprocess.run([path, *arguments], check=False)
            break
    raise SystemExit(1)

NAME = "My-Mirror"
BACKGROUND = "#ffffff"
FOREGROUND = "#1a1c1f"

# Generated from logo.svg by scripts/build-assets.py; keep references for Tk.
LOGO_PNG = "iVBORw0KGgoAAAANSUhEUgAAADYAAAA2CAYAAACMRWrdAAAABmJLR0QA/wD/AP+gvaeTAAACP0lEQVRoge3ZPWgUQRjG8Z8SjRqQKFgI2pnGWERQg4gIghYBG0FExcbK4EdjY5HCQrCzNp2gZWyMhaASLPwIKBKLEERiYWOjGANqvNNY7ISsIfexyd7drtk/DO/d7DvL89wts+/MUFBQUFBQUJA5VtW43o4NzRCSkJ/4sZSBJ/AcJcxmsP3BGPrRVo+hNtzNgPAkbQQbaxm7GZJLuIEdWF3PL9JktuMKpkV671dL7kI5JJ5suLR02I8ZkeajlZIGQsLjJolKi1si3bfjnfHHrDvEvBl7FOKueGfc2NoQvzdFTnpMh7g+3pnFiSEVCmN5ozCWN+qqszLON7zGh3jn/2DsJfYs7CwexRayF5fQg44KOSW8wjW8X3jxnqjmutwYfUviomRrwin0ke1/rEe0jJpbI97B5wq5m3EVh0Nud5aNncMaDOFsHfkjeIZ96M/y5LE7xKE688sYDJ97s2xsbrk/XTXrX76G2JllY8uiMJY3VoSx2RBr7Q7ngrixTyF2tUJI2sSNPQnxNLa0QEuqxI0NYxyb8ADbWqIoJeIlVRmn8FRUlrzDQ0yGa81iwoLNz7TYiVGtO2QYDjrGwve+BNqPhzGjixXB4+gV7YsfQmeCG6fBRBo3qVbdvwgtl6yIF3TWmAmxPcGYufOHX1k29ibEYwnGHAzxbcpaUuUAfovOmwewrkpuBy6YP7g80nB1y+S6+ddACV8qtHIsb3DRO2WQM/io9vtvEueFIj4vlfxqbFV5IplSeQeroKCgAfwFB/7lr9DbmegAAAAASUVORK5CYII="
ICON_PNG = "iVBORw0KGgoAAAANSUhEUgAAAEAAAABACAYAAACqaXHeAAAABmJLR0QA/wD/AP+gvaeTAAAEsklEQVR4nO2bz0tcVxTHP/MjVluNjD9asFpogqOg9UczWQy6s9JtW3VhJC7cCCK4Ev8AGxCykS4iuG0VoTS6UtS2zsaAqDgp/qjpQMi4ChNN00wdlBlPF88HxcT3Qx3vzOgHDrzFuZdzvu++d899714H5lQA3wDNwKdAGfCRhXYqOABeAkHgZ2AS+Pesnd0Ffgckje0t8D2QYyfxG8Aj4CgFErgoCwGNVpIvABZSIOBkWAz4zij5GxmcvG5xoPU0AR6lQICXYW+BqpPJ3yWznnkz20Qb8biOBfgJ+PykKhlMMdp0uQxQifo7osJeAh840Yqcq8jHwNdO4CvVkSik1Ql8pjoKhdQ60KaFXNWRKOKNA+2FcGVxqg5ANW47zkVFRbS0tFBdXU1WVlayYrLNzs4OMzMzrK6unqm9pXmzt7dXotGopDJTU1NSUFBgqx6w9A4YGBhgaGgIgOnpaebm5ojFYmdS+6JxOBxUVVXR2dlJfn4+a2trNDY2sr+/b7kPQ4W8Xq8cHh5KIpGQ9vZ21dXbqVZaWirb29siIjI4OGinrbHDw4cPRURkdHRUeZJm5vf7RUQkEomIy+W6GAECgYCIiDQ3NytP0Iq9ePFCRETKy8st+ZtOg7m5Wo20t7dn5poSvHr1CoCbN29a8s+4OkBEbPlnnAB2uRZAdQCqufIC2FoLpAOTk5Osrq4SiUQs+WecAA8ePLDln5YCuN1uvF4vOTnv/vI7OjoiHA6zu7truT/DSmllZUVERO7cuaO8ysvLy5ORkRGJxWKGq8JEIiHj4+OSn59v2mfajACXy8Xs7Cx+v594PM7m5uZ7V6ROp5PKykra29upq6vD5/OZrgzTYgR0d3eLiEgoFJLbt28b+paWlkowGBQRkaGhIbO+00OAiYkJERHp6Oiw5O/z+UREZGtry9AvbeqAW7duAfDs2TNL/vrnsYqKCkO/tBHA4XAAWF7s6H56u9NIGwGSxbUAqgNQjWUBzJ6ldMVUAL2kLCsrS3owKjAVIBAIANDd3Z3sWJRhWCgUFxfL3t6eiIgMDw9LVlaWkkJoeXlZRER8Pp/lNjpGPqZrgUgkwv3793n8+DF9fX20tbURCASIRqM2dT4b4XDY9hLXLpbUbGhokKdPn57hj935WFlZUTsCdBYXF6mtraWuro6amhqys7PPrbwV9O/8ycL2cjgYDBIMBpMRixKuCyHVAVhF/zVXWFhoyd/j8QDw+vVrQ7+0EeDJkycA9Pf343abP7ldXV0AprtG0maTlMfjYX19nZKSEpaWlhgbG+Pg4OAdP7fbjd/vp6OjA4CmpiYWFhYM+/4bBYXNWay+vl5CoZCl6XN/f196enrM+nzjAP4AvjC9BSlCXl4e9+7dO3WjVjweZ2Njg5mZGZ4/f27W3Z8AP5ICd1eRzTqBX8xkymDmHUA2EEbbQ3/V8OoXvagfjpdt8/9X4gbaMRLVQV2WJYAvOUE12s5x1cFdhv1wMnmdNrSjZaoDTKb9xvGBqdP4Fu2QoepAk5W8xyh5nUa046aqA74oS6ANe1vL/xxgEPgnBRI4j83znheejpWP/R+iPRatQD3wCVrtkIpEgZ1j+xWYAv4yavAfJxcQlSHivucAAAAASUVORK5CYII="


def packages():
    return ["python3", "python3-tk", "uxplay", "avahi-daemon",
            "gstreamer1.0-plugins-base", "gstreamer1.0-plugins-good",
            "gstreamer1.0-plugins-bad", "gstreamer1.0-libav", "gstreamer1.0-gl"]


def install_command():
    if Path("/etc/NIXOS").exists():
        return None
    if shutil.which("apt-get"):
        return ["pkexec", "apt-get", "install", "-y", *packages()]
    return None


def engine_arguments(code, audio):
    # Keep the common options supported by Ubuntu 24.04's UxPlay 1.68 too.
    args = ["uxplay", "-n", NAME, "-nh", "-pin", code, "-p", "7010", "-fps", "60"]
    if not audio:
        args += ["-as", "0"]
    return args


def terminate_receiver(process):
    """Only called by a worker (or after the Tk event loop has ended)."""
    try:
        os.killpg(process.pid, signal.SIGTERM)
    except ProcessLookupError:
        pass
    try:
        process.wait(timeout=2)
    except subprocess.TimeoutExpired:
        try:
            os.killpg(process.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        process.wait(timeout=2)


def receiver_listening(process):
    """Check the child's own RTSP socket, without connecting to another receiver."""
    try:
        sockets = set()
        for fd in (Path('/proc') / str(process.pid) / 'fd').iterdir():
            try:
                target = os.readlink(fd)
            except OSError:
                continue  # UxPlay can close a descriptor while we inspect it.
            if target.startswith('socket:['):
                sockets.add(target[8:-1])
        for family in ('tcp', 'tcp6'):
            table = Path('/proc') / str(process.pid) / 'net' / family
            try:
                with table.open() as rows:
                    next(rows, None)
                    for row in rows:
                        fields = row.split()
                        if (len(fields) > 9 and fields[3] == '0A'
                                and fields[1].endswith(':1B63') and fields[9] in sockets):  # 7011
                            return True
            except FileNotFoundError:
                continue
    except OSError:
        pass
    return False


class ReadinessProbe:
    """Inspect sockets off the Tk thread; stop all probing once ready."""
    def __init__(self, process):
        self.ready = False
        self.cancelled = threading.Event()
        self.thread = threading.Thread(target=self.run, args=(process,), daemon=True)
        self.thread.start()

    def run(self, process):
        while not self.cancelled.is_set() and process.poll() is None:
            if receiver_listening(process):
                self.ready = True
                return
            if self.cancelled.wait(0.2):
                return

    def cancel(self):
        self.cancelled.set()


class LogTail:
    """Drain the engine pipe continuously; retain at most 8 KiB in memory."""
    def __init__(self, stream):
        self.chunks = deque(maxlen=2)
        self.lock = threading.Lock()
        self.thread = threading.Thread(target=self.read, args=(stream,), daemon=True)
        self.thread.start()

    def read(self, stream):
        try:
            with stream:
                while True:
                    chunk = stream.read1(4096)
                    if not chunk:
                        return
                    with self.lock:
                        self.chunks.append(chunk)
        except OSError:
            pass  # The receiver may close its pipe during shutdown.

    def tail(self):
        with self.lock:
            return b''.join(self.chunks).decode('utf-8', errors='replace')


class Mirror:
    def __init__(self, root):
        self.root = root
        self.process = None
        self.log = None
        self.probe = None
        self.poll_id = None
        self.closed = False
        self.preparing = False
        self.result = None
        self.stopping = self.closing = self.restart_pending = False
        self.stop_result = None
        self.ready = False
        self.started_at = 0
        self.exited_at = None
        root.title("My Mirror")
        root.configure(bg=BACKGROUND, padx=24, pady=20)
        root.resizable(False, False)
        root.option_add("*Font", ("sans-serif", 10))
        root.option_add("*Button.Background", "#f5f5f5")
        root.option_add("*Button.Foreground", FOREGROUND)
        root.protocol("WM_DELETE_WINDOW", self.close)
        header = tk.Frame(root, bg=BACKGROUND)
        header.pack(fill="x", pady=(0, 14))
        logo = tk.Canvas(header, width=54, height=54, bg=BACKGROUND, highlightthickness=0)
        logo.pack(side="left", padx=(0, 14))
        self.logo_image = tk.PhotoImage(data=LOGO_PNG)
        self.icon_image = tk.PhotoImage(data=ICON_PNG)
        root.iconphoto(True, self.icon_image)
        logo.create_image(27, 27, image=self.logo_image)
        titles = tk.Frame(header, bg=BACKGROUND)
        titles.pack(side="left", fill="x", expand=True)
        tk.Label(titles, text="My Mirror", font=("sans-serif", 23, "bold"),
                 bg=BACKGROUND, fg=FOREGROUND, anchor="w").pack(fill="x")
        self.status = tk.Label(titles, text="Démarrage…", wraplength=270,
                               bg=BACKGROUND, fg="#525860", anchor="w", justify="left")
        self.status.pack(fill="x")
        self.label(NAME, ("sans-serif", 14, "bold"))
        self.label("Code AirPlay", underline=0)
        self.code_value = tk.StringVar(value="—")
        self.code = tk.Entry(root, textvariable=self.code_value, state="readonly",
                             readonlybackground="#e7f0fe", fg=FOREGROUND, justify="center",
                             font=("sans-serif", 32, "bold"), width=12, relief="flat",
                             highlightthickness=1, highlightbackground="#c8cdd4",
                             highlightcolor="#0056c5", exportselection=False)
        self.code.pack(fill="x", ipady=4, pady=(4, 8))
        root.bind("<Alt-c>", lambda event: self.code.focus_set())
        root.bind("<Alt-s>", lambda event: self.audio_button.invoke())
        self.audio = tk.BooleanVar(value=True)
        self.audio_button = tk.Checkbutton(
            root, text="Son AirPlay", variable=self.audio, command=self.restart,
            bg=BACKGROUND, fg=FOREGROUND, activebackground=BACKGROUND)
        self.audio_button.pack(anchor="w", pady=8)
        self.label("Sur l’iPhone, ouvre Recopie de l’écran puis choisis My-Mirror.")
        self.action = tk.Button(root, text="Réessayer", command=self.start)
        self.action.pack(anchor="w", pady=8)
        self.label("Created by 7myo", foreground="#525860")
        root.after_idle(self.start)
        self.schedule_poll(200)

    def schedule_poll(self, delay):
        if self.poll_id is not None:
            self.root.after_cancel(self.poll_id)
        self.poll_id = self.root.after(delay, self.poll)

    def label(self, text, font="TkDefaultFont", foreground=FOREGROUND, underline=-1):
        label = tk.Label(self.root, text=text, font=font, bg=BACKGROUND, fg=foreground,
                         anchor="w", justify="left", wraplength=350, underline=underline)
        label.pack(fill="x", pady=4)

    def start(self):
        if self.preparing or self.stopping or self.closing or self.process is not None:
            return
        self.action.pack(anchor="w", pady=8)
        self.code_value.set("—")
        if shutil.which("uxplay") is None:
            self.status.config(text="Une préparation AirPlay est nécessaire.")
            self.action.config(text="Préparer AirPlay", command=self.prepare)
            return
        self.action.config(text="Réessayer", command=self.start)
        code = str(1000 + secrets.randbelow(9000))
        try:
            self.process = subprocess.Popen(
                engine_arguments(code, self.audio.get()), start_new_session=True,
                stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        except OSError as error:
            self.status.config(text=str(error))
            return
        self.log = LogTail(self.process.stdout)
        self.probe = ReadinessProbe(self.process)
        self.ready = False
        self.started_at = time.monotonic()
        self.exited_at = None
        self.code_value.set(code)
        self.status.config(text="Démarrage du récepteur…")
        self.action.pack_forget()
        self.schedule_poll(50)

    def restart(self):
        if self.preparing or self.stopping or self.closing:
            return
        self.restart_pending = True
        self.status.config(text="Redémarrage du récepteur…")
        self.stop()

    def prepare(self):
        if self.preparing:
            return
        command = install_command()
        if command is None or not shutil.which("pkexec"):
            if Path("/.flatpak-info").exists():
                self.status.config(text="Le paquet Flatpak est incomplet. Réinstalle My Mirror.")
            elif Path("/etc/NIXOS").exists():
                self.status.config(text="Utilise le paquet Nix My Mirror et active le service Avahi dans NixOS.")
            elif shutil.which("pacman"):
                self.status.config(text="Arch : installe uxplay depuis l’AUR, puis active avahi-daemon. Consulte le guide Linux.")
            else:
                self.status.config(text="Installe UxPlay et Avahi avec le gestionnaire de paquets de ta distribution.")
            return
        if not messagebox.askokcancel("Préparer AirPlay",
                "Installer UxPlay, Avahi et les composants vidéo ? Linux demandera une autorisation administrateur.",
                parent=self.root):
            return
        self.preparing = True
        self.action.config(state="disabled")
        self.audio_button.config(state="disabled")
        self.status.config(text="Installation des composants AirPlay…")
        threading.Thread(target=self.install, args=(command,), daemon=True).start()
        self.schedule_poll(50)

    def install(self, command):
        try:
            result = subprocess.run(
                command,
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=900)
            if result.returncode:
                raise RuntimeError("Installation annulée ou impossible. Vérifie la connexion et les dépôts de paquets.")
            result = subprocess.run(
                ["pkexec", "systemctl", "start", "avahi-daemon"],
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=30)
            if result.returncode:
                raise RuntimeError("Démarre le service avahi-daemon puis réessaie.")
            self.result = ""
        except (OSError, RuntimeError, subprocess.TimeoutExpired) as error:
            self.result = str(error)

    def poll(self):
        self.poll_id = None
        if self.closed:
            return
        if self.stop_result is not None:
            error, self.stop_result = self.stop_result, None
            self.stopping = False
            self.audio_button.config(state="normal")
            if error:
                self.closing = self.restart_pending = False
                self.status.config(text=error)
            else:
                self.finish_stop()
                if self.closed:
                    return
        if self.result is not None:
            error, self.result = self.result, None
            self.preparing = False
            self.action.config(state="normal")
            self.audio_button.config(state="normal")
            if error:
                self.status.config(text=error)
            else:
                self.start()
        if not self.stopping and self.process is not None and self.process.poll() is not None:
            # The reader may still be draining the final error after process exit.
            if self.exited_at is None:
                self.exited_at = time.monotonic()
            if self.log.thread.is_alive() and time.monotonic() - self.exited_at < 1:
                self.schedule_poll(50)
                return
            detail = self.log.tail()
            self.stop()
            self.status.config(text="Le moteur AirPlay s’est arrêté. Vérifie Avahi et les autres récepteurs.")
            if detail:
                messagebox.showerror("My Mirror", detail[-3000:], parent=self.root)
        elif not self.stopping and self.process is not None and not self.ready:
            if self.probe.ready:
                self.ready = True
                self.status.config(text="Prêt à se connecter")
            elif time.monotonic() - self.started_at >= 15:
                self.stop()
                self.status.config(text="Aucun port AirPlay ne répond. Vérifie Avahi puis réessaie.")
        delay = 50 if self.stopping or self.preparing else 200 if self.process is not None and not self.ready else 1000
        self.schedule_poll(delay)

    def stop(self):
        if self.stopping:
            return
        self.code_value.set("—")
        if self.process is None:
            self.finish_stop()
            return
        self.stopping = True
        if self.probe is not None:
            self.probe.cancel()
        self.audio_button.config(state="disabled")
        self.action.pack_forget()
        threading.Thread(target=self.stop_worker, args=(self.process,), daemon=True).start()
        self.schedule_poll(50)

    def stop_worker(self, process):
        try:
            terminate_receiver(process)
            self.stop_result = ""
        except (OSError, subprocess.TimeoutExpired) as error:
            self.stop_result = "Arrêt du moteur impossible : " + str(error)

    def release_receiver(self):
        if self.probe is not None:
            self.probe.cancel()
            self.probe = None
        self.process = None
        self.log = None
        self.ready = False
        self.code_value.set("—")

    def finish_stop(self):
        self.release_receiver()
        if self.closing:
            self.closed = True
            self.root.destroy()
        elif self.restart_pending:
            self.restart_pending = False
            self.start()
        else:
            self.action.pack(anchor="w", pady=8)

    def close(self):
        if self.preparing:
            return
        self.closing = True
        self.restart_pending = False
        self.status.config(text="Fermeture du récepteur…")
        self.stop()


def main():
    if sys.argv[1:] == ['--version']:
        print('My Mirror Linux 1.5.1')
        return
    try:
        root = tk.Tk()
    except tk.TclError:
        raise SystemExit('Impossible d’ouvrir My Mirror : démarre-le dans une session graphique Linux (X11 ou XWayland).')
    lock_dir = Path(os.environ.get("XDG_CACHE_HOME", Path.home() / ".cache")) / "my-mirror"
    lock_dir.mkdir(parents=True, exist_ok=True, mode=0o700)
    with (lock_dir / "instance.lock").open("a") as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            messagebox.showinfo("My Mirror", "My Mirror est déjà ouvert.", parent=root)
            root.destroy()
            return
        mirror = Mirror(root)
        try:
            root.mainloop()
        finally:
            if not mirror.closed:
                if mirror.process is not None:
                    terminate_receiver(mirror.process)
                mirror.release_receiver()


if __name__ == "__main__":
    main()

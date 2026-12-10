"""Capture the real Linux preparation screen under Xvfb (requires Tk and Pillow)."""
from pathlib import Path
import sys
import tkinter as tk

from PIL import ImageGrab

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'linux'))
from my_mirror import Mirror

root = tk.Tk()
app = Mirror(root)
try:
    root.update()
    root.update_idletasks()
    x, y = root.winfo_rootx(), root.winfo_rooty()
    path = ROOT / 'docs/screenshots/linux-home.png'
    path.parent.mkdir(parents=True, exist_ok=True)
    ImageGrab.grab(bbox=(x, y, x + root.winfo_width(), y + root.winfo_height())).save(path)
finally:
    app.close()

"""Start a linked exe in an own copy of the game, get past its start-up boxes and take a picture.

    python tools/link_run.py "build/link/Petz 4.exe" build/run/ours.png [--seconds 15]
    python tools/link_run.py original build/run/original.png

The game's folder is build/run/petz4 (the installed layout, copied there by hand). The exe to try
takes the place of `Petz 4.exe` in it, for the game refuses to run under another name. The boxes are answered as in petz-re's tools/orig_start.ps1:
OK three times, and Exit for the serial number; nothing is patched and no number is entered.
Only one copy of the game may run; only the process started here is closed, by its id.
Exit code 0: it ran to the end of the time, passed the boxes and has a window that takes messages.
"""
import argparse
import ctypes
import hashlib
import shutil
import subprocess
import sys
import time
from ctypes import wintypes
from pathlib import Path

from PIL import Image as Picture

from pecoff import EXE, ROOT, game_dir

GAME = ROOT / 'build' / 'run' / 'petz4'
BOXES = {'Voice Recognition Error': 1, 'Welcome to Petz 4': 1, 'Great Gifts': 1, 'Serial Number and User Name': 8}
WM_CLOSE, WM_COMMAND = 0x10, 0x111
user, gdi = ctypes.WinDLL('user32'), ctypes.WinDLL('gdi32')
for f, args, res in ((user.GetWindowTextW, [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int], ctypes.c_int),
                     (user.PostMessageW, [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM], wintypes.BOOL),
                     (user.IsWindowVisible, [wintypes.HWND], wintypes.BOOL),
                     (user.GetWindowRect, [wintypes.HWND, ctypes.POINTER(wintypes.RECT)], wintypes.BOOL),
                     (user.GetWindowThreadProcessId, [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)], wintypes.DWORD),
                     (user.GetDC, [wintypes.HWND], wintypes.HDC), (user.ReleaseDC, [wintypes.HWND, wintypes.HDC], ctypes.c_int),
                     (user.PrintWindow, [wintypes.HWND, wintypes.HDC, wintypes.UINT], wintypes.BOOL),
                     (gdi.CreateCompatibleDC, [wintypes.HDC], wintypes.HDC), (gdi.DeleteDC, [wintypes.HDC], wintypes.BOOL),
                     (gdi.CreateCompatibleBitmap, [wintypes.HDC, ctypes.c_int, ctypes.c_int], wintypes.HBITMAP),
                     (gdi.SelectObject, [wintypes.HDC, wintypes.HGDIOBJ], wintypes.HGDIOBJ),
                     (gdi.DeleteObject, [wintypes.HGDIOBJ], wintypes.BOOL),
                     (gdi.GetDIBits, [wintypes.HDC, wintypes.HBITMAP, wintypes.UINT, wintypes.UINT, ctypes.c_void_p,
                                      ctypes.c_void_p, wintypes.UINT], ctypes.c_int)):
    f.argtypes, f.restype = args, res


def windows(pid):
    """[(handle, title, width, height)] of the visible windows of a process."""
    out = []

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def each(h, _):
        owner = wintypes.DWORD()
        user.GetWindowThreadProcessId(h, ctypes.byref(owner))
        if owner.value == pid and user.IsWindowVisible(h):
            t = ctypes.create_unicode_buffer(256)
            user.GetWindowTextW(h, t, 256)
            r = wintypes.RECT()
            user.GetWindowRect(h, ctypes.byref(r))
            out.append((h, t.value, r.right - r.left, r.bottom - r.top))
        return True

    user.EnumWindows(each, 0)
    return out


def answers(h):
    """Does the window take messages? A picture of one that does not would wait for ever."""
    out = ctypes.c_size_t()
    return bool(user.SendMessageTimeoutW(wintypes.HWND(h), 0, 0, 0, 2, 3000, ctypes.byref(out)))


def picture(h, w, hgt):
    screen = user.GetDC(None)
    dc = gdi.CreateCompatibleDC(screen)
    bmp = gdi.CreateCompatibleBitmap(screen, w, hgt)
    old = gdi.SelectObject(dc, bmp)
    user.PrintWindow(h, dc, 2)
    gdi.SelectObject(dc, old)
    head = (ctypes.c_uint32 * 10)(40, w, 2 ** 32 - hgt, 1 | 32 << 16)
    bits = ctypes.create_string_buffer(w * hgt * 4)
    gdi.GetDIBits(dc, bmp, 0, hgt, bits, head, 0)
    gdi.DeleteObject(bmp)
    gdi.DeleteDC(dc)
    user.ReleaseDC(None, screen)
    return Picture.frombuffer('RGB', (w, hgt), bits.raw, 'raw', 'BGRX', 0, 1)


def running():
    out = subprocess.run(['tasklist', '/fo', 'csv', '/nh'], stdout=subprocess.PIPE).stdout.decode('latin1')
    return [l for l in out.splitlines() if l.lower().startswith('"petz 4')]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('exe')
    ap.add_argument('picture')
    ap.add_argument('--seconds', type=int, default=15, help='how long after the last box')
    a = ap.parse_args()
    if running():
        raise SystemExit(f'a copy of the game is running already: {running()}')
    exe = GAME / 'Petz 4.exe'
    source = game_dir() / EXE if a.exe == 'original' else Path(a.exe)
    shutil.copyfile(source, exe)
    print(f'{source}, sha1 {hashlib.sha1(exe.read_bytes()).hexdigest()}')
    p = subprocess.Popen([str(exe)], cwd=GAME)
    start = time.time()
    passed, said, end = set(), [], time.time() + 60
    try:
        while time.time() < end and p.poll() is None:
            time.sleep(1)
            now = windows(p.pid)
            for h, title, w, hgt in now:
                if (title, w, hgt) not in said:
                    said.append((title, w, hgt))
                    print(f'  {time.time() - start:4.0f} s  window {title!r} {w}x{hgt}, answers {answers(h)}', flush=True)
            box = next(((h, k) for h, t, _, _ in now for k in BOXES if k in t), None)
            if box:
                user.PostMessageW(box[0], WM_COMMAND, BOXES[box[1]], 0)
                passed.add(box[1])
                if BOXES[box[1]] == 8:
                    end = time.time() + a.seconds
        alive = p.poll() is None
        now = sorted(windows(p.pid), key=lambda x: -x[2] * x[3])
        well = bool(now) and answers(now[0][0])
        print(f'pid {p.pid}, answers {well}, running {alive}, exit code {p.poll()}; boxes answered: {", ".join(sorted(passed))}')
        for i, (h, title, w, hgt) in enumerate(now[:3]):
            path = Path(a.picture)
            path = path if i == 0 else path.with_name(f'{path.stem}-{i}{path.suffix}')
            if w and hgt and answers(h):
                picture(h, w, hgt).save(path)
                print(f'  {title!r} {w}x{hgt} -> {path}')
        return 0 if alive and well and 'Serial Number and User Name' in passed else 1
    finally:
        if p.poll() is None:  # ask first, then end this one process
            for h, *_ in windows(p.pid):
                user.PostMessageW(h, WM_CLOSE, 0, 0)
            try:
                p.wait(8)
            except subprocess.TimeoutExpired:
                p.kill()
                p.wait()


if __name__ == '__main__':
    sys.exit(main())

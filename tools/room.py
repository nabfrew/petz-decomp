"""How much of the computer is free now: processors and memory. For running things side by side without
overloading it, also when others do the same (tools/run_tests.py).

    from room import Processors, free_memory
    p = Processors(); ...; p.idle()      processors that were idle since the last call, None if not known
    free_memory()                        MB that programs can still get, None if not known
"""
import contextlib
import ctypes
import os
import re
import sys
import time

COUNT = os.cpu_count() or 1
# what Windows, Python and the compiler say when memory or other resources have run out
LACK = re.compile(r'WinError (?:8|14|1450|1455)\b|\bMemoryError\b|BrokenProcessPool|fatal error C1060|exit code (?:3221225495|3221225773|3221225794)\b')


def lack_of_resources(text):
    """The line of an output that says that the computer ran out of memory or resources, or None.
    A pool of workers that broke counts too: that is how a worker ends that got no memory."""
    return next((l.strip() for l in text.splitlines() if LACK.search(l)), None)


@contextlib.contextmanager
def turn(path, who, most=1800, every=1.0, say=print):
    """One after another: waits while another process is in here with the same file, and tells once whom it waits for.
    Windows itself holds the lock and lets go of it when the process ends, however it ends; the file may stay, it means
    nothing. After `most` seconds, or where there can be no lock, it goes on without."""
    try:
        import msvcrt
        path.parent.mkdir(parents=True, exist_ok=True)
        f = open(path, 'a+b')
    except (ImportError, OSError):
        yield
        return
    with f:
        start, told, held = time.time(), False, False
        while not held:
            try:
                f.seek(1 << 20)     # far behind the text, which stays readable for those who wait
                msvcrt.locking(f.fileno(), msvcrt.LK_NBLCK, 1)
                held = True
            except OSError:
                waited = time.time() - start
                if waited >= most:
                    say(f'waited {waited / 60:.0f} minutes, goes on beside the other one', flush=True)
                    break
                if not told:
                    f.seek(0)
                    say(f'waits for: {f.read(500).decode("utf-8", "replace") or "another process"}', flush=True)
                    told = True
                time.sleep(every)
        if held:
            f.truncate(0)
            f.write(who.encode())
            f.flush()
            if told:
                say(f'its turn after {time.time() - start:.0f} s', flush=True)
        try:
            yield
        finally:
            if held:
                f.seek(1 << 20)
                msvcrt.locking(f.fileno(), msvcrt.LK_UNLCK, 1)


class _Memory(ctypes.Structure):
    _fields_ = [('length', ctypes.c_uint32), ('load', ctypes.c_uint32)] + [
        (n, ctypes.c_uint64) for n in ('total', 'free', 'page_total', 'page_free', 'virtual', 'virtual_free', 'extended')]


def free_memory():
    if sys.platform != 'win32':
        return None
    m = _Memory(length=ctypes.sizeof(_Memory))
    return m.free >> 20 if ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(m)) else None


class Processors:
    def __init__(self):
        self.was = self._times()

    @staticmethod
    def _times():
        """(idle, all), in 100 ns, of all processors together."""
        if sys.platform != 'win32':
            return None
        t = [ctypes.c_uint64() for _ in range(3)]
        if not ctypes.windll.kernel32.GetSystemTimes(*map(ctypes.byref, t)):
            return None
        idle, kernel, user = (x.value for x in t)
        return idle, kernel + user  # the idle time is in the kernel's

    def idle(self):
        was, self.was = self.was, self._times()
        if not was or not self.was or self.was[1] == was[1]:
            return None
        return COUNT * (self.was[0] - was[0]) / (self.was[1] - was[1])

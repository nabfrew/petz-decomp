"""How much of the computer is free now: processors and memory. For running things side by side without
overloading it, also when others do the same (tools/run_tests.py).

    from room import Processors, free_memory
    p = Processors(); ...; p.idle()      processors that were idle since the last call, None if not known
    free_memory()                        MB that programs can still get, None if not known
"""
import ctypes
import os
import sys

COUNT = os.cpu_count() or 1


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

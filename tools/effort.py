"""Time record: how long a function takes, by the clock of the system.

    python tools/effort.py start NAME            begin to work on NAME (ends what ran before, if anything)
    python tools/effort.py check FILE [NAME] [check.py options]
                                                 check.py FILE, and with NAME its --diff; counts one attempt
                                                 for what is running
    python tools/effort.py stop [WORD]           stop the clock; WORD: matched, works, open, done
    python tools/effort.py list                  minutes and attempts so far, per name

NAME is free text: a function (`Execute@StateWrestler`) or `setup: what` for work that later functions
use again (headers, flags, habits). The same NAME may be started again; times add up.
The log is build/effort.log (not committed); the working notes is written from it by hand.
"""
import collections
import subprocess
import sys
import time

from pecoff import ROOT

LOG = ROOT / 'build' / 'effort.log'


def read():
    if not LOG.is_file():
        return []
    return [l.rstrip('\n').split('\t') for l in LOG.read_text('utf-8').split('\n') if l]


def add(*fields):
    LOG.parent.mkdir(exist_ok=True)
    with open(LOG, 'a', encoding='utf-8') as h:
        h.write('\t'.join([time.strftime('%Y-%m-%d %H:%M:%S'), *fields]) + '\n')


def totals(rows, now=None):
    """{name: [seconds, attempts, last word, first start]}, in order of the first start."""
    parse = lambda s: time.mktime(time.strptime(s, '%Y-%m-%d %H:%M:%S'))
    out, name, since = collections.OrderedDict(), None, None
    for r in rows + [[time.strftime('%Y-%m-%d %H:%M:%S') if now is None else now, 'now']]:
        at = parse(r[0])
        if r[1] in ('start', 'stop', 'now') and name:
            out[name][0] += at - since
            if r[1] == 'stop' and len(r) > 2:
                out[name][2] = r[2]
        if r[1] == 'start':
            name, since = r[2], at
            out.setdefault(name, [0, 0, '', r[0]])
        elif r[1] == 'stop':
            name = None
        elif r[1] == 'try' and name:
            out[name][1] += 1
    return out


def main():
    what, *rest = sys.argv[1:] or ['']
    if what == 'start' and rest:
        add('start', ' '.join(rest))
    elif what == 'stop':
        add('stop', *rest)
    elif what == 'check' and rest:
        path, *more = rest
        words = [path] + (['--diff'] if more and not more[0].startswith('-') else []) + more
        add('try', ' '.join(rest))
        sys.exit(subprocess.run([sys.executable, str(ROOT / 'tools' / 'check.py'), *words]).returncode)
    elif what == 'list':
        for name, (s, n, word, first) in totals(read()).items():
            print(f'{first[5:16]} {s / 60:7.1f} min {n:4} tries  {word:8} {name}')
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()

"""Exploratory filter for sweep. Only normal, unmodified builds can supply scores."""

import itertools
import re
from concurrent.futures import ThreadPoolExecutor

import compile as cc
from compare import MATCHED


class Method:
    """Recognize ordinary out-of-line definitions in this tree, not arbitrary C++."""

    def __init__(self, source, header, name):
        parts = re.match(rb"\?(\w+)@(\w+)@@", name.encode())
        if not parts:
            raise ValueError("packing requires an ordinary member function")
        method, owner = parts.groups()
        self.qualified = owner + b"::" + method + b"("
        self.owner = owner
        definitions = list(re.finditer(
            rb"^[^\n;{}]*?" + re.escape(self.qualified) + rb"[^;{}]*?\)\s*(?:const\s*)?\{.*?^\}",
            source, re.M | re.S,
        ))
        classes = list(re.finditer(rb"^(?:class|struct)\s+" + owner + rb"\b[^;{}]*\{", header, re.M))
        if len(definitions) != 1 or len(classes) != 1 or b"SweepTrial" in source + header:
            raise ValueError("expected one simple definition, one class and no SweepTrial names")
        definition = definitions[0]
        self.before = source[:definition.start()]
        self.after = source[definition.end():]
        self.signature = definition[0].split(b"{", 1)[0].rstrip()
        self.header = header
        self.at = classes[0].end()
        self.source = source

    def group(self, sources):
        bodies, prototypes = [], []
        for index, data in enumerate(sources):
            body = data[len(self.before):len(data) - len(self.after)]
            if (not data.startswith(self.before) or not data.endswith(self.after)
                    or body.split(b"{", 1)[0].rstrip() != self.signature
                    or not body.endswith(b"}") or b"SweepTrial" in body):
                raise ValueError("packed trials may only change the target body")
            new = b"SweepTrial%d(" % index
            prototypes.append(self.signature.replace(self.qualified, new, 1) + b";")
            bodies.append(body.replace(self.qualified, self.owner + b"::" + new, 1))
        header = self.header[:self.at] + b"\n" + b"\n".join(prototypes) + b"\n" + self.header[self.at:]
        data = self.source[:len(self.source) - len(self.after)] + b"\n" + b"\n".join(bodies) + self.after
        return data, header

    def screen(self, comparison, target, count):
        if comparison is None:
            return None
        copies = {}
        for v in comparison.verdicts:
            m = re.match(rb"\?SweepTrial(\d+)@" + self.owner + rb"@@", v.name.encode())
            if m:
                copies[int(m[1])] = v.ours
        # The first copy is the original body. In particular, secondary bases
        # and inlining can make a renamed method unsuitable for this search.
        if set(copies) != set(range(count)) or copies[0].data != target.ours.data:
            return None
        keep = []
        for i in range(count):
            f = copies[i]
            comparison.code_twin[f.section.number] = [(f, target.theirs)]
            state = comparison._function(f, target.theirs).state
            if not i and state != target.state:
                return None
            if i and state == MATCHED:
                keep.append(i - 1)
        return keep


def shortlist(todo, source, header, target, compile_group, size, jobs, stats):
    """Return the baseline and likely matches, or every trial in an unreliable group."""
    method = Method(source, header, target.name)
    yield next(todo)

    def screen(group):
        data, changed = method.group([source] + [x[1] for x in group])
        if (cc.included(data) != cc.included(source) or cc.included(changed) != cc.included(header)
                or cc.forbidden_in(data) or cc.forbidden_in(changed)):
            raise ValueError("unsupported packed input")
        return method.screen(compile_group(data, changed), target, len(group) + 1)

    groups = iter(lambda: list(itertools.islice(todo, size)), [])
    with ThreadPoolExecutor(jobs) as pool:
        while batches := list(itertools.islice(groups, jobs)):
            # All groups end before the first choice goes out: the caller compiles those itself,
            # and both at once would run twice as many compilers as --jobs allows.
            for group, ids in zip(batches, list(pool.map(screen, batches))):
                stats["packed_builds"] += 1
                stats["screened"] += len(group)
                if ids is None:
                    stats["fallback_trials"] += len(group)
                    yield from group
                else:
                    for index in ids:
                        yield group[index]

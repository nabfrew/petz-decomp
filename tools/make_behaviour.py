"""Writes the headers of the 109 goals, 111 plans and 85 states out of the map (docs/classes/): their
classes differ only in the name, so each is one line with the macro of Goal.h, Plan.h or State.h.

    python tools/make_behaviour.py            writes include/Goals.h, include/Plans.h, include/States.h
    python tools/make_behaviour.py --check    says whether they are as the map has them

A class with anything of its own does not fit the macro: it is written out in OWN below, and a class
with functions or a size that fit neither the macro nor OWN is an error.
"""
import argparse
import csv
import re
import sys

from pecoff import ROOT

BASES = {'Goal': ('Goals.h', 'GOAL', 44, 'Filter Execute Clone c_goalName'),
         'Plan': ('Plans.h', 'PLAN', 24, 'Execute Clone'),
         'State': ('States.h', 'STATE', 20, 'Execute Clone')}
TITLE = {'Goal': 'All goals of the game', 'Plan': 'All plans of the game', 'State': 'All states of the game'}
MADE = {'??_G', '??_E'}
# name: (size, functions beyond those of the macro, declaration)
OWN = {
    'PlanSwitchSprite': (28, {'GetNewToy', 'GetEdgePoint'}, """\
class PlanSwitchSprite : public Plan {
public:
	PlanSwitchSprite();
	PlanSwitchSprite(const PlanSwitchSprite &other);
	virtual ~PlanSwitchSprite() {}
	virtual void Execute(CharacterSprite &, PlanToken &);
	virtual Plan *Clone() const { return new PlanSwitchSprite(*this); }
	virtual bool GetEdgePoint(CharacterSprite &, XTPoint<int> &) const;
	virtual AlpoSprite *GetNewToy(CharacterSprite &) const;

private:
	int m_toy;	// 0x18  guessed name; 4 or 29, drawn once when the plan is made
};
"""),
    'PlanCatNap': (24, {'c_planName'}, """\
class PlanCatNap : public Plan {
public:
	PlanCatNap();
	PlanCatNap(const PlanCatNap &other);
	virtual ~PlanCatNap() {}
	virtual void Execute(CharacterSprite &, PlanToken &);
	virtual Plan *Clone() const { return new PlanCatNap(*this); }
	static const char *c_planName;
};
"""),
}


def table(name):
    with open(ROOT / 'docs' / 'classes' / name, encoding='utf-8', newline='') as f:
        return list(csv.DictReader(f))


# Declared before another class than the exe's order of constructors says: the type names of object 87 stand in the
# order of the declarations, nearly the alphabet's (tools/name_order.py 87). {class: the one behind it}
EARLIER = {'GoalGreetNewSpecies': 'GoalGreetPet', 'PlanWantAttention': 'PlanGetFaceToFace',
           'PlanNaughtyHideAllToys': 'PlanNewbornCrawl', 'PlanNaughtyMakeAMess': 'PlanNewbornCrawl',
           'PlanNaughtyMetascript': 'PlanNewbornCrawl'}


def families():
    """base -> [(address of the first constructor, home object, class)], in the order of the exe."""
    base = {r['class']: r['base'] for r in table('bases.csv') if r['order'] == '0'}
    info = {r['class']: r for r in table('classes.csv')}
    functions = {}
    for r in table('functions.csv'):
        functions.setdefault(r['class'], []).append(r)
    out = {b: [] for b in BASES}
    for cls, b in base.items():
        if b not in BASES:
            continue
        size, extra = BASES[b][2], set()
        if cls in OWN:
            size, extra, _ = OWN[cls]
        names = {re.match(r'\?(\w+)@', r['name']).group(1) for r in functions[cls]
                 if not r['name'].startswith('??')}
        if names != set(BASES[b][3].split()) | extra or int(info[cls]['size']) != size:
            raise SystemExit(f'{cls} does not fit the macro: {sorted(names)}, {info[cls]["size"]} bytes')
        starts = [int(r['address'], 16) for r in functions[cls] if r['name'].startswith('??0')]
        out[b].append((min(starts), info[cls]['home_obj'], cls))
    out = {b: sorted(v) for b, v in out.items()}
    for l in out.values():
        for row in [r for r in l if r[2] in EARLIER]:
            l.remove(row)
            at = next(i for i, r in enumerate(l) if r[2] == EARLIER[row[2]])
            l.insert(at, (row[0], l[at][1], row[2]))  # under the heading of its neighbour
    return out


def text(base, classes):
    file, macro, _, _ = BASES[base]
    guard = file.upper().replace('.', '_')
    out = [f'// {TITLE[base]}, in the order of the exe, by the object that holds most of them. Names of the classes true,',
           '// that they share a header is guessed. Made by tools/make_behaviour.py: change it there.',
           f'#ifndef {guard}', f'#define {guard}', '', f'#include "{base}.h"']
    home = None
    for _, obj, cls in classes:
        if obj != home:
            out += ['', f'// object {obj}']
            home = obj
        out.append(OWN[cls][2].rstrip('\n') if cls in OWN else f'{macro}({cls});')
    return '\n'.join(out + ['', '#endif', ''])


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--check', action='store_true')
    a = p.parse_args()
    bad = 0
    for base, classes in families().items():
        path = ROOT / 'include' / BASES[base][0]
        new = text(base, classes)
        if a.check:
            same = path.exists() and path.read_text(encoding='utf-8') == new
            bad += not same
            print(f'{path.name}: {len(classes)} classes, {"as in the map" if same else "NOT as in the map"}')
        else:
            path.write_text(new, encoding='utf-8', newline='\n')
            print(f'{path.name}: {len(classes)} classes')
    return bad


if __name__ == '__main__':
    sys.exit(main())

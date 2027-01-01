"""Make docs/calls/ again from the player's game files, and the large lists in build/calls/ (not committed).
About 20 seconds, one process.

    python tools/make_calls.py                  write
    python tools/make_calls.py --check          only compare with what is there; exit 1 on a difference
    python tools/make_calls.py --fit FILE.csv   weights that fit real times best. The file needs the columns
                                                `name` or `addr`, and `minutes`; prints, changes nothing

What the files hold: docs/calls.md. The order of work: docs/order.md, whose table is made here, too.
"""
import argparse
import collections
import csv
import math
import sys

import families
import flow
import mangled
import order
from make_map import as_csv, ranges, x
from kept import kept
from objbytes import find_fields
from original import original
from pecoff import ROOT, Image, game_dir, section_records

OUT = 'docs/calls/'
USUAL_LINE = 19  # bytes per source line, the median of all functions with four lines or more
COUNTED = ('instrs', 'branches', 'loops', 'jump_tables', 'fp', 'strings', 'stack', 'unwind', 'tries')
BEGIN, END = '<!-- made by tools/make_calls.py: begin -->', '<!-- made by tools/make_calls.py: end -->'

# The decompressing half of the JPEG library 6b, file by file: function names as generally known,
# written down from memory; no source was at hand. '-' marks those only in the file under a condition.
JPEG = {
    8: 'jcomapi: jpeg_abort jpeg_destroy jpeg_alloc_quant_table jpeg_alloc_huff_table',
    9: 'jdapimin: jpeg_CreateDecompress jpeg_destroy_decompress jpeg_abort_decompress default_decompress_parms '
       'jpeg_read_header jpeg_consume_input jpeg_input_complete jpeg_has_multiple_scans jpeg_finish_decompress',
    10: 'jdapistd: jpeg_start_decompress output_pass_setup jpeg_read_scanlines jpeg_read_raw_data jpeg_start_output '
        'jpeg_finish_output',
    11: 'jdatasrc: init_source fill_input_buffer skip_input_data term_source jpeg_stdio_src',
    12: 'jdcoefct: start_iMCU_row start_input_pass start_output_pass decompress_onepass dummy_consume_data consume_data '
        'decompress_data smoothing_ok decompress_smooth_data jinit_d_coef_controller',
    13: 'jdcolor: build_ycc_rgb_table ycc_rgb_convert null_convert grayscale_convert gray_rgb_convert ycck_cmyk_convert '
        'start_pass_dcolor jinit_color_deconverter',
    14: 'jddctmgr: start_pass jinit_inverse_dct',
    15: 'jdhuff: start_pass_huff_decoder jpeg_make_d_derived_tbl jpeg_fill_bit_buffer jpeg_huff_decode process_restart '
        'decode_mcu jinit_huff_decoder',
    16: 'jdinput: initial_setup per_scan_setup latch_quant_tables start_input_pass finish_input_pass consume_markers '
        'reset_input_controller jinit_input_controller',
    17: 'jdmainct: alloc_funny_pointers make_funny_pointers set_wraparound_pointers set_bottom_pointers start_pass_main '
        'process_data_simple_main process_data_context_main process_data_crank_post jinit_d_main_controller',
    18: 'jdmarker: get_soi get_sof get_sos -get_dac get_dht get_dqt get_dri examine_app0 examine_app14 get_interesting_appn '
        'save_marker skip_variable next_marker first_marker read_markers read_restart_marker jpeg_resync_to_restart '
        'reset_marker_reader jinit_marker_reader jpeg_save_markers jpeg_set_marker_processor',
    19: 'jdmaster: use_merged_upsample jpeg_calc_output_dimensions prepare_range_limit_table master_selection '
        'prepare_for_output_pass finish_output_pass jpeg_new_colormap jinit_master_decompress',
    20: 'jdmerge: build_ycc_rgb_table start_pass_merged_upsample merged_2v_upsample merged_1v_upsample h2v1_merged_upsample '
        'h2v2_merged_upsample jinit_merged_upsampler',
    21: 'jdphuff: start_pass_phuff_decoder process_restart decode_mcu_DC_first decode_mcu_AC_first decode_mcu_DC_refine '
        'decode_mcu_AC_refine jinit_phuff_decoder',
    22: 'jdpostct: start_pass_dpost post_process_1pass post_process_prepass post_process_2pass jinit_d_post_controller',
    23: 'jdsample: start_pass_upsample sep_upsample fullsize_upsample noop_upsample int_upsample h2v1_upsample h2v2_upsample '
        'h2v1_fancy_upsample h2v2_fancy_upsample jinit_upsampler',
    24: 'jerror: error_exit output_message emit_message format_message reset_error_mgr jpeg_std_error',
    25: 'jidctflt: jpeg_idct_float', 26: 'jidctfst: jpeg_idct_ifast', 27: 'jidctint: jpeg_idct_islow',
    28: 'jidctred: jpeg_idct_4x4 jpeg_idct_2x2 jpeg_idct_1x1',
    29: 'jmemmgr: -print_mem_stats out_of_memory alloc_small alloc_large alloc_sarray alloc_barray request_virt_sarray '
        'request_virt_barray realize_virt_arrays do_sarray_io do_barray_io access_virt_sarray access_virt_barray free_pool '
        'self_destruct jinit_memory_mgr',
    30: 'jmemnobs: jpeg_get_small jpeg_free_small jpeg_get_large jpeg_free_large jpeg_mem_available jpeg_open_backing_store '
        'jpeg_mem_init jpeg_mem_term',
    31: 'jquant1: select_ncolors output_value largest_input_value create_colormap create_colorindex make_odither_array '
        'create_odither_tables color_quantize color_quantize3 quantize_ord_dither quantize3_ord_dither quantize_fs_dither '
        'alloc_fs_workspace start_pass_1_quant finish_pass_1_quant new_color_map_1_quant jinit_1pass_quantizer',
    32: 'jquant2: prescan_quantize find_biggest_color_pop find_biggest_volume update_box median_cut compute_color '
        'select_colors find_nearby_colors find_best_colors fill_inverse_cmap pass2_no_dither pass2_fs_dither init_error_limit '
        'finish_pass1 finish_pass2 start_pass_2_quant new_color_map_2_quant jinit_2pass_quantizer',
    33: 'jutils: jdiv_round_up jround_up jcopy_sample_rows jcopy_block_row jzero_far'}


def weights():
    with open(ROOT / 'tools' / 'effort_weights.csv', newline='') as h:
        return {r['name']: float(r['weight']) for r in csv.DictReader(h)}


class Work:
    """Everything the tables are made from."""
    def __init__(self, o):
        self.a = kept('analysis', lambda: flow.analyse(o))
        self.o = self.a.o  # its own copy: the functions in both are the same ones
        self.items = [f for f in o.functions if f.obj and f.kind in ('record', 'made')]
        bad = flow.missed(self.a, self.items)
        if bad:
            raise ValueError(f'{len(bad)} functions with calls or data missed: ' + '; '.join(bad[:5]))
        if self.a.balance['wrong'] > 10:
            raise ValueError(f'the stack is wrong at {self.a.balance["wrong"]} returns: virtual calls lead to wrong functions')
        self.families = families.find(self.items, self.a.facts)
        self.joined = families.joined(self.items, self.families)
        self.of = {level: {f.rva: i for i, fs in t.items() for f in fs}
                   for level, t in {**self.families, 'joined': self.joined}.items()}
        self.w = weights()
        self.features = {f.rva: self._features(f) for f in self.items}
        self.alone = {r: sum(self.w[k] * v for k, v in q.items() if k in self.w) for r, q in self.features.items()}
        self.by_obj = collections.defaultdict(list)
        for f in self.items:
            self.by_obj[f.obj].append(f)
        with open(ROOT / 'docs' / 'map' / 'objects.csv', newline='') as h:
            self.files = {int(r['obj']): (r['run'], r['file'] or '?') for r in csv.DictReader(h)}
        self.needs = order.Needs(self.a, self.items)
        first = self.points(self.items)
        self.plan = order.schedule(self.needs, order.pieces(self.needs, self.by_obj, lambda f: first[f.rva],
                                                            {o: r for o, (r, _) in self.files.items()}))
        bad = order.conflicts(self.needs, self.plan)
        if bad:
            raise ValueError('the plan breaks its own rules: ' + '; '.join(bad))
        done = sorted(f.rva for p in self.plan for f in p.functions)
        if done != [f.rva for f in self.items]:
            raise ValueError('the plan does not hold every function once')
        self.final = self.points([f for p in self.plan for f in p.functions])
        self.piece = {f.rva: p for p in self.plan for f in p.functions}

    def _features(self, f):
        k = self.a.facts[f.rva]
        n = mangled.parse(f.name)
        lines = f.record.aux.lines if f.record else 0
        q = {c: k.feats[c] for c in COUNTED}
        q['base'] = 1
        q['nlogn'] = q['instrs'] * math.log2(q['instrs'] + 1)
        q['locals'] = math.log2(1 + q['stack'] / 4)
        q['callees'] = len({t for what, t in k.calls if what in ('call', 'jump', 'import', 'pointer')}) + len(k.virtual)
        q['inlined'] = len(k.tables_set - {n.scope if n else ''})
        q['excess'] = max(0, f.size - USUAL_LINE * lines) if lines else 0
        return q

    def points(self, sequence):
        """Cost of each function when done in that order: copies of what is done cost less."""
        seen = {level: set() for level in families.LEVELS}
        out = {}
        for f in sequence:
            factor = 1
            for level in reversed(families.LEVELS):
                i = self.of[level].get(f.rva)
                if i in seen[level]:
                    factor = self.w['copy_' + level]
                if i is not None:
                    seen[level].add(i)
            out[f.rva] = max(self.alone[f.rva] * factor, min(self.alone[f.rva], 0.2))
        return out

    # -- names

    def label(self, rva):
        names = self.o.names.at.get(rva)
        return names[0].name if names else x(self.o.image.base + rva)


def functions_table(w):
    b = w.o.image.base
    rows = []
    for f in w.items:
        q = w.features[f.rva]
        lines = f.record.aux.lines if f.record else ''
        rows.append([x(b + f.rva), f.obj, f.kind, f.size, lines, f'{f.size / lines:.0f}' if lines else '',
                     *(q[c] for c in COUNTED), q['callees'], q['inlined'], q['excess'], f'{w.alone[f.rva]:.1f}',
                     f'{w.final[f.rva]:.1f}', *(x(b + i) if (i := w.of[v].get(f.rva)) is not None else '' for v in families.LEVELS),
                     w.piece[f.rva].wave, f.name])
    return ('addr obj kind size lines line_bytes'.split() + list(COUNTED) +
            'callees inlined excess points_alone points equal masked shape kin wave name'.split()), rows


def edges_table(w):
    b, rows = w.o.image.base, []
    for f in w.a.functions:
        k = w.a.facts[f.rva]
        for (what, t), n in sorted(k.calls.items()):
            if 'import' in what:
                name = w.a.import_name[t]
            elif what in ('call', 'jump', 'address', 'unwind', 'pointer'):
                name = w.label(t)
            else:
                name, t = (f'slot {t // 4}' if what == 'unknown table' else ''), 0
            g = w.o.by_rva.get(t)
            rows.append([x(b + f.rva), f.obj, what, x(b + t) if t else '', g.obj if g else '', n, name])
        for (c, off, slot, how), n in sorted(k.virtual.items()):
            own, every = w.a.classes.targets(c, off, slot)
            g = w.o.by_rva.get(own)
            rows.append([x(b + f.rva), f.obj, 'virtual', x(b + own) if own else '', g.obj if g and own else '', n,
                         f'{c}+{off} slot {slot} {how}, {len(every)} possible: {w.label(own) if own else "?"}'])
    return 'function obj kind target target_obj times name'.split(), rows


def data_table(w):
    b, rows = w.o.image.base, []
    owner = {r[0]: r[4] for v in w.o.data_of.values() for r in v}
    for f in w.a.functions:
        for (t, how), n in sorted(w.a.facts[f.rva].data.items()):
            rows.append([x(b + f.rva), f.obj, how, x(b + t), owner.get(t, ''), n, w.label(t)])
    return 'function obj use data data_obj times name'.split(), rows


def targets_table(w):
    """Every slot of a virtual table that is called through, with all functions it can reach."""
    b, uses = w.o.image.base, collections.Counter()
    for f in w.items:
        for (c, off, slot, _), n in w.a.facts[f.rva].virtual.items():
            uses[c, off, slot] += n
    rows = []
    for (c, off, slot), n in sorted(uses.items()):
        own, every = w.a.classes.targets(c, off, slot)
        for t in sorted(every) or [None]:
            rows.append([c, off, slot, n, len(every), 'own' if t == own and t else 'derived' if t else 'outside the exe',
                         x(b + t) if t else '', w.label(t) if t else ''])
    return 'class offset slot calls possible which target name'.split(), rows


def virtual_table(w):
    """Slots called, one row each: for diffs."""
    b = w.o.image.base
    uses, objs = collections.defaultdict(collections.Counter), collections.defaultdict(set)
    for f in w.items:
        for (c, off, slot, how), n in w.a.facts[f.rva].virtual.items():
            uses[c, off, slot][how] += n
            objs[c, off, slot].add(f.obj)
    rows = []
    for (c, off, slot), n in sorted(uses.items()):
        own, every = w.a.classes.targets(c, off, slot)
        rows.append([c, off, slot, n['declared'], n['inferred'], len(objs[c, off, slot]), len(every),
                     x(b + own) if own else '', w.label(own) if own else ''])
    return 'class offset slot calls_declared calls_inferred objects possible target name'.split(), rows


def members_table(w):
    b = w.o.image.base
    return 'function obj class offset times type_if_known'.split(), [
        [x(b + f.rva), f.obj, c, off, n, w.a.fields.get((c, off), '')]
        for f in w.items for (c, off), n in sorted(w.a.facts[f.rva].members.items())]


def links_table(w):
    """Object to object: ordinary functions called, global data used."""
    owner = {r[0]: r[4] for v in w.o.data_of.values() for r in v}
    links = collections.defaultdict(lambda: [set(), 0, set(), set()])
    for f in w.items:
        k = w.a.facts[f.rva]
        for (what, t), n in k.calls.items():
            g = w.o.by_rva.get(t) if what in ('call', 'jump', 'address', 'unwind') else None
            if g and g.obj and g.obj != f.obj:
                e = links[f.obj, g.obj]
                if g.record and g.record.aux.selection == 1:
                    e[0].add(t)
                    e[1] += n
                else:
                    e[3].add(t)
        for (t, _), n in k.data.items():
            to = owner.get(t)
            if to and to != f.obj and not w.label(t).startswith(('??_', '__real', '$')):
                links[f.obj, to][2].add(t)
    return 'obj needs functions calls data shared_functions'.split(), [
        [i, j, len(e[0]), e[1], len(e[2]), len(e[3])] for (i, j), e in sorted(links.items())]


def needs_table(w):
    """Object and header: what it takes from it. `need`: full = the layout, name = a declaration is enough."""
    n, rows = w.needs, []
    for ob in sorted(n.use):
        for h, u in sorted(n.use[ob].items()):
            full = n.full(u)
            rows.append([ob, h, 'full' if full else 'name', 'system' if h in n.system else 'hub' if h in n.hubs else
                         'own' if n.home.get(h) == ob else 'other' if h in n.home else 'no home',
                         *(len(u[k]) for k in n.KINDS)])
    return 'obj header need where own inline calls virtual members tables named'.split(), rows


def headers_table(w):
    n = w.needs
    settled = {h: p.wave for p in w.plan for h in p.unlocks or ()}
    rows = []
    members = collections.defaultdict(set)
    for ob in n.use:
        for h, u in n.use[ob].items():
            members[h] |= u['members']
    for h in sorted(n.objects):
        rows.append([h, 'yes' if h in n.hubs else '', n.home.get(h, ''), len(n.objects[h]), len(members[h]),
                     settled.get(h, ''), ' '.join(sorted(n.bases.get(h, ()))), ranges(sorted(n.objects[h]))])
    return 'header hub home_obj objects_needing offsets_seen settled_in_wave bases objects'.split(), rows


def families_table(w):
    b, rows = w.o.image.base, []
    for level, t in {**w.families, 'joined': w.joined}.items():
        for i, fs in sorted(t.items()):
            size = sum(f.size for f in fs)
            rows.append([level, x(b + i), families.kind(fs, w.a.facts), len(fs), size, size - max(f.size for f in fs),
                         len({f.obj for f in fs}), ranges(sorted({f.obj for f in fs})), mangled.pretty(fs[0].name)])
    return 'level family kind functions bytes saves objects_n objects first'.split(), rows


def kinds_table(w):
    rows = []
    for level, t in {**w.families, 'joined': w.joined}.items():
        c = collections.defaultdict(lambda: [0, 0, 0, 0, 0])
        for fs in t.values():
            q = c[families.kind(fs, w.a.facts)]
            size = sum(f.size for f in fs)
            for j, v in enumerate((1, len(fs), sum(f.record is not None for f in fs), size, size - max(f.size for f in fs))):
                q[j] += v
        rows += [[level, k, *v] for k, v in sorted(c.items(), key=lambda e: (-e[1][4], e[0]))]
        rows.append([level, 'TOTAL', *(sum(v[j] for v in c.values()) for j in range(5))])
    return 'level kind families functions recorded bytes saves'.split(), rows


def objects_table(w):
    rows = []
    for o in w.o.objects:
        fs = w.by_obj[o.number]
        u = w.needs.use[o.number]
        need = [h for h in u if w.needs.full(u[h]) and h not in w.needs.system]
        copies = [f for f in fs if f.rva in w.of['joined'] and w.of['joined'][f.rva] != f.rva]
        ps = [p for p in w.plan if o.number in p.objects]
        run, file = w.files[o.number]
        rows.append([o.number, run, file, len(fs), sum(f.size for f in fs), f'{sum(w.alone[f.rva] for f in fs):.0f}',
                     f'{sum(w.final[f.rva] for f in fs):.0f}', max((f.size for f in fs), default=0), len(copies),
                     sum(f.size for f in copies), len(need), sum(h in w.needs.hubs for h in need),
                     ' '.join(sorted(h for h in need if h not in w.needs.hubs and w.needs.home.get(h) != o.number)),
                     ' '.join(sorted(h for h, ob in w.needs.home.items() if ob == o.number)),
                     ranges(sorted({p.wave for p in ps})), ranges(sorted({p.number for p in ps}))])
    return ('obj run file functions bytes points_alone points longest copies copy_bytes headers_needed hubs_needed '
            'other_headers own_headers waves pieces').split(), rows


def pieces_table(w):
    rows = []
    for p in w.plan:
        rows.append([p.wave, p.number, ranges(p.objects), f'{p.part}/{p.parts}', len(p.functions), p.bytes,
                     f'{sum(w.final[f.rva] for f in p.functions):.0f}', x(w.o.image.base + p.functions[0].rva) if p.functions else '',
                     ' '.join(p.open), ' '.join(p.unlocks or ()), len(p.functions) and max(f.size for f in p.functions)])
    return 'wave piece objects part functions bytes points first open_headers settles longest'.split(), rows


def imports_table(w):
    n, objs = collections.Counter(), collections.defaultdict(set)
    for f in w.items:
        for (what, t), k in w.a.facts[f.rva].calls.items():
            if 'import' in what:
                n[t] += k
                objs[t].add(f.obj)
    for u in w.o.objects:  # static initialisers use some, too
        for f in u.functions:
            if f.kind == 'init':
                for (what, t), k in w.a.facts[f.rva].calls.items():
                    if 'import' in what:
                        n[t] += k
                        objs[t].add(f.obj)
    return 'dll name calls objects_n'.split(), sorted(
        [dll, w.a.import_name[a], n[a], len(objs[a])] for a, (dll, _) in w.o.iat.items())


def callers(w):
    out = collections.defaultdict(set)
    for f in w.a.functions:
        for what, t in w.a.facts[f.rva].calls:
            if what in ('call', 'jump', 'address', 'unwind'):
                out[t].add(f.rva)
    return out


def jpeg_table(w):
    rows, inv = [], callers(w)
    for ob, text in JPEG.items():
        file, names = text.split(': ')
        here = {mangled.parse(f.name).base: f for f in w.by_obj[ob]}
        for name in names.split():
            f = here.pop(name.lstrip('-'), None)
            if f is None:
                rows.append([ob, file, name.lstrip('-'), 'only under a condition' if name[0] == '-' else 'expanded in place or left out',
                             '', '', '', '', ''])
                continue
            out = sorted({w.label(t) if 'import' not in k else w.a.import_name[t] for k, t in w.a.facts[f.rva].calls
                          if k == 'import' or k == 'call' and not (t in w.o.by_rva and w.o.by_rva[t].obj in order.JPEG)})
            inside = [c for c in inv[f.rva] if w.o.by_rva[c].obj in order.JPEG]
            rows.append([ob, file, name, 'here', f.size, f.record.aux.lines, len(inv[f.rva]), len(inv[f.rva]) - len(inside),
                         ' '.join(out)])
        rows += [[ob, file, n, 'NOT IN 6b', f.size, f.record.aux.lines, len(inv[f.rva]), '', ''] for n, f in here.items()]
    return 'obj file function state size lines used_by used_by_game calls_outside_the_library'.split(), rows


def runtime_table(w):
    inv = callers(w)
    return 'addr size used_by name'.split(), [
        [x(w.o.image.base + f.rva), f.size, len(inv[f.rva]), f.name] for f in w.a.functions if f.kind == 'crt']


# -- the DLLs

def module_functions(p):
    """[(name, size, length, lines, relocs, checksum, masked, shape)] of one file's recorded functions."""
    im = Image(p)
    syms = im.symbols()
    names = {}
    for s in syms:
        if s.section == 1 and s.name != '.text':
            names.setdefault(s.value, s.name)
    relocs, out = im.relocs(), []
    for r in section_records(syms):
        code = im.read(r.value, r.aux.length)
        fields, table = find_fields(code, r.value, relocs, im.base)
        size = len(code.rstrip(b'\x90\xcc'))
        blank = bytearray(code[:size])
        for f in fields:
            blank[f.offset:f.offset + 4] = bytes(4)
        out.append((names.get(r.value, ''), size, r.aux.length, r.aux.lines, r.aux.relocs, r.aux.checksum,
                    bytes(blank), tuple(flow.shape(flow.decode(code, min(table, size))))))
    return out


def dll_tables(w, root):
    """One row for each distinct DLL, and one for each group of equal functions with a DLL in it."""
    by_sum, by_masked, by_shape = {}, {}, {}
    for f in w.items:
        k = w.a.facts[f.rva]
        if f.record:
            by_sum.setdefault((f.record.aux.checksum, f.record.aux.length, f.record.aux.relocs), f)
        by_masked.setdefault(k.masked, f)
        by_shape.setdefault(tuple(k.shape), f)
    with open(ROOT / 'docs' / 'map' / 'modules.csv', newline='') as h:
        files = [r['file'] for r in csv.DictReader(h) if not r['file'].lower().endswith('.exe')]
    of_file = kept('dll_functions', lambda: {n: module_functions(root / n) for n in files}, also=(str(root), files))
    seen = collections.defaultdict(list)
    rows = []
    for name, fs in of_file.items():
        c = collections.Counter()
        for fn, size, length, lines, relocs, crc, masked, shape in fs:
            how = ('exe equal' if (crc, length, relocs) in by_sum else 'exe masked' if masked in by_masked else
                   'dll masked' if masked in seen else 'exe shape' if shape in by_shape else 'new')
            c[how] += 1
            c[how + ' bytes'] += size
            seen[masked].append((name, fn, size, lines, crc, length, relocs, shape))
        rows.append([name, len(fs), sum(f[1] for f in fs), *(c[k + s] for k in
                     ('exe equal', 'exe masked', 'dll masked', 'exe shape', 'new') for s in ('', ' bytes'))])
    groups = []
    for masked, ms in seen.items():
        e = by_sum.get(ms[0][4:7]) or by_masked.get(masked)
        if len(ms) > 1 or e:
            level = 'equal' if e and ms[0][4:7] in by_sum else 'masked' if e else ''
            size = ms[0][2]
            groups.append([len(ms), len({m[0] for m in ms}), size, size * len(ms), len({m[4] for m in ms}), level,
                           x(w.o.image.base + e.rva) if e else '', '%08x' % ms[0][4], mangled.pretty(ms[0][1]), e.name if e else ms[0][1]])
    groups.sort(key=lambda g: (-g[3], g[7]))
    shapes = collections.Counter()
    for ms in seen.values():
        for m in ms:
            shapes[m[7]] += 1
    total = {'distinct after blanking': (len(seen), sum(v[0][2] for v in seen.values())),
             'distinct shapes': (len(shapes), '')}
    head = 'file functions bytes'.split() + [k + s for k in ('exe_equal', 'exe_masked', 'other_dll', 'exe_shape', 'new')
                                             for s in ('', '_bytes')]
    return (head, rows), ('functions files size bytes different_checksums in_exe exe_addr checksum example name'.split(), groups), total


# -- summary and the table in order.md

def summary_table(w, dll, dll_total):
    rows = []

    def add(what, n, size=''):
        rows.append([what, n, size])
    c, v = collections.Counter(), collections.Counter()
    for f in w.items:
        for (what, _), n in w.a.facts[f.rva].calls.items():
            c[what] += n
        for (cl, off, slot, how), n in w.a.facts[f.rva].virtual.items():
            every = w.a.classes.targets(cl, off, slot)[1]
            v[how if every else 'outside'] += n
            v['one target'] += n * (len(every) == 1)
    add('functions looked at', len(w.items), sum(f.size for f in w.items))
    for k in ('call', 'jump', 'import', 'pointer', 'address', 'unwind', 'unwind import'):
        add('calls: ' + k, c[k])
    add('calls: virtual, class known from names', v['declared'])
    add('calls: virtual, class inferred from other uses', v['inferred'])
    add('calls: virtual, of these with one possible target', v['one target'])
    add('calls: virtual, DirectX interfaces', v['outside'])
    add('calls: through some table, class not known', c['unknown table'])
    add('calls: through a pointer in a structure', c['member pointer'])
    add('calls: not known', c['unknown'])
    for k in ('right', 'wrong', 'lost'):
        add(f'returns with the stack {k}', w.a.balance[k])
    add('members seen (class and offset)', len({m for f in w.items for m in w.a.facts[f.rva].members}))
    add('members with a class inferred', len(w.a.fields))
    add('points, everything alone', round(sum(w.alone.values())))
    add('points, copies counted less', round(sum(w.final.values())))
    add('headers', len(w.needs.objects))
    add('headers prepared before (hubs)', len(w.needs.hubs))
    add('pieces', len(w.plan))
    add('waves', max(p.wave for p in w.plan))
    d = dll[1]
    add('DLL functions', sum(r[1] for r in d), sum(r[2] for r in d))
    for i, k in enumerate(('equal to one in the exe', 'equal but for names to one in the exe', 'equal but for names to one in an earlier DLL',
                           'of the shape of one in the exe', 'new')):
        add('DLL functions ' + k, sum(r[3 + 2 * i] for r in d), sum(r[4 + 2 * i] for r in d))
    for k, (n, size) in dll_total.items():
        add('DLL functions ' + k, n, size)
    return 'what number bytes'.split(), rows


def waves_text(w):
    settled, out = set(), []
    left = {ob: {h for h, obs in w.needs.objects.items() if ob in obs and w.needs.home.get(h, ob) != ob}
            for ob in w.by_obj}
    done = 0
    total = sum(p.bytes for p in w.plan)
    free = {ob for ob in left if not left[ob]}
    seen = set()
    for wave in range(1, max(p.wave for p in w.plan) + 1):
        ps = [p for p in w.plan if p.wave == wave]
        out.append(f'### Wave {wave}')
        for p in ps:
            names = [w.files[ob][1] for ob in p.objects]
            text = f'objects {ranges(p.objects)}' if len(p.objects) > 1 else f'object {p.objects[0]}'
            text += f' ({w.files[p.objects[0]][0]}: {", ".join(n for n in names if n != "?") or "names unknown"})' if len(names) < 12 else ' (constants only)'
            if p.parts > 1:
                text += f', part {p.part} of {p.parts} from {x(w.o.image.base + p.functions[0].rva)}'
            text += f'; {len(p.functions)} functions, {p.bytes:,} bytes, {sum(w.final[f.rva] for f in p.functions):.0f} points'
            if p.open:
                text += f'; opens {", ".join(p.open[:4])}' + (f' and {len(p.open) - 4} more' if len(p.open) > 4 else '')
            out.append(f'- **{p.number}** {text}')
        new = sorted({h for p in ps for h in p.unlocks or ()})
        settled |= set(new)
        now = {ob for ob in left if left[ob] <= settled | {h for h in w.needs.hubs if h not in w.needs.home}} - free
        free |= now
        ids = {w.of['joined'][f.rva] for p in ps for f in p.functions if f.rva in w.of['joined']} - seen
        seen |= ids
        more = [f for i in ids for f in w.joined[i] if w.piece[f.rva].wave > wave]
        done += sum(p.bytes for p in ps)
        line = f'Unlocks: {len(new)} headers' + (f' ({", ".join(new[:6])}{", ..." if len(new) > 6 else ""})' if new else '')
        if more:
            line += f'; the first of families with {len(more)} later functions, {sum(f.size for f in more):,} bytes'
        if now:
            line += f'; objects with everything they need settled: {ranges(sorted(now))}'
        out += [line + f'. Done so far: {100 * done / total:.0f} % of the bytes.', '']
    return '\n'.join(out).rstrip()


def with_table(text, table):
    a, b = text.index(BEGIN) + len(BEGIN), text.index(END)
    return text[:a] + '\n' + table + '\n' + text[b:]


def make(root):
    w = Work(original())
    t = {n: f(w) for n, f in {
        'functions': functions_table, 'virtual': virtual_table, 'object_links': links_table, 'object_headers': needs_table,
        'headers': headers_table, 'families': families_table, 'family_kinds': kinds_table, 'objects': objects_table,
        'pieces': pieces_table, 'imports': imports_table, 'jpeg': jpeg_table, 'runtime': runtime_table}.items()}
    t['dlls'], t['dll_families'], total = dll_tables(w, root)
    t['summary'] = summary_table(w, t['dlls'], total)
    out = {OUT + n + '.csv': as_csv(v) for n, v in t.items()}
    for n, f in {'edges': edges_table, 'data': data_table, 'targets': targets_table, 'members': members_table}.items():
        out[f'build/calls/{n}.csv'] = as_csv(f(w))
    p = ROOT / 'docs' / 'order.md'
    if p.is_file():
        out['docs/order.md'] = with_table(p.read_bytes().decode().replace('\r\n', '\n'), waves_text(w))
    return w, out


def no_negatives(m):
    """Weights >= 0 that bring every row of m closest to 1, and what each row then gives."""
    import numpy as np
    scale = m.max(0)
    scale[scale == 0] = 1
    m = m / scale
    v, step = np.zeros(m.shape[1]), 1 / np.linalg.norm(m.T @ m, 2)
    for _ in range(200000):
        v = np.maximum(0, v - step * (m.T @ (m @ v - 1)))
    return v / scale, m @ v


def fit(path):
    """Weights, none negative, that bring points closest to minutes (relative error, so that long
    functions do not decide alone). Copies are left out: their factors need times of their own."""
    import numpy as np
    w = Work(original())
    base, at = w.o.image.base, {f.name: f.rva for f in w.items}
    rows, minutes = [], []
    names = [k for k in w.w if not k.startswith('copy_')]
    with open(path, newline='') as h:
        for r in csv.DictReader(h):
            a = int(r['addr'], 16) - base if r.get('addr') else at.get(r['name'])
            if a in w.features and float(r['minutes'] or 0) > 0:
                rows.append([w.features[a][k] for k in names])
                minutes.append(float(r['minutes']))
    if len(rows) < 10:
        raise SystemExit(f'only {len(rows)} usable rows: too few to fit')
    y = np.array(minutes)
    v, share = no_negatives(np.array(rows, float) / y[:, None])
    print(f'{len(rows)} functions; mean relative error {np.abs(share - 1).mean():.0%}, with one factor for the present weights '
          f'{np.abs(present(rows, names, w.w, y) - 1).mean():.0%}')
    for k, q in zip(names, v):
        print(f'{k},{q:.4g}   (now {w.w[k]:g})')


def present(rows, names, now, y):
    import numpy as np
    p = np.array(rows, float) @ np.array([now[k] for k in names]) / y
    return p * (p.sum() / (p @ p))


def different(files, root=ROOT):
    """Names of the committed files that are not as they would be made now."""
    return [n for n, text in files.items() if not n.startswith('build/') and not (
        (root / n).is_file() and (root / n).read_bytes().replace(b'\r\n', b'\n') == text.encode())]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--fit', metavar='FILE')
    args = ap.parse_args()
    if args.fit:
        return fit(args.fit)
    _, files = make(game_dir())
    bad = different(files) if args.check else []
    for name, text in files.items():
        if args.check and not name.startswith('build/'):
            print('DIFFERENT' if name in bad else 'same     ', name)
            continue
        p = ROOT / name
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(text.encode())
        if not args.check:
            print(f'{text.count(chr(10)) - 1:7} rows  {len(text) // 1024:6} KB  {name}')
    return int(bool(bad))


if __name__ == '__main__':
    sys.exit(main())

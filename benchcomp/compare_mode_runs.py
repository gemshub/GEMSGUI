#!/usr/bin/env python3
"""compare.py <rc8 results.tsv> <baseline results.tsv> [<rc8 retest.tsv> <base retest.tsv>]: rc8 against baseline, per record and mode."""
import csv, sys
from collections import Counter, defaultdict
def load(p):
    d = {}
    for r in csv.DictReader(open(p), delimiter='\t'):
        d[(r['project'], r['kind'], r['key'].strip(), r['mode'])] = r
    return d
A, B = load(sys.argv[1]), load(sys.argv[2])
for extra, tgt in ((sys.argv[3:4], A), (sys.argv[4:5], B)):   # retests replace TIMEOUT rows
    if extra:
        for k, r in load(extra[0]).items():
            if k in tgt and tgt[k]['status'] in ('TIMEOUT', 'SKIPPED'):
                tgt[k] = r
good = lambda r: r['status'] == 'OK'
cnt = Counter(); lists = defaultdict(list)
for k in sorted(set(A) | set(B)):
    a, b = A.get(k), B.get(k)
    if a is None or b is None:
        cnt['missing in one run'] += 1; lists['missing'].append(k); continue
    sa, sb = a['status'], b['status']
    if k[1] == '-':
        cls = 'LISTFAIL same' if sa == sb else 'LISTFAIL differs'
    elif good(a) and good(b):
        try:
            ga, gb = float(a['G']), float(b['G'])
            rel = abs(ga - gb) / max(1.0, abs(gb))
        except ValueError:
            rel = 0
        cls = 'both OK, G differs > 1e-6' if rel > 1e-6 else 'both OK, same G'
        if rel > 1e-6: lists['gdiff'].append((k, a['G'], b['G'], rel))
    elif good(b) and not good(a):
        cls = 'REGRESSION (baseline OK, rc8 %s)' % sa; lists['regress'].append((k, a['status'], a['note']))
    elif good(a) and not good(b):
        cls = 'fixed by rc8 (baseline %s)' % sb; lists['fixed'].append((k, b['status'], b['note']))
    else:
        cls = 'both fail/skipped (rc8 %s, baseline %s)' % (sa, sb)
    cnt[cls] += 1
for c, n in sorted(cnt.items()): print(f'{n:7d}  {c}')
import json
json.dump({k: [list(map(str, x)) for x in v] for k, v in lists.items()}, open('compare.json', 'w'), indent=0)

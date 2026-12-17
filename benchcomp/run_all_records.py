#!/usr/bin/env python3
"""Runs every SysEq (single) and Process record of the given projects with process-run in the given modes (GEMSGUI regression check).
usage: run_all_records.py <process-run> <outdir> <modes comma list> <workers> <project dir> [<project dir> ...]
Writes <outdir>/results.tsv (one row per record x mode) and <outdir>/logs/<project>.<mode>.<n>.log for failures."""
import os, re, subprocess, sys, shutil, tempfile, time, csv
from concurrent.futures import ThreadPoolExecutor

RUN, OUT, MODES, WORKERS = shutil.which(sys.argv[1]), sys.argv[2], sys.argv[3].split(','), int(sys.argv[4])
if RUN is None: sys.exit('cannot run ' + sys.argv[1])
RUN = os.path.abspath(RUN)   # the records run in other directories
OUT = os.path.abspath(OUT); PROJECTS = [os.path.abspath(p) for p in sys.argv[5:]]
RES = os.path.dirname(os.path.realpath(RUN))
T_SYSEQ, T_PROC = 40, 300
MAX_TIMEOUTS = int(os.environ.get('RUN_ALL_MAX_TIMEOUTS', 3))
if os.environ.get('RUN_ALL_T'): T_SYSEQ, T_PROC = map(int, os.environ['RUN_ALL_T'].split(','))
ONLY = None
if os.environ.get('RUN_ALL_ONLY'):   # file of project<TAB>kind<TAB>key<TAB>mode lines: run only these
    ONLY = set(tuple(l.rstrip('\n').split('\t')) for l in open(os.environ['RUN_ALL_ONLY']))
os.makedirs(OUT + '/logs', exist_ok=True)
ENV = {k: v for k, v in os.environ.items() if k != 'CONDA_PREFIX'}


def project_keys(pdir):
    name = os.path.basename(pdir.rstrip('/'))
    f = f'{pdir}/projec.{name}.ndx'
    if not os.path.exists(f):
        return []
    b = open(f, 'rb').read()
    i = b.find(name[:8].ljust(8).encode(), 30)
    if i < 0:
        return []
    # key fields: name 10, comment 38 characters (MAXMUNAME, MAXMUGROUP)
    f1 = b[i:i + 10].decode(errors='replace').strip()
    f2 = bytes(c if 32 <= c < 127 else 0x20 for c in b[i + 10:i + 48]).decode().strip()
    return [f1 + ':' + f2 + ':']


def run(cmd, env, timeout, cwd):
    t0 = time.time()
    try:
        p = subprocess.run(cmd, env=env, cwd=cwd, capture_output=True, text=True, timeout=timeout, errors='replace')
        return p.returncode, p.stdout + p.stderr, time.time() - t0
    except subprocess.TimeoutExpired as e:
        txt = (e.stdout or b'')
        txt = txt.decode(errors='replace') if isinstance(txt, bytes) else txt
        return 124, txt + '\nTIMEOUT', time.time() - t0


def clean(s):
    return s.replace('\x00', '').rstrip()


def parse(kind, rc, txt):
    """-> (status, rows, G, note)"""
    lines = [l for l in txt.splitlines() if '[info]' not in l and 'QCoreApplication' not in l]
    err = [l for l in lines if l.startswith('error:')]
    G = ''
    rows = ''
    m = re.search(r'^syseq: pH \S+ Eh \S+ G (\S+)', txt, re.M) if kind == 'S' else re.search(r'last step: .*G (\S+),', txt)
    if m:
        G = m.group(1)
    m = re.search(r'^rows (\d+)', txt, re.M)
    if m:
        rows = m.group(1)
    if rc == 124:
        return 'TIMEOUT', rows, G, ''
    if rc != 0 or err:
        return 'FAIL', rows, G, (err[0] if err else f'exit {rc}')[:160]
    if G == '' or G.lower() in ('nan', '-nan', 'inf', '-inf'):
        return 'FAIL', rows, G, 'no finite G'
    note = ''
    m = re.search(r'status MK (\d+)', txt)
    if kind == 'P' and m and m.group(1) != '0':
        return 'BADMK', rows, G, 'MK ' + m.group(1)
    return 'OK', rows, G, note


def unit(pdir, mode, keys, prj_key):
    """one user dir copy per project and mode; the records run one after another"""
    name = os.path.basename(pdir.rstrip('/'))
    res = []
    W = tempfile.mkdtemp(prefix='pr_', dir=OUT)
    try:
        os.makedirs(W + '/projects')
        shutil.copytree(pdir, W + '/projects/' + name)
        nto = {'S': 0, 'P': 0}
        for n, (kind, key) in enumerate(keys):
            if ONLY is not None and (name, kind, clean(key).strip(), mode) not in ONLY:
                continue
            if nto[kind] >= MAX_TIMEOUTS:
                res.append((name, kind, clean(key), mode, 'SKIPPED', '0', '', '', 'after %d timeouts' % MAX_TIMEOUTS))
                continue
            env = dict(ENV)
            if kind == 'S':
                env['PROCESS_RUN_MODULE'] = 'syseq'
            cmd = [RUN, '-s', RES, '-u', W, prj_key, key, mode, W + '/o.tsv']
            rc, txt, dt = run(cmd, env, T_SYSEQ if kind == 'S' else T_PROC, W)
            st, rows, G, note = parse(kind, rc, txt)
            if st == 'TIMEOUT':
                nto[kind] += 1
            if st != 'OK':
                with open(f'{OUT}/logs/{name}.{mode}.{kind}{n}.log', 'w') as f:
                    f.write(' '.join(cmd) + '\n' + '\n'.join(l for l in txt.splitlines() if '[info]' not in l)[-6000:])
            res.append((name, kind, clean(key), mode, st, f'{dt:.1f}', rows, G, note))
    finally:
        shutil.rmtree(W, ignore_errors=True)
    with open(OUT + '/results.part.tsv', 'a') as f:
        csv.writer(f, delimiter='\t').writerows(res)
    return res


def list_keys(pdir):
    name = os.path.basename(pdir.rstrip('/'))
    pk = project_keys(pdir)
    if not pk:
        return name, None, [], 'no project record'
    W = tempfile.mkdtemp(prefix='ls_', dir=OUT)
    try:
        os.makedirs(W + '/projects')
        shutil.copytree(pdir, W + '/projects/' + name)
        env = dict(ENV, PROCESS_RUN_MODULE='list')
        rc, txt, _ = run([RUN, '-s', RES, '-u', W, pk[0], 'x', 'aia', W + '/l.tsv'], env, 120, W)
        if rc != 0 or not os.path.exists(W + '/l.tsv'):
            return name, pk[0], [], 'cannot open project: ' + ' '.join(l for l in txt.splitlines() if 'error' in l)[:150]
        keys = []
        for l in open(W + '/l.tsv', errors='replace'):
            l = l.rstrip('\n')
            if '\t' in l:
                k, key = l.split('\t', 1)
                keys.append((k, key))
        return name, pk[0], keys, ''
    finally:
        shutil.rmtree(W, ignore_errors=True)


def main():
    with ThreadPoolExecutor(WORKERS) as ex:
        listed = list(ex.map(list_keys, PROJECTS))
        jobs, skipped = [], []
        for pdir, (name, pk, keys, err) in zip(PROJECTS, listed):
            if err:
                skipped.append((name, '-', '', '-', 'LISTFAIL', '', '', '', err))
                continue
            for m in MODES:
                jobs.append(ex.submit(unit, pdir, m, keys, pk))
        rows = list(skipped)
        for j in jobs:
            rows += j.result()
    with open(OUT + '/results.tsv', 'w') as f:
        w = csv.writer(f, delimiter='\t')
        w.writerow(['project', 'kind', 'key', 'mode', 'status', 'sec', 'rows', 'G', 'note'])
        w.writerows(rows)
    from collections import Counter
    print(Counter((r[3], r[4]) for r in rows))


main()

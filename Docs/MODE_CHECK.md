# Mode check: run every project record in every solver mode, new GEMS3K/Optima against a baseline

Purpose: find out whether a GEMS3K or Optima change makes any SysEq ("single") or Process calculation of the test and library projects fail
or change, in AIA, SIA, AOP, SOP, HOP or SHP. It runs **headless** through `process-run` (no window), so it needs no display and can run
for hours. Always compare against a **baseline build**: most failures in the projects are data problems and look the same in every build.

First use: 2026-11-20, GEMS3K RC8 against the commit it branched from.

## Files

| File | What it does |
|---|---|
| `benchcomp/process_run_main.cpp` | the headless runner. Modules by `PROCESS_RUN_MODULE`: (none) Process, `syseq`, `gtdemo`, `thermofun`, **`list`** (writes the SysEq and Process keys of a project) |
| `benchcomp/run_all_records.py` | driver: runs every record of the given projects in the given modes, writes `results.tsv` |
| `benchcomp/compare_mode_runs.py` | compares two `results.tsv` files record by record and mode by mode |

## 1. Builds

Two GEMS3K builds (the one under test and the baseline) against **one** Optima, so Optima is not a variable. Nothing is installed into a conda env.

1. Optima, latest checkout, into a scratch prefix `P`:
   `cmake -S optima -B optima-b -DCMAKE_BUILD_TYPE=Release -DOPTIMA_BUILD_PYTHON=OFF -DOPTIMA_BUILD_DEMOS=OFF -DCMAKE_INSTALL_PREFIX=P`, build, install.
   Compiler: g++ of the `gems-benchmark` conda env.
2. GEMS3K under test: `CONDA_PREFIX=<thermomatch env> cmake -S <GEMS3K checkout> -B g3k-b -DCMAKE_BUILD_TYPE=Release -DUSE_OPTIMA_SOLVER=ON
   -DBUILD_TOOLS=OFF -DBUILD_SOLMOD=OFF -DBUILD_SOLMOD_PYTHON=OFF -DCMAKE_INSTALL_PREFIX=P -DCMAKE_PREFIX_PATH="P;<thermomatch env>"`; build; install.
   **`-DUSE_OPTIMA_SOLVER=ON` is required** (default OFF; `-DOptima_DIR=...` alone is ignored with a CMake warning "not used by the project").
   `CONDA_PREFIX` must be the env that has ThermoFun and spdlog 1.12.
3. Baseline GEMS3K: `git archive <commit> | tar -x -C g3k-base-src`, same configure, install to a **second** prefix `PB`
   (copy `lib/libOptima*` and `lib/cmake/Optima` there, or point `CMAKE_PREFIX_PATH` at `P` too). RC8's baseline was 7b0e675, the merge base of
   `rc8-clean` and `develop_optima`.
4. `process-run` once per GEMS3K prefix, from this repo, a fresh build dir each (never the repo `build/`):
   `BUILD_EXPORT=ON BUILD_APP=OFF BUILD_TOOLS=OFF`, `-DGEMS3K_DIR=<prefix>/lib/cmake/GEMS3K -DOptima_DIR=P/lib/cmake/Optima`,
   `-DCMAKE_PREFIX_PATH="<prefix>;P;<thermomatch env>"`,
   `-DCMAKE_CXX_FLAGS="-I<prefix>/include -I<prefix>/include/GEMS3K -DUSE_OPTIMA_SOLVER"`
   (the conda headers would win otherwise: 4.5.5 headers, 5.x library, `free(): invalid pointer` at start),
   `-DCMAKE_EXE_LINKER_FLAGS="-Wl,--allow-shlib-undefined -Wl,-rpath-link,/usr/lib/x86_64-linux-gnu"`; target `process-run`. About 5 min with `-j4`.
   Check `ldd process-run | grep -E "GEMS3K|Optima"` shows the intended prefixes.

## 2. Running

`process-run -s <dir that CONTAINS Resources> -u <user dir> <project key> <record key> <aia|sia|aop|sop|hop|shp> <out.tsv>`.
`-s` is the build's `benchcomp/` folder (it holds `Resources/`). Run on a **copy** of the project: Processes save System records into it.
Always `env -u CONDA_PREFIX`.

- **Library path.** For the build under test: `LD_LIBRARY_PATH=<conda>/lib:P/lib`. For the **baseline: `<conda>/lib` only**. A directory with the other
  `libGEMS3K.so` on `LD_LIBRARY_PATH` overrides the binary's rpath and the wrong library loads without any message.
- **Project key** is `name:comment:` from `projec.<name>.ndx`. In that file **field 1 is 10 characters wide, field 2 is 32**, e.g. `Kinetics  Mineral-Aq-Reactions`,
  `ClaySorIllClay_sorption_illite`, `AluSiOMSA MUSICAluminaSilica`. Reading field 1 as 8 characters loses every project whose name is longer
  (70 projects in the first pass of 2026-11-20).
- **Record keys** come from `PROCESS_RUN_MODULE=list`, are fixed width and are passed exactly as printed (trailing blanks included). Do not split them by whitespace
  (`Fe-HCP3wPCG  wPC ...` has no blank after a 10-character name).
- SysEq: `PROCESS_RUN_MODULE=syseq`. It prints `syseq: pH ... G ...` and `PCI ... ITF ... ITG ... mode N`.
  Process: prints `rows N x ..`, `last step: T .. C, G .., status MK 0`.

### The driver

```
LD_LIBRARY_PATH=<as above> python3 -I benchcomp/run_all_records.py <process-run> <outdir> aia,sia,aop,sop,hop,shp <workers> <project dir>...
```

One private copy of each project per project and mode; every record is run; `results.tsv` gets one row per record and mode
(`project kind key mode status sec rows G note`), appended per unit in `results.part.tsv` while it runs. Status: `OK` (exit 0, no `error:` line, finite G,
Process `MK` = 0), `FAIL`, `BADMK`, `TIMEOUT`, `SKIPPED` (rest of a kind after 3 timeouts), `LISTFAIL` (project did not open).
Environment: `RUN_ALL_T=<syseq s>,<process s>` (default 40,300), `RUN_ALL_MAX_TIMEOUTS` (default 3),
`RUN_ALL_ONLY=<tsv of project<TAB>kind<TAB>key<TAB>mode>` runs only those records (used for retests).
Sizes seen: 25 repo projects about 9,000 record x mode runs; library (`~/Library/Gems3/projects`, 144 folders) about 32,000; about 4 hours per build on 16 cores.
Use 8 to 10 workers per set and **do not run two sets at once** (see timeouts below).

### Comparing

`python3 benchcomp/compare_mode_runs.py <new/results.tsv> <baseline/results.tsv> [<new retest.tsv> <baseline retest.tsv>]` prints counts per class:
both OK with the same G, both OK with G differing above 1e-6 relative, **REGRESSION** (baseline OK, new not), fixed (new OK, baseline not),
both failing, not tested (SKIPPED in one build: retest it). Details go to `compare.json`. A retest row replaces a row of the first pass that was not OK.

### Retest every timeout alone

The first pass runs the machine at full load, so a 40 s timeout is not a result. Write the TIMEOUT records, the records that only one build skipped and the one-sided FAILs to a tsv and run
them again on both builds with `RUN_ALL_ONLY=... RUN_ALL_MAX_TIMEOUTS=100000 RUN_ALL_T=150,900` and 6 or 7 workers. In 2026-11-20 this turned the
timeouts into 120 timeouts in both builds, 7 only in the baseline, and 4 only in the new build.

## 3. Reading the result

- Same failure in all six modes and both builds: project data, not the solver (e.g. `ln_gam: Cell index beyond object dimension`, "specify bulk composition").
- Timeout or failure in both builds: a hang or defect older than the change.
- Baseline OK, new build not, after the quiet retest: regression. Reproduce the record alone with both binaries before blaming the change.
- Same equilibrium (amounts agree) but G differs: look at how G is reported before calling it a numerical change; compare phase amounts.
- Records that both fail in only some modes point at the mode (Optima or warm start) and not at the data.

## 4. Pitfalls met

- `pkill -f full.sh` (or any script name) from inside the tool shell kills the shell itself: the pattern is in its own command line. Kill by PID.
- Deleting build or output dirs under a running job corrupts it; check `pgrep` first.
- `ldd` shows the rpath result only without `LD_LIBRARY_PATH`; with it, check the order.
- `Docs/` result tables of a run are kept next to the report (`mode_check_<date>/`), the scratch dir is wiped at a restart.

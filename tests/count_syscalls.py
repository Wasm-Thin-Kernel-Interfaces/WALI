#!/usr/bin/env python3
"""Inspect WALI imports in the compiled test modules."""

import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parent
WASM = ROOT / 'bin/unit/wasm'
IMPORT = re.compile(r'\(import\s+"wali"\s+"([^"]+)"')


def coverage(imports):
    from run_tests import parse_runs
    sys.path.insert(0, str(ROOT.parent / 'spec'))
    from wali.spec import AUX_SYSCALLS, SYSCALLS

    cases = {p.stem: len(parse_runs(p)) for p in (ROOT / 'unit').glob('*.c')
             if not p.stem.endswith('_hooks')}
    missing = cases.keys() - imports.keys()
    if missing:
        sys.exit(f"Missing WAT for {', '.join(sorted(missing))}. Run make rebuild-wasm.")

    syscalls = [name for name, spec in SYSCALLS.items() if spec.implemented]
    reached = 0
    print(f"{'Syscall suite':24} {'Runs':>4}  Other syscall imports")
    for name in sorted(syscalls, key=lambda k: (cases.get(k, 0), k)):
        calls = {s[4:] for s in imports.get(name, ()) if s.startswith('SYS_')}
        count = cases.get(name, 0)
        if name in calls:
            reached += count >= 8
            calls.remove(name)
        elif name == 'rt_sigreturn':
            print(f"{name:24} {count:4}  indirect via signal return")
            continue
        else:
            print(f"{name:24} {count:4}  missing target import")
            continue
        print(f"{name:24} {count:4}  {', '.join(sorted(calls)) or '-'}")
    print(f"\n{sum(cases.values())} runs across {len(cases)} suites")
    print(f"{reached}/{len(syscalls)} syscall suites have the target import and at least 8 runs")
    print("\nAuxiliary imports in compiled suites")
    for name in AUX_SYSCALLS:
        users = sorted(k for k in cases if name in imports[k])
        print(f"{name:24} {len(users):4}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--coverage', action='store_true',
                        help='Show case counts and extra imports for each syscall suite')
    args = parser.parse_args()
    imports = {p.stem: set(IMPORT.findall(p.read_text())) for p in WASM.glob('*.wat')}
    if not imports:
        sys.exit("No WAT files found. Run make rebuild-wasm.")
    if args.coverage:
        coverage(imports)
        return
    counts = {name: sum(s.startswith('SYS_') for s in symbols)
              for name, symbols in imports.items()}
    for name in sorted(counts, key=lambda k: (-counts[k], k)):
        print(f"{name}.wat: {counts[name]}")


if __name__ == "__main__":
    main()

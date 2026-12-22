import os
import subprocess
import sys
import glob
import argparse
import shlex
import tempfile

try:
    import tomllib
except ImportError:
    try:
        import tomli as tomllib
    except ImportError:
        print("Error: Python <3.11 requires the 'tomli' package. Install with: pip install tomli", file=sys.stderr)
        sys.exit(1)

# Colors
GREEN = '\033[92m'
RED = '\033[91m'
RESET = '\033[0m'

def parse_runs(source_file):
    runs = []
    seen = []
    with open(source_file) as source:
        for line in source:
            line = line.strip()
            if not line.startswith("// CMD:"):
                continue
            run = dict(setup=[], cleanup=[], args=[], env={})
            command = line[len("// CMD:"):].strip()
            for part in shlex.split(command, comments=True):
                key, sep, value = part.partition('=')
                if not sep:
                    run['setup'].append(part)
                    run['args'].append(part)
                elif key in ('setup', 'cleanup', 'args'):
                    run[key].extend(shlex.split(value))
                elif key == 'env':
                    run['env'].update(item.split('=', 1) for item in shlex.split(value))
                elif key == 'exit':
                    run['exit'] = [int(code) for code in value.split(',')]
                    if any(code < 0 or code > 255 for code in run['exit']):
                        raise ValueError(f"Invalid exit status in {source_file}: {part}")
                else:
                    raise ValueError(f"Unknown directive in {source_file}: {part}")
            if run in seen:
                raise ValueError(f"Duplicate run in {source_file}: {line}")
            seen.append(run)
            runs.append(dict(run, command=command))
    return runs or [dict(setup=[], cleanup=[], args=[], env={})]


TEST_TIMEOUT = 20


def execute(command, hooks, run, env, cwd):
    command = [hooks, 'setup', *run['setup'], '--', *command]
    try:
        result = subprocess.run(command, env=env, cwd=cwd, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, timeout=TEST_TIMEOUT)
        status = result.returncode
        output = result.stdout.decode(errors='replace')
    except subprocess.TimeoutExpired:
        status, output = None, f"Timed out after {TEST_TIMEOUT}s"
    cleanup = [hooks, 'cleanup', *(run['cleanup'] or run['setup'])]
    try:
        subprocess.run(cleanup, env=env, cwd=cwd, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, check=True, timeout=TEST_TIMEOUT)
    except (subprocess.CalledProcessError, subprocess.TimeoutExpired) as error:
        log = (error.output or b'').decode(errors='replace')
        return None, f"{output}\nCleanup failed: {error}\n{log}"
    return status, output


def engine_command(engine, verbose, wasm_file, env_file, args):
    command = engine.get('command', '../iwasm')
    command = [command] if isinstance(command, str) else list(command)
    if '/' in command[0]:
        command[0] = os.path.abspath(command[0])
    template = engine.get('args', ['{verbose_arg}', '--env-file={env_file}', '{wasm_file}', '{args}'])
    for arg in template:
        if arg == '{args}':
            command.extend(args)
        else:
            value = arg.replace('{verbose_arg}', engine.get('verbose_arg', '') if verbose else '')
            value = value.replace('{env_file}', env_file).replace('{wasm_file}', wasm_file)
            if value:
                command.append(value)
    if '{args}' not in template:
        command.extend(args)
    return command


def run_test_case_execution(base_name, run, engine, verbose):
    wasm = os.path.abspath(f"bin/unit/wasm/{base_name}.wasm")
    native = os.path.abspath(f"bin/unit/elf/{base_name}")
    hooks = native + "_hooks"
    for path in (wasm, native, hooks):
        if not os.path.isfile(path):
            return False, f"Missing binary {path}"

    env = {**os.environ, **run['env']}
    with tempfile.TemporaryDirectory(prefix='wali-') as tmp:
        env_file = os.path.join(tmp, 'env')
        with open(env_file, 'w') as f:
            for key, value in run['env'].items():
                f.write(f"{key}={value}\n")
        wasm_cmd = engine_command(engine, verbose, wasm, env_file, run['args'])
        results = []
        for target, cmd in [('native', [native, *run['args']]), ('wasm', wasm_cmd)]:
            cwd = os.path.join(tmp, target)
            os.mkdir(cwd)
            results.append(execute(cmd, hooks, run, env, cwd))

    (native_status, native_out), (wasm_status, wasm_out) = results
    expected = run.get('exit', [0])
    if native_status != wasm_status or native_status not in expected:
        reason = f"Expected matching exit codes in {expected}, got native {native_status}, Wasm {wasm_status}"
        return False, (reason, native_out, wasm_out)
    if verbose and (native_out or wasm_out):
        print(f"\n{base_name} {run['args']}\n{native_out}{wasm_out}")
    return True, (native_out, wasm_out)


def run_test_suite(test_path, engines, verbose):
    base_name = os.path.basename(test_path).replace(".c", "")
    # Parse runs
    source_file = f"unit/{base_name}.c"
    runs = parse_runs(source_file)
    
    # Print Test Name
    print(f"{base_name:.<50}", end='', flush=True)

    suite_results = {}
    
    for engine in engines:
        failed_runs = []
        passed_count = 0
        for i, run_args in enumerate(runs):
            success, result_data = run_test_case_execution(base_name, run_args, engine, verbose)
            if success:
                passed_count += 1
            else:
                failed_runs.append((i, run_args.get('command', ''), result_data))
        suite_results[engine['name']] = (passed_count, failed_runs)

    # Check aggregate
    all_engines_passed = all(len(res[1]) == 0 for res in suite_results.values())
    
    if all_engines_passed:
        print(f"{GREEN}PASS ({len(runs)}/{len(runs)}){RESET}")
        return True
    else:
        print(f"{RED}FAIL{RESET}")
        for engine_name in suite_results:
            pc, failed = suite_results[engine_name]
            if len(failed) == 0:
                print(f"  [{engine_name}] PASS")
            else:
                print(f"  [{engine_name}] FAIL ({pc}/{len(runs)})")
                for idx, args, result_info in failed:
                    if isinstance(result_info, str):
                        print(f"    Run {idx+1} Failed: {args}")
                        print(f"      Reason: {result_info}")
                        continue
                    
                    reason, native_out, wasm_out = result_info
                    print(f"    Run {idx+1} Failed: {args}")
                    print(f"      Reason: {reason}")
                    print("      Native Output:")
                    for line in native_out.splitlines(): print(f"        {line}")
                    print("      Wasm Output:")
                    for line in wasm_out.splitlines(): print(f"        {line}")
        return False

def main():
    parser = argparse.ArgumentParser(description='Run WALI unit tests.')
    parser.add_argument('-v', '--verbose', action='store_true', help='Enable verbose output (iwasm -v=5 and full logs)')
    parser.add_argument('--config', default='engines.toml', help='Path to engines config file')
    parser.add_argument('-f', '--file', nargs='+', help='Run specific tests (by name, e.g. pselect6 ioctl or specific/path.c)')
    args = parser.parse_args()

    # Load Engines
    if not os.path.exists(args.config):
        print(f"Error: Config file {args.config} not found.")
        sys.exit(1)

    with open(args.config, 'rb') as f:
        config = tomllib.load(f)
    engines = config.get('engines', [])
    if not engines:
        print(f"Error: No [[engines]] entries found in {args.config}.")
        sys.exit(1)

    print(f"Testing with engines: {', '.join(e['name'] for e in engines)}")
    print("-" * 60)

    # Find all .c files in unit/
    test_sources = glob.glob("unit/*.c")
    test_sources = [f for f in test_sources if not f.endswith("_hooks.c")]
    if not test_sources:
        print("No tests found in unit/")
        return
        
    tests = sorted([os.path.splitext(f)[0] for f in test_sources])

    if args.file:
        wanted_bases = set()
        for f in args.file:
            # Handle path or name: "unit/stat.c", "stat.c", "stat" -> "stat"
            base = os.path.basename(f)
            if base.endswith('.c'):
                base = base[:-2]
            wanted_bases.add(base)
        
        # Filter existing tests
        tests = [t for t in tests if os.path.basename(t) in wanted_bases]
        
        if not tests:
            print(f"No matching tests found for {args.file}")
            # Try to see if user requested something not in glob?
            # For now just fail if we rely on glob to find valid tests.
            sys.exit(1)

    success_count = 0
    for t in tests:
        if run_test_suite(t, engines, args.verbose):
            success_count += 1
            
    print(f"\nSummary: {success_count}/{len(tests)} test suites passed.")
    if success_count != len(tests):
        sys.exit(1)

if __name__ == "__main__":
    main()

# WALI tests

Each [unit source](unit/) → native ELF, Wasm module, native hooks.

```sh
make all
python3 run_tests.py                      # all suites
python3 run_tests.py -f read write -v     # selected suites, verbose
python3 run_tests.py --config other.toml  # default engines.toml
python3 -m unittest test_runner           # runner checks
make rebuild-wasm                         # refresh .wasm and .wat with wasm2wat
python3 count_syscalls.py --coverage      # runs and imports per syscall
```

## Unit tests

One `// CMD:` per run. No directive → one run without arguments.

```c
// CMD: setup="file_rw 8" args="42 5 2 89"  # short read at EOF
```

| Field | Destination |
|---|---|
| `setup` | Native `test_setup()` before exec, from `argv[0]` |
| `args` | `test()` after `test_init_args()`, from `argv[1]` |
| `cleanup` | Native `test_cleanup()` after exit, defaults to `setup` |
| `env` | Space-separated `KEY=value` pairs |
| `exit` | Allowed exit codes, default `0`. Both targets must match. |

- Shell-quoted lists. Private directory per target and run.
- [Native hooks](common/hooks_main.c) under `WALI_TEST_WRAPPER`. Inherited descriptors via `inherit_fd()`, extra argument via `test_arg`.
- [Helpers](common/test_args.h) — `ARG(i)` for decimal integers, `result()` for negative errno, `CHECK()` for assertions.
- `optional_arg()` maps `-` to NULL. `decode_bytes()` expands literal `\0` in binary fields.
- Examples — [guest buffer check](unit/read.c), [native file check](unit/write.c), [child process setup](unit/wait4.c).

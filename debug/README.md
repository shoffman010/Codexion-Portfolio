# Debug build

Build a separate unoptimized executable with full debug symbols:

```sh
make debug
```

Start GDB with simulation arguments:

```sh
make debug-run ARGS="5 800 200 150 100 3 50 fifo"
```

GDB stops whenever a coder enters `coder_routine`. Useful commands include:

```gdb
info threads
thread 2
inspect-coder argument
inspect-dongle coder->left_dongle
inspect-simulation coder->simulation
all-stacks
continue
```

`inspect-coder` prints the current `t_coder_state` before displaying the full
coder and its two adjacent dongles. Runtime state reads and writes use the
simulation state mutex; GDB can still display the enum symbolically.

`set scheduler-locking step` is enabled when the first coder breakpoint is
reached. While stepping, only the selected thread runs, which makes its state
easier to inspect. Normal `continue` still allows the other threads to run.

The debugger changes thread timing, so use it to inspect state and deadlocks,
not to prove that timing-sensitive behavior is correct.

## Compiler sanitizers

Run compiler-instrumented builds and the full test suite with:

```sh
make asan
make tsan
make sanitizers
make sanitizer-help
```

`asan` combines AddressSanitizer and UndefinedBehaviorSanitizer. Leak detection
is enabled through ASan on Linux. It catches invalid memory access, lifetime
errors, undefined operations, and leaked allocations. `tsan` builds separately
with ThreadSanitizer to detect shared-memory races.

Sanitized artifacts live in `.build/asan` and `.build/tsan`; normal objects are
not reused. Override the executable arguments when needed:

```sh
make asan SANITIZER_ARGS="7 120000 20 20 20 2 5 edf"
```

Run the ASan target directly rather than from GDB or `strace`. LeakSanitizer
cannot initialize while the process is controlled through `ptrace`.

Do not combine TSan with ASan, or run a sanitizer-built executable under
Valgrind. Use each instrumentation tool in its own process.

## Valgrind checks

The debug workflow also provides three complementary Valgrind checks:

```sh
make memcheck
make helgrind
make drd
make valgrind
```

`memcheck` reports invalid memory access, leaked allocations, and file
descriptors left open. `helgrind` reports data races and inconsistent lock
ordering. `drd` provides an independent check of pthread synchronization and
also examines stack variables shared between threads.

Each target checks both the debug executable and the scheduler contention test.
Valgrind substantially changes execution speed, so the default simulation uses
a 60-second burnout threshold and short work phases. Override it when needed:

```sh
make helgrind VALGRIND_ARGS="7 120000 20 20 20 2 5 edf"
```

An exit status of `99` means Valgrind found an error. A normal program failure
retains the program's own exit status. Helgrind and DRD should not be run at the
same time as ThreadSanitizer; run those tools in separate builds and processes.

*This project has been created as part of the 42 curriculum by stehoffm.*

# Codexion

## Description

Codexion is a C concurrency project in which one thread represents each coder.
Coders sit in a circle and need both adjacent USB dongles to compile. A dongle
is shared by two neighbors and remains unavailable for a configured cooldown
after it is released.

Current status: the executable runs the complete compile/debug/refactor cycle,
FIFO/EDF dongle scheduling with cooldown, and a separate burnout monitor.
Coder and monitor threads share a start barrier and are joined before cleanup.
Norm compliance remains separate submission work.

## Instructions

**Prerequisites:** a C compiler with POSIX threads, `make`, and Python 3 for the
runtime and terminal-delivery tests. The build and native tests work on Linux
and macOS. GDB, Valgrind, and compiler sanitizer support are optional and depend
on the platform and toolchain.

Build, run a five-coder FIFO simulation, and check the full native suite:

```sh
make
./codexion 5 800 200 150 100 3 50 fifo
make test test-runtime test-delivery
```

Swap `fifo` for `edf` to select earliest-deadline-first scheduling. Each log line
shows the elapsed time in milliseconds, the coder ID, and the event. The
simulation stops when all coders meet the compile target or someone burns out.

The full command is:

```sh
./codexion number_of_coders time_to_burnout time_to_compile \
    time_to_debug time_to_refactor number_of_compiles_required \
    dongle_cooldown scheduler
```

The first seven arguments must be integers from `0` to `INT_MAX`, the coder
count must be greater than zero, and the scheduler must be `fifo` or `edf`.
Durations are in milliseconds.

Useful targets:

```sh
make help           # Show build, test, and analysis workflows
make test           # Run the C test suite
make test-runtime   # Exercise the actual CLI under both scheduling policies
make test-delivery  # Measure burnout message arrival through a terminal
make debug          # Build with debug symbols and no optimization
make sanitizers     # Run compiler memory, undefined-behavior, and race checks
make valgrind       # Run Memcheck, Helgrind, and DRD when Valgrind is available
```

## Control flow

The program currently follows this path:

```text
main
  -> validate_args
  -> parse_config
  -> init_simulation
       -> allocate coder and dongle arrays
       -> initialize mutexes and condition variables
       -> connect each coder to two neighboring dongles
  -> run_simulation
       -> create the monitor and one thread per coder
       -> release the shared start barrier after successful creation
       -> coders acquire, compile, release, debug, and refactor
       -> monitor stops on burnout or completion of every coder's target
       -> join every created coder and the monitor
  -> destroy_simulation
```

`simulation_begin()` records one shared start time and broadcasts
`state_condition`. Failed coder creation stops the simulation and wakes all
threads already created, including the monitor, before joining them.
With one coder, a pair cannot be acquired; the monitor reports burnout.
A zero compile target completes without compiling or reporting burnout.
Coders continue cycling after reaching their individual compile target.
The monitor stops everyone once all compile counts reach the target, or on burnout.

## Function overview

| Function | Responsibility |
|---|---|
| `validate_args` | Reject invalid counts, numbers, and scheduler names. |
| `parse_config` | Convert validated arguments into `t_config`. |
| `init_simulation` | Allocate shared state and initialize coders, dongles, mutexes, and conditions. |
| `run_simulation` | Start the monitor and coders, release the barrier, and join all created threads. |
| `wait_for_dongles` | Queue a request on both adjacent dongles and block until it leads both heaps and both dongles are available. |
| `set_dongles_cd` | Release both dongles, set their next availability time, and notify waiters. |
| `request_heap_push` / `request_heap_remove` | Maintain the fixed-capacity per-dongle priority heaps used by FIFO and EDF. |
| `simulation_stop` / `simulation_is_stopped` | Write and read the shared stop flag under `state_mutex`. |
| `simulation_begin` | Record the shared start time and release threads waiting on the start barrier. |
| `simulation_wait_for_start` | Block a coder or monitor until the simulation starts or is stopped. |
| `monitor_routine` | Wait for the nearest burnout deadline, detect burnout or global completion, and stop the simulation. |
| `set_coder_state` / `get_coder_state` | Access a coder's lifecycle state under `state_mutex`. |
| `get_time_ms` / `get_elapsed_ms` | Provide monotonic-clock and simulation-relative milliseconds. |
| `destroy_simulation` | Destroy synchronization objects and free allocated arrays. |

## Coder and dongle layout

<p align="center">
  <img src="docs/assets/coder-dongle-ring.svg"
       alt="Five coders and five shared dongles arranged around a round table"
       width="720">
</p>

The simulation owns both arrays. Coder pointers are non-owning references into
the dongle array:

```c
coder[i].left_dongle = &dongles[i];
coder[i].right_dongle = &dongles[(i + 1) % coder_count];
```

The modulo closes the ring by sharing dongle `0` between the first and final
coders. With one coder, both pointers identify the same single dongle, so that
coder cannot acquire the two distinct dongles required to compile.

## Thread synchronization mechanisms

- `t_dongle.mutex` protects `taken`, `available_at`, and its request heap.
- `wait_for_dongles` assigns one ticket to a request, inserts the same request
  into both heaps, and grants it only when it leads both queues.
- FIFO compares request tickets. EDF compares burnout deadlines, then tickets
  and coder IDs for deterministic ties.
- `scheduler_mutex` coordinates pairwise queue operations. Its condition
  variable blocks coders without polling and wakes them for releases, cooldown
  expiry, or simulation shutdown.
- `set_dongles_cd` sets `available_at` to the current elapsed time plus the
  configured cooldown, releases both dongles, and broadcasts the scheduler
  condition.
- `t_simulation.state_mutex` protects the start and stop flags, shared timing,
  coder lifecycle states, compile counts, and burnout deadlines.
- `state_condition` implements the common start barrier and wakes the monitor
  whenever state changes or shutdown is requested.
- The monitor calculates the nearest deadline as `last_compile_start +
  burnout_time` and uses `pthread_cond_timedwait` instead of polling. A state
  notification makes it recalculate earlier when coder progress changes.
- Elapsed time, phase durations, cooldown and burnout use `CLOCK_MONOTONIC`.
  Before a timed wait, the remaining duration is converted to an absolute
  `CLOCK_REALTIME` deadline for the default pthread conditions. A wall-clock
  jump during an active condition wait can still affect when it wakes.
- The monitor checks global completion, then the nearest active burnout deadline. It
  marks the affected coder `CODER_BURNED_OUT`, stops the simulation, prints one
  serialized burnout message, and wakes scheduler waiters.
- If every coder's `compiles_done` reaches `compiles_required`, the monitor
  stops the simulation without reporting burnout.
- `t_simulation.print_mutex` serializes all coder and burnout messages.
  Loggers check the stop flag before printing; the burnout message is final.

## Blocking cases handled

Implemented:

- Invalid input and numeric overflow are rejected.
- Allocation and partial synchronization initialization failures are cleaned up.
- Two-dongle state is checked and updated while both mutexes are held.
- Consistent mutex ordering prevents circular lock ordering in acquisition.
- Cooldown prevents immediate reacquisition after release.
- The one-coder case avoids locking the same mutex twice.
- FIFO requests use monotonic tickets rather than ambiguous millisecond times.
- EDF requests use a deterministic deadline, ticket, and coder-ID ordering.
- A request must lead both dongle heaps before atomically claiming the pair.
- Condition-based and timed waits avoid busy-waiting and missed cooldown expiry.
- Stopping the simulation wakes queued coders and removes their requests.
- A shared start barrier prevents thread-creation order from consuming a
  coder's burnout allowance.
- The monitor sleeps until the nearest known deadline and is notified when
  progress changes that deadline.
- Monitor shutdown handles both burnout and the all-coders-complete condition.

Deadlock prevention breaks Coffman's hold-and-wait condition for logical dongle
ownership: a coder claims both dongles atomically or owns neither while waiting.
Dongle mutexes are acquired in array order, preventing circular lock ordering.
Mutual exclusion and non-preemption remain in place. Queue priorities form one
consistent total order across both heaps, so queue dependencies cannot form a
cycle. Under EDF, an outstanding request retains its deadline; successful
competitors requeue with later deadlines. Cooldown waits have timed wakeups,
and shutdown broadcasts wake both scheduling and state waiters. These mechanisms
prevent indefinite queue bypass; they cannot make impossible timing parameters
feasible or guarantee OS scheduling latency.

Compilation cannot reset an already-expired deadline, and a late compile finish
cannot hide burnout by marking the coder finished. The monitor remains responsible
for reporting burnout and stopping the simulation.

## Tests

```sh
make test-parsing      # Argument validation and configuration
make test-lifecycle    # Setup, ring layout, stop state, and threads
make test-thread_ids   # pthread identifiers for created coders
make test-scheduler    # FIFO/EDF heap ordering and capacity
make test-dongles      # Atomic acquisition, cooldown, and one-coder behavior
make test-monitor      # Start barrier, successful completion, and burnout
make test-compile      # Compile progress and monitor notification
make test-compile_clock # Compile start just before or at the burnout deadline
make test-runtime      # Real executable, both policies, burnout, cooldown, input
make test-completion   # Stop only when every coder reaches the target
make test-delivery     # Native PTY check of burnout output arrival
make test-retirement   # Continue cycling beyond an individual target
make test-failures     # Inject allocation, synchronization, and thread failures
make memcheck-cases    # Valgrind: completion, burnout, one coder, zero target
make memcheck-failures # Valgrind: partial initialization and thread cleanup
```

The dongle tests exercise real FIFO/EDF contention: both requests are queued
before resources are released. They check that a later request with an earlier
deadline wins under EDF, and that equal deadlines respect arrival order even
when the later requester has a lower coder ID. Runtime tests also run 40 compile
cycles per coder with 3, 7, and 16 coders under EDF. This is progress evidence,
not a proof for every feasible parameter combination.

`test-delivery` reads the executable through a pseudo-terminal and measures
burnout-line arrival using a monotonic clock, checking a 10 ms budget plus
5 ms scheduling tolerance. It also runs a test-only entry point that calls the
same production simulation and reports its actual start timestamp. This second
measurement maps the observed arrival time to that timestamp, excluding process
startup and initial output delay, without converting through wall-clock time.
Neither test guarantees future OS scheduling latency. Run them outside sanitizers.

`test-retirement` is included in `make test`: it verifies that a coder enters
debugging after reaching its own target and can complete another cycle while
another coder is unfinished. The completion test independently verifies that
the monitor waits for all coders, including when one count exceeds the target.

`memcheck-cases` requires Valgrind and applies leak/error checking to eight
bounded executable scenarios across both policies. To validate just those
scenarios without claiming a leak check, run
`python3 tests/test_memory_cases.py --native ./codexion`.
`test-failures`, included in `make test`, builds isolated copies of production
objects with test-only wrappers. It forces failure at each allocation, mutex/
condition initialization, and thread creation, including partial coder creation.
The checks require every allocation, initialized synchronization object, and
created thread to be released, destroyed, or joined. Normal production objects
do not contain these hooks. `memcheck-failures` runs the same cases under Valgrind.

## Compiler sanitizers

Compiler sanitizers instrument Codexion while it is compiled. They run the
complete test suite and the executable from isolated build directories, so
they do not replace or contaminate the normal `.build` objects.

| Target | Instrumentation | Useful findings |
|---|---|---|
| `make asan` | AddressSanitizer, UndefinedBehaviorSanitizer, and LeakSanitizer | Out-of-bounds access, use-after-free, invalid pointer use, undefined arithmetic or shifts, alignment errors, and leaked allocations. |
| `make tsan` | ThreadSanitizer | Unsynchronized shared-memory access and concurrency errors visible to TSan. |
| `make sanitizers` | Runs `asan` followed by `tsan` | Broad compiler-instrumented verification. |

ASan and UBSan share `.build/asan`; leak detection is enabled through
`ASAN_OPTIONS`. TSan uses `.build/tsan` and must remain separate because it
cannot be combined with ASan in one executable.
Run `make asan` directly rather than from GDB or `strace`: LeakSanitizer cannot
initialize while its process is controlled through `ptrace`.

```sh
make asan
make tsan
make sanitizers
make sanitizer-help
make asan SANITIZER_ARGS="7 120000 20 20 20 2 5 edf"
```

MemorySanitizer is not included. It is most reliable when essentially every
linked dependency is also instrumented, which is not true of the system C and
pthread libraries used here. Valgrind Memcheck provides the more useful
uninitialized-memory check for this project.

## Runtime analysis with Valgrind

Valgrind is the instrumentation framework; Memcheck, Helgrind, and DRD are
separate tools within it. Codexion uses all three because memory correctness
and synchronization correctness are different concerns. Passing one tool does
not imply that the others will pass.

| Target | What it inspects | Typical Codexion failures it can expose |
|---|---|---|
| `make memcheck` | Heap access, initialized memory, allocation ownership, leaks, and open file descriptors. | Reading freed simulation data, accessing outside the coder or dongle arrays, incomplete initialization cleanup, double frees, or forgotten allocations. |
| `make helgrind` | Data races, pthread synchronization, and mutex lock-order consistency. | Reading `stopped`, coder state, heap entries, or dongle state without the expected mutex; inconsistent two-dongle lock ordering; some condition-variable mistakes. |
| `make drd` | Data races and pthread synchronization using an implementation independent from Helgrind. Stack-variable checking is enabled. | Unsynchronized request or test-probe fields, incorrect mutex/condition use, and races Helgrind may report differently or miss. |
| `make valgrind` | Runs all three checks above in sequence. | Provides the broadest routine check before committing or after changing shared state, ownership, queueing, or cleanup. |

Each target runs both the debug executable and `test_dongles`. The executable
checks the real initialization, thread lifecycle, and cleanup path. The test
adds contention, FIFO ordering, cooldown waiting, condition wakeups, and stop
cleanup under deliberately controlled contention.

The default command uses a large burnout allowance because instrumentation can
make threaded code much slower:

```sh
make memcheck
make helgrind
make drd
make valgrind
make helgrind VALGRIND_ARGS="7 120000 20 20 20 2 5 edf"
```

Valgrind errors make the target exit with status `99`, which is useful for
scripts and continuous integration. “Suppressed” entries in the summary are
known library/runtime reports filtered by Valgrind; the important result is the
unsuppressed error count.

These checks complement tests rather than replace them. Memcheck does not find
data races. Helgrind and DRD do not prove starvation freedom, scheduler
fairness, absence of every possible deadlock, or compliance with the 10 ms
burnout requirement. Timing-sensitive behavior should therefore also be tested
at native speed, outside Valgrind. Compiler sanitizers and Valgrind should also
be run separately because combining instrumentation makes reports unreliable.

## Resources

- [Linux pthreads overview](https://man7.org/linux/man-pages/man7/pthreads.7.html)
- [POSIX mutex operations](https://man7.org/linux/man-pages/man3/pthread_mutex_lock.3p.html)
- [POSIX condition variables](https://man7.org/linux/man-pages/man3/pthread_cond_wait.3p.html)
- [The Open Group threads specification](https://pubs.opengroup.org/onlinepubs/7908799/xsh/threads.html)
- Local manuals: `man 7 pthreads`, `man 3 pthread_create`,
  `man 3 pthread_mutex_lock`, and `man 3 pthread_cond_wait`
- Installed Valgrind guides: `/usr/share/doc/valgrind/html/QuickStart.html`,
  `/usr/share/doc/valgrind/html/mc-manual.html`,
  `/usr/share/doc/valgrind/html/hg-manual.html`, and
  `/usr/share/doc/valgrind/html/drd-manual.html`

### Use of AI

AI was used to explain pthread concepts, review parsing and synchronization
decisions, assist with tests and scaffolding, and help draft documentation.
It also helped audit subject version 1.4, connect the monitor in `run_sim.c`,
add deadline guards in `coder_compile.c`, and create `tests/test_runtime.py`.

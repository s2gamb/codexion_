*This project has been created as part of the 42 curriculum by segambar.*

# Codexion

## Description

**Codexion** is a C concurrency simulation inspired by the classic Dining Philosophers problem, extended with hardware cooldowns and fair scheduling. Multiple coders sit around a circular table sharing a Quantum Compiler. Between every pair of neighboring coders lies a USB dongle (`number_of_coders` dongles in total), and a coder must hold both their left and right dongles simultaneously to **compile**, then release both to **debug** and **refactor**.

The goal is to orchestrate all coder threads and a dedicated monitor thread using POSIX threads (`pthreads`), mutexes, condition variables, and a custom heap-based priority queue so that:
- No coder deadlocks or starves under feasible parameters.
- Released dongles remain unavailable for `dongle_cooldown` milliseconds.
- Contended dongles are arbitrated fairly using either **FIFO** (First In, First Out) or **EDF** (Earliest Deadline First).
- Burnout is detected and logged within 10 ms, and the simulation stops cleanly when either a coder burns out or every coder reaches `number_of_compiles_required` compilations.

### Development Story

This project was built incrementally across ~49 commits, evolving from a single-file prototype into a modular, race-free concurrent simulation:

1. **Core Loop & Timing (Nov 5 – Dec 11):** Started with a minimal skeleton (`main.c`, `codexion.h`, `parse.c`), then added the coder thread routine, millisecond timestamping via `gettimeofday()`, and an interruptible sleep helper (`was_awaken`) so threads stop promptly instead of sleeping past simulation termination.
2. **Data Model, Validation & Modularization (Dec 15 – Dec 20):** Expanded `t_sim` and `t_coder`, hardened CLI argument parsing (`my_atoi` with integer-overflow protection), added the dedicated `monitoring_routine` thread for burnout and compile-count tracking, and split the codebase into focused modules (`routines.c`, `coders_utils.c`, `simulation_utils.c`, `log_and_sleep.c`, `parse_utils.c`, `utils.c`).
3. **Dongle Cooldown & Condition Variables (Dec 23):** Introduced `t_dongle` with per-dongle `pthread_mutex_t` and `pthread_cond_t`, fixed partial-initialization rollback cleanup, implemented non-busy-waiting cooldowns with `pthread_cond_timedwait`, and added `wake_all_dongles` so waiting threads wake immediately on shutdown.
4. **Fair Arbitration with a Custom Min-Heap (Dec 24 – Dec 27):** Built a custom binary min-heap priority queue (`queue.c`, `queue_utils.c`) per dongle—first for FIFO, with safe removal on stop and overflow guards, then generalized for EDF using each coder's burnout deadline in microseconds with an arrival sequence number (`seq`) as a deterministic tie-breaker.
5. **42 Norm Compliance & Verification (Dec 28):** Refactored long functions (`main`, `acquire_dongle`, `coder_routine`, `monitoring_routine`) to comply with all 42 Norminette rules and verified zero memory leaks with Valgrind.

## Instructions

### Compilation

Compile the project from the repository root using `make`:

```bash
make
```

Available Makefile targets:
- `make` / `make all` — builds the `codexion` binary with `cc -Wall -Werror -Wextra -g -pthread`.
- `make clean` — removes object files (`*.o`).
- `make fclean` — removes object files and the `codexion` binary.
- `make re` — rebuilds everything from scratch.
- `make test` / `make test2` / `make test3` — runs Valgrind leak-check scenarios.

### Execution

All 8 arguments are mandatory:

```bash
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

| Argument | Description |
| --- | --- |
| `number_of_coders` | Number of coders and USB dongles (`> 0`) |
| `time_to_burnout` | Max milliseconds without starting a compile before burnout (`> 0`) |
| `time_to_compile` | Duration of compiling in milliseconds (`> 0`) |
| `time_to_debug` | Duration of debugging in milliseconds (`> 0`) |
| `time_to_refactor` | Duration of refactoring in milliseconds (`> 0`) |
| `number_of_compiles_required` | Compiles per coder needed to finish the simulation (`> 0`) |
| `dongle_cooldown` | Cooldown in milliseconds after a dongle is released (`>= 0`) |
| `scheduler` | Arbitration policy: `fifo` or `edf` |

#### Examples

```bash
# 4 coders using EDF scheduling with 10 ms dongle cooldown
./codexion 4 410 100 100 100 3 10 edf

# 5 coders using FIFO scheduling with 50 ms dongle cooldown
./codexion 5 800 200 200 200 2 50 fifo

# Single coder edge case (only 1 dongle exists; burns out at ~200 ms)
./codexion 1 200 100 100 100 3 50 fifo
```

## Blocking Cases Handled

- **Deadlock Prevention (Coffman's Conditions):**
  Coffman's four necessary conditions for deadlock are mutual exclusion, hold and wait, no preemption, and circular wait. This implementation breaks **circular wait** through asymmetric lock ordering in `init_coders`: coder `0` acquires `(right, left)` (`dongles[1]`, then `dongles[0]`), while every other coder `i` acquires `(left, right)` (`dongles[i]`, then `dongles[(i + 1) % n]`). Because a cycle of waiting threads cannot form, deadlock is impossible.
- **Single-Coder Edge Case:**
  When `number_of_coders == 1`, only one dongle exists on the table. After acquiring that dongle, `acquire_pair` sleeps in short intervals until the monitor signals burnout, then cleanly releases the dongle and exits without self-deadlocking.
- **Starvation Prevention (FIFO & EDF Arbitration):**
  Each dongle maintains a custom binary min-heap priority queue (`t_queue`, capacity 2—one slot per adjacent coder). Under `fifo`, requests are ordered by a monotonically increasing arrival sequence `seq`. Under `edf`, requests are ordered by burnout deadline (`last_compile_time + time_to_burnout` in microseconds), with `seq` as a deterministic tie-breaker when two deadlines are equal. A coder can only claim a dongle when it is at the root of the heap (`is_first`).
- **Dongle Cooldown Handling:**
  On `release_dongle`, `dongle->available_at_ms` is set to `now_ms() + ctx->dongle_cooldown` and waiting threads are notified. If the front-of-queue coder sees the dongle is free but still cooling down, it sleeps efficiently using `pthread_cond_timedwait` until `available_at_ms` rather than busy-spinning.
- **Precise Burnout Detection:**
  A dedicated `monitoring_routine` thread polls each coder's `last_compile_time` and `compile_count` every 420 µs. As soon as `now - last_compile_time >= time_to_burnout`, it logs `burned out`, sets the stop flag, and wakes all blocked threads—keeping burnout reporting well within the 10 ms requirement.
- **Graceful Shutdown & Log Serialization:**
  When `set_stop` or `log_burnout` triggers, `stop` is set under `log_mutex` and `wake_all_dongles` broadcasts on every dongle's condition variable so no coder remains stuck in `pthread_cond_wait` or `pthread_cond_timedwait`. Any coder woken by shutdown removes its pending entry from the dongle's queue (`remove_from_queue`) and exits cleanly.

## Thread Synchronization Mechanisms

### Primitives Used

1. **`t_sim.log_mutex` (`pthread_mutex_t`):**
   Serializes all `printf` calls so log lines never interleave, and protects reads/writes to the shared `data->stop` termination flag (`sim_term`, `set_stop`, `log_event`, `log_burnout`).
2. **`t_coder.state_mutex` (`pthread_mutex_t`):**
   Protects each coder's mutable state (`last_compile_time` and `compile_count`). Each coder locks its own `state_mutex` when starting/finishing a compile, and the monitor thread locks it when reading a consistent snapshot in `check_coder_state`.
3. **`t_dongle.mutex` (`pthread_mutex_t`) & `t_dongle.cond` (`pthread_cond_t`):**
   Protects each dongle's ownership state (`in_use`), cooldown timestamp (`available_at_ms`), and waiting priority queue (`queue`). Coders wait on `dongle->cond` via `pthread_cond_wait` (when the dongle is in use or another coder has higher priority) or `pthread_cond_timedwait` (when waiting for cooldown expiry). Releases and global shutdown wake waiters with `pthread_cond_broadcast`.

### Preventing Race Conditions & Coder–Monitor Communication

- **Atomic Stop & Burnout Logging:** In `log_burnout`, `ctx->log_mutex` is held while checking `!ctx->stop`, setting `ctx->stop = 1`, and printing `"burned out"`. Likewise, `log_event` checks `data->stop != 0` under the same `log_mutex` before printing. This guarantees that no coder can print a state change after a burnout message.
- **Consistent State Snapshots:** In `compile_step`, `last_compile_time` is updated under `coder->state_mutex` immediately before compiling, and `compile_count` is incremented under `coder->state_mutex` after compiling. In `monitoring_routine`, `check_coder_state` reads both fields together under `coder->state_mutex`, preventing torn reads or data races.
- **Safe Lock Ordering on Shutdown:** `log_burnout` and `set_stop` release `log_mutex` *before* calling `wake_all_dongles` (which acquires each `dongle->mutex`), avoiding lock-order inversion between `log_mutex` and `dongle->mutex`.

## Resources

### References
- Linux `man` pages: `pthread_create(3)`, `pthread_join(3)`, `pthread_mutex_init(3)`, `pthread_cond_wait(3)`, `pthread_cond_timedwait(3)`, `gettimeofday(2)`, `usleep(3)`.
- POSIX Threads Programming (LLNL HPC Tutorials): mutexes, condition variables, and spurious wakeups.
- E. G. Coffman, M. Elphick, and A. Shoshani (1971), *System Deadlocks* — the four necessary conditions for deadlock.
- C. L. Liu and J. W. Layland (1973), *Scheduling Algorithms for Multiprogramming in a Hard-Real-Time Environment* — Earliest Deadline First (EDF) scheduling.

### Use of AI
- **Automated Commit Reviews:** A GitHub Actions workflow using Gemini CLI (`.github/workflows/commit-review.yml`) was used during development to review commits for concurrency bugs, edge cases (such as mutex rollback cleanup, wake-on-stop races, and queue boundary protections), and code clarity.
- **Norminette Refactoring & Documentation:** AI assistance was used interactively at the end of development to analyze `norminette` output, refactor long functions (`main.c`, `dongle_utils.c`, `routines.c`) and header alignment (`codexion.h`) to comply with the 42 Norm, and structure this `README.md`.
- All core design decisions, concurrency logic, testing, and final code verification (including Valgrind and simulation runs) were reviewed and validated directly.

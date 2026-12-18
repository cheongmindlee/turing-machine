# Dovetailing Turing Machine Scheduler

**Course Project:** Final project for CSC-213: Operating Systems (Fall 2026, Grinnell College).

**Authors:** Sarah Qi & David Lee

## Overview

A Turing machine can accept, reject, or run forever. To decide whether a string is in the union of two machines' languages, we can't run one machine to completion and then the other: the first one might never stop. Instead, our scheduler interleaves the machines one step at a time (dovetailing), so whenever one of them accepts, we find out.

The program:

- reads Turing machine descriptions from `.tm` files,
- runs one machine, or the union of two machines, under a FIFO or round robin scheduler,
- runs one input string, or every binary string up to a given length using a pool of worker threads,
- writes the results to `results.txt`.

## Course Concepts

The project uses one element from each of the three required categories.

### Virtualization: time on the CPU (`scheduler.c`)

CPU time is the limited resource, measured in Turing machine steps. Each computation (one machine running on one input) is a task with its own state, tape and head position, like a process. The scheduler decides which task runs next:

- **FIFO** keeps running the same task until it halts. If that task never halts, the other tasks never get a turn (starvation).
- **Round robin** gives each running task one step, then moves on to the next one. This interleaving is dovetailing: every task that would halt eventually does.

A maximum step limit (100,000) ends computations that may never halt. Each task also gets its own tape in memory, so tasks never share or overwrite each other's tapes.

### Concurrency: CPU threads with pthreads (`threads.c`)

With `-all N`, there can be thousands of input strings. Four worker threads share the work:

- Each thread repeatedly takes the next unprocessed input. The shared counter of the next input is protected by a **mutex**, so no two threads take the same input.
- Each input gets its own independent scheduler, so threads never share tasks or tapes.
- The machine descriptions are shared but only read, never changed.
- Each thread writes its answer into that input's own slot of the results array, so the results need no lock.

### Persistence: data storage in files (`translator.c`, `main.c`)

- **Input:** machines are stored as `.tm` text files. The translator reads them line by line, skips comments and empty lines, checks the header values, and fills in the machine structs.
- **Output:** results are written to `results.txt`, one line per input string, so they can be read or compared after the program exits.

## Building

```sh
make          # builds ./tm
make clean    # removes ./tm
```

Requires `gcc` and pthreads.

## Usage

```sh
./tm POLICY INPUT M1.tm [M2.tm]
./tm POLICY -all N M1.tm [M2.tm]
```

- `POLICY`: `rr` (round robin) or `fifo`.
- `INPUT`: one string of 0s and 1s. Use `""` for the empty string.
- `-all N`: run every binary string of length 0 to `N` (at most 20), split among 4 worker threads.
- `M1.tm`: with one machine, the program checks whether that machine accepts the input.
- `M1.tm M2.tm`: with two machines, it checks the union: accept if either machine accepts.

### Output

Results are written to `results.txt` in the current folder (the file is overwritten on each run). The terminal only shows how many results were written. Each line of `results.txt` is:

```
INPUT   STATUS   steps=N
```

- `ACCEPTED`: a machine reached its accept state (for a union, either machine).
- `REJECTED`: the machine rejected (for a union, both machines rejected).
- `LOOPING`: no answer after 100,000 steps. The machine may loop forever or may just need more steps; we can't tell in general (the halting problem).

For the empty string, the `INPUT` column is blank.

### Examples

```sh
# One machine
./tm rr 000111 machines/zeros_then_ones.tm        # ACCEPTED   steps=28
./tm rr 000011111 machines/zeros_then_ones.tm     # REJECTED   steps=53
./tm rr 0110 machines/starts_with_1.tm            # LOOPING    steps=100000

# Union: FIFO gets stuck on starts_with_1, round robin finds the answer
./tm fifo 0110 machines/starts_with_1.tm machines/even_ones.tm   # LOOPING    steps=100000
./tm rr 0110 machines/starts_with_1.tm machines/even_ones.tm     # ACCEPTED   steps=10

# Every string up to length 4 (31 strings), using threads
./tm rr -all 4 machines/starts_with_1.tm machines/even_ones.tm
cat results.txt
```

## Machine File Format

One item per line. `#` starts a comment, and empty lines are ignored. States are numbered from 0.

```
# even_ones.tm : accepts strings with an even number of 1s
states 4
start 0
accept 2
reject 3          # optional: leave it out if the machine never rejects

# state read write move next
0 0 0 R 0
0 1 1 R 1
0 _ _ R 2
1 0 0 R 1
1 1 1 R 0
1 _ _ R 3
```

Symbols are `0`, `1`, and `_` (blank). Moves are `L` or `R`. A (state, symbol) pair with no rule makes the machine reject.

## Test Machines

The `machines/` folder contains four machines:

| Machine | Accepts | On other strings |
|---|---|---|
| `even_ones.tm` | an even number of 1s | rejects |
| `zeros_then_ones.tm` | 0ⁿ1ⁿ, n ≥ 0 | rejects |
| `starts_with_1.tm` | strings that start with 1 | runs forever |
| `ends_with_0.tm` | strings that end with 0 | runs forever |

We checked every pair of machines, as a union, on every string up to length 10 (32,752 runs) against answers computed directly in C: all matched.

## Current Limitations

We couldn't make our program do everything we wanted it to. Due to the difficulty of the project and the time constraints put upon us, we were only able to get to doing Union. We were still able to get all 3 of the requirements met. Maybe in the future we can continue to add on to this project to make it prettier and be able to handle more constructions.

Specifically:

- Only single machines and unions of two machines are supported; concatenation is not implemented yet.
- Round robin gives each machine one step per turn.
- The step limit is fixed at 100,000.
- The tape holds the input plus one blank cell on the left and two on the right. Machines must not move past these cells (our test machines don't).
- `-all` with a machine that runs forever is slow for large `N`: every looping input runs the full 100,000 steps.

## Sources

Some outside sources used:

**Storing Turing machine descriptions** (the `.tm` format):
- The rule format (current state, symbol read, symbol written, direction, next state) follows the syntax of Anthony Morphett's online Turing machine simulator: https://people.irisa.fr/Francois.Schwarzentruber/turing_machine_simulator/help_turing_machine_syntax.html
- Programming Praxis, "A Turing Machine Simulator": https://programmingpraxis.com/2009/03/27/

**Running one step of a Turing machine** (`step()` in `machine.c`):
- Open Logic Project Turing machine simulator: https://turing.openlogicproject.org/

**Reading machine files line by line** (`getline` in `translator.c`):
- https://stackoverflow.com/questions/3501338/c-read-file-line-by-line/3501681#3501681
- https://www.man7.org/linux/man-pages/man3/getline.3.html

**Large arrays** (`static` arrays in `main.c`): we were having problems allocating too much memory for our arrays, and making the arrays static is a good solution:
- https://stackoverflow.com/questions/7902228/segmentation-fault-large-arrays

**Makefile:**
- https://stackoverflow.com/questions/1484817/how-do-i-make-a-simple-makefile-for-gcc-on-linux

**Scheduler and threads:**
- Scheduler adapted from the CSC-213 Worm lab.
- Worker threads adapted from the CSC-213 Password Cracker lab.

**Used in an earlier version of the code:**
- Growing the tape on demand: https://stackoverflow.com/questions/3536153/c-dynamically-growing-array and https://www.strchr.com/dynamic_arrays
- Command-line options with `getopt`: https://sourceware.org/glibc/manual/latest/html_mono/libc.html#Getopt

**Testing:**
- AddressSanitizer (a testing tool, not part of the code): https://clang.llvm.org/docs/AddressSanitizer.html

**Course:**
- CSC 213 course materials, Grinnell College, Fall 2026.
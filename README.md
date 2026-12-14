# Multithreading and Synchronisation

[![CI](https://github.com/Wincerys/Multithreading-and-Synchronisation/actions/workflows/ci.yml/badge.svg)](https://github.com/Wincerys/Multithreading-and-Synchronisation/actions/workflows/ci.yml)

Two small C++17 programs, written for a university assignment, that copy data
using POSIX threads (pthreads):

| Program | What it does | Synchronisation |
|---|---|---|
| `Task1/mmcopier` | Copies up to *n* files from one directory to another, one thread per file | A mutex around console output; the copies share nothing |
| `Task2/mscopier` | Copies a text file line by line through a bounded queue, using *n* reader and *n* writer threads | A mutex and two condition variables (producer/consumer) |

> This is coursework shared as a portfolio piece. If you are taking a similar
> course, don't submit this code as your own.

## Requirements

- Linux (or WSL on Windows)
- `g++` 9+ or `clang++` 10+ (C++17 and `<filesystem>`)
- `make`

## Build

```sh
make            # builds Task1/mmcopier and Task2/mscopier
make clean      # removes binaries and test output
```

Use another compiler with `make CXX=clang++`.

## Run

### mmcopier

```sh
./Task1/mmcopier <n> <source_dir> <destination_dir>
```

- `n`: how many files to copy, from 1 to 10. One thread copies each file.
- `source_dir`: the directory to copy from. Only regular files are copied, taken in name order.
- `destination_dir`: the directory to copy into. It is created if it doesn't exist.

```sh
./Task1/mmcopier 10 Task1/source_dir Task1/destination_dir
```

### mscopier

```sh
./Task2/mscopier <n> <source_file> <destination_file>
```

- `n`: the number of reader threads, and also of writer threads, from 1 to 10.

The output file is a byte-for-byte copy of the input.

```sh
./Task2/mscopier 10 Task2/dictionary.txt Task2/target.txt
```

To make a larger input file, use `Task2/generate_text.sh`. It prints random
lines from `dictionary.txt`:

```sh
./Task2/generate_text.sh 100000 > big.txt
./Task2/mscopier 8 big.txt big-copy.txt
```

## Tests

```sh
make test       # build, then run run_tests.sh
make tsan       # rebuild with ThreadSanitizer and run the same tests
```

`run_tests.sh` runs:
- **mmcopier** with 1, 5 and 10 threads, and checks every copied file.
- **mscopier** with 1, 2, 5 and 10 threads, on four inputs: the dictionary, a
  200,000-line file, a file shorter than the queue, and an empty file. Each
  combination runs several times to shake out races.

A run fails if the output differs from the input, if the program exits with an
error, or if it doesn't finish within the time limit (which catches deadlocks).
The script also checks that both programs reject bad arguments.

You can tune it with environment variables, e.g. `REPEAT=20 TIMEOUT=60 make test`.

GitHub Actions runs the tests with both `g++` and `clang++`, and again under
ThreadSanitizer, on every push.

## How the synchronisation works

### Task 1: mmcopier

1. `main` validates the arguments and makes a list of the first *n* files in
   the source directory.
2. It builds one `CopyJob` (source path, destination path, result) per file,
   then starts one thread per job with `pthread_create`.
3. Each thread copies its own file with `std::filesystem::copy_file`, so the
   threads share no data and need no lock for the copy itself.
4. The only shared resource is the console. Each thread prints its progress
   line while holding `outputMutex`, so lines from different threads can't be
   interleaved.
5. `main` joins every thread. The exit status is non-zero if any copy failed.

### Task 2: mscopier

This is the classic bounded-buffer producer/consumer problem. The reader
threads (producers) read lines from the input into `sharedQueue`, which holds
at most 20 lines. The writer threads (consumers) take lines from the queue and
write them out.

| Primitive | Purpose |
|---|---|
| `queueMutex` | Guards the queue, both file streams and the `readingDone` flag |
| `queueNotEmpty` | Writers wait on it while the queue is empty. A reader signals it after every push |
| `queueNotFull` | Readers wait on it while the queue is full. A writer signals it after every pop |

The output keeps the input's line order with no counters or sorting. Reading a
line and pushing it happen together under `queueMutex`, so lines enter the
FIFO queue in file order. Popping a line and writing it also happen together
under the same lock, so lines reach the output file in the order they left the
queue.

Shutdown works like this. The reader that reaches end of input sets
`readingDone` and broadcasts on both condition variables. Every waiting thread
wakes up and re-checks its condition. Readers then exit, and writers exit once
the queue is empty.

> **Fixed since submission:** the original version woke writers only once the
> queue was full, and readers only once it was empty. It also never woke
> readers still waiting when the input ran out, so with several threads it
> could hang forever. The test suite reproduces this with the old code.

## Project layout

```
.
├── Makefile
├── run_tests.sh              # test runner used by `make test` and CI
├── Task1/
│   ├── mmcopier.cpp
│   └── source_dir/           # sample input: source1.txt … source10.txt
├── Task2/
│   ├── mscopier.cpp
│   ├── dictionary.txt        # sample input: 10,000 words, one per line
│   └── generate_text.sh      # makes larger random inputs
└── .github/workflows/ci.yml
```

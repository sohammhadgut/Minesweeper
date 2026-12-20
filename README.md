# Minesweeper (C++17 / DS2003)

A modular C++17 Minesweeper game built with hand-written data structures for **DS2003: Fundamentals of Data Structures and Algorithms**. It ships with an optional **SFML 2** desktop GUI and automatically falls back to a playable **terminal interface** when SFML is not installed.

All game logic, board generation, logical solving, and persistence live outside the GUI layer and are covered by automated CTest suites.

---

## Features

- **Classic & Custom boards**
  - **Easy:** 9 × 9, 10 mines
  - **Medium:** 16 × 16, 40 mines
  - **Hard:** 30 × 16, 99 mines
  - **Expert:** 30 × 20, 120 mines
  - **Custom:** 5–50 columns, 5–30 rows, 1 to `min(cells - 9, 25% of cells)` mines
- **First-click safety & deterministic seeds** — mines are placed after the first reveal, excluding the clicked cell and its 8 neighbors, reproducible from the board seed.
- **3-level logical solver & hints** — constraint counting (Level 1), subset subtraction (Level 2), and frontier backtracking with mine probabilities (Level 3), plus human-readable explanations for hints.
- **Guess-free generator** — bounded-retry generation (`GuessFreeGenerator`) verified by the logical solver, with deterministic first-click-safe fallback if the attempt/time budget expires.
- **Offline persistence** — per-difficulty resumable saves with FNV-1a checksum validation and move replay, persistent settings, aggregate statistics, and per-difficulty top-time leaderboards.
- **Customizable desktop UI** — 6 themes (`light`, `dark`, `ocean`, `forest`, `sunset`, `lavender`), 3 text sizes, toggleable animations, configurable press-and-hold duration, pan/zoom camera, and swapped click mode.
- **Benchmarking CLI** — measures solver win rate, guesses, recursion nodes, normal vs. guess-free generation time, and dense vs. sparse mine-storage memory/lookup cost, exporting CSV.

---

## Quick Start

### Prerequisites

- C++17 compiler (`clang++`, `g++`, or MSVC)
- CMake 3.16+
- *(Optional)* SFML 2.6 (`graphics`, `window`, `system`) for the desktop GUI

### Build & Run

#### macOS (Homebrew)

```sh
brew install cmake sfml@2
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix sfml@2)"
cmake --build build --parallel
./build/minesweeper_app
```

#### Ubuntu / Debian

```sh
sudo apt install cmake g++ libsfml-dev
cmake -S . -B build
cmake --build build --parallel
./build/minesweeper_app
```

#### Windows (vcpkg)

Install SFML 2 via vcpkg, configure with the vcpkg toolchain file, and build:

```sh
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="<path-to-vcpkg>/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
.\build\Release\minesweeper_app.exe
```

#### Terminal fallback (no SFML required)

If SFML is not found during configuration, `minesweeper_app` builds with the terminal UI automatically.

Pass `-DMINESWEEPER_BUILD_TESTS=OFF` to skip building test executables.

### Smoke Check

```sh
./build/minesweeper_app --smoke-test
```

With SFML enabled, renders a hidden frame and exits; without SFML, exits immediately with status `0`.

---

## Controls

### Desktop (SFML)

| Input | Action |
| --- | --- |
| Left click | Reveal cell (or chord on a revealed number) |
| Right click | Toggle flag |
| Hold left click | Secondary action (flag in Reveal mode, reveal in Flag mode) |
| `X` or mode pill | Swap left- and right-click actions |
| `V`, then `Up` / `Down` + `Enter` | Open and select difficulty |
| Middle drag or `Space` + left drag | Pan board |
| `+` / `-` | Zoom in / out |
| `0` or **Fit** button | Fit board to viewport |
| `H` | Highlight a provably safe hint with explanation |
| `N` | Start a new game |
| `T` | Cycle through the 6 color themes |
| `A` | Toggle animations |
| `[` / `]` | Decrease / increase press-and-hold duration |
| `,` / `.` | Decrease / increase default zoom |
| `Esc` | Close active overlay or return to Home |

Mouse-wheel zoom is intentionally disabled. Theme, hold duration, animations, default zoom, text size (`Small`, `Medium`, `Large`), and stats reset are all accessible on the **Settings** screen.

### Terminal Fallback

| Command | Action |
| --- | --- |
| `n` | Start a new Easy game |
| `r <cell>` | Reveal cell by printed cell index |
| `f <cell>` | Toggle flag on cell by printed cell index |
| `q` | Quit |

---

## Running Tests

```sh
ctest --test-dir build --output-on-failure
```

| Test target | Covers |
| --- | --- |
| `phase1_tests` | Board, dense vs. sparse storage, RNG, custom difficulty validation |
| `phase2_tests` | `Stack`, `CircularQueue`, `FloodFill`, `Game` rules, undo/redo `History` |
| `phase3_tests` | Logical solver (Levels 1–3), `MinHeap`, hints, guess-free generator |
| `phase4_tests` | `LinkedList` move log, save/replay & checksums, `HashMap`, `BinarySearchTree` scoreboard, statistics, settings |
| `phase5_tests` | Camera, input tracker, layout, custom setup dialog, controller flows |
| `phase6_tests` | Animations, theme crossfade, controller integration |
| `phase7_tests` | Benchmark runner and CSV export |

---

## Benchmarking

```sh
./build/minesweeper_benchmark --games 10 --output build/benchmark.csv --seed 12345
```

Supported flags:

- `--games <n>` — games per difficulty (default: `3`)
- `--output <path>` — output CSV path (default: `benchmark.csv`)
- `--seed <n>` — base PRNG seed (default: `7000`)
- `--cols <n> --rows <n> --mines <n>` — optional custom board configuration

---

## Data Structures & Algorithms

Custom containers in `include/ds/`:

| Structure | File | Role |
| --- | --- | --- |
| `ds::Stack` | `include/ds/stack.hpp` | Engine snapshot undo/redo history and solver decision tracking |
| `ds::CircularQueue` | `include/ds/queue.hpp` | BFS flood fill and solver connected-component discovery |
| `ds::MinHeap` | `include/ds/min_heap.hpp` | Solver frontier variable ordering and benchmark guess selection |
| `ds::LinkedList` | `include/ds/linked_list.hpp` | Ordered move log for save serialization and replay |
| `ds::BinarySearchTree` | `include/ds/bst.hpp` | Ordered per-difficulty scoreboard times (in-order traversal) |
| `ds::HashMap` | `include/ds/hash_map.hpp` | Separate-chaining hash table for themes, statistics, and scoreboards |
| `ds::SparseMatrix` | `include/ds/sparse_matrix.hpp` | Sorted-triplet sparse mine storage with binary-search lookup (tested & benchmarked) |

Key algorithms:

- **Fisher–Yates shuffle** — seeded mine placement (`src/engine/board.cpp`)
- **BFS** — flood-fill cell reveals (`src/engine/flood.cpp`) and solver frontier components (`src/engine/solver.cpp`)
- **Constraint propagation & backtracking** — Level 1 counting, Level 2 subset subtraction, Level 3 frontier enumeration (`src/engine/solver.cpp`)
- **FNV-1a checksum** — save integrity verification (`src/services/storage.cpp`)

For detailed algorithm walkthroughs and the full DS2003 syllabus audit, see:

- [`docs/ALGORITHMS.md`](docs/ALGORITHMS.md)
- [`docs/DS_ALGO_USAGE.md`](docs/DS_ALGO_USAGE.md)

---

## Project Structure

```text
.
├── CMakeLists.txt
├── docs/
│   ├── ALGORITHMS.md       # Detailed algorithm notes
│   └── DS_ALGO_USAGE.md    # DS2003 syllabus usage audit
├── include/
│   ├── app/                # Headless controller header
│   ├── ds/                 # Hand-written data structures
│   ├── engine/             # Board, game rules, flood fill, generator, solver, history
│   ├── gui/                # Camera, input, layout, animation, typography, renderer
│   └── services/           # Storage, scoreboard, statistics, settings, themes, benchmark
├── src/
│   ├── app/                # Controller, SFML/terminal main, benchmark CLI
│   ├── engine/
│   ├── gui/
│   └── services/
└── tests/                  # phase1_tests.cpp – phase7_tests.cpp
```

## Runtime Data

When run, the app stores local offline state in the current working directory (gitignored):

- `minesweeper.<Difficulty>.save` — resumable game state and move replay
- `minesweeper.settings` — theme, controls, zoom, and text size
- `minesweeper.statistics` — aggregate play statistics
- `minesweeper.scoreboard` — top-time records per difficulty

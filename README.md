# DS2003 Minesweeper

A C++17 Minesweeper game built for **DS2003: Fundamentals of Data Structure and Algorithms**. The desktop interface uses SFML 2.6 when available. The same app target provides a terminal version when SFML is not installed. Game rules, generation, solving, and saved data are handled outside the GUI.

## Run the app on macOS

Install CMake and SFML 2 with Homebrew:

```sh
brew install cmake sfml@2
```

From this project directory, configure, build, and launch:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix sfml@2)"
cmake --build build --parallel
./build/minesweeper_app
```

If CMake reports that SFML was not found, the build still succeeds and starts the terminal game. To run its simple smoke check:

```sh
./build/minesweeper_app --smoke-test
```

With SFML enabled, the smoke check draws a hidden frame and exits. Without SFML, it exits immediately with status 0.

### Other platforms

On Ubuntu or Debian, install `cmake`, `g++`, and `libsfml-dev`, then use the same CMake configure/build commands and launch `./build/minesweeper_app`.

On Windows, install SFML 2 through vcpkg and configure CMake with the vcpkg toolchain file. Build with `cmake --build build --config Release`; launch `build/Release/minesweeper_app.exe`. Without SFML, the terminal version is built instead.

## Quick play manual

The home screen offers **Continue** when an unfinished save is available, **New Game**, **Stats**, and **Settings**. New Game lets you choose Easy, Medium, Hard, Expert, or configure a custom board.

### Desktop controls

| Input | Action |
|---|---|
| Left click | Reveal a cell; click a revealed number to chord |
| Right click | Toggle a flag |
| Hold left click | Use the secondary action (flag in Reveal mode, reveal in Flag mode) |
| `X` or the in-game mode pill | Swap the left- and right-click actions |
| `V`, then Up/Down and Enter | Open and choose a difficulty |
| Middle drag or Space + left drag | Pan the board |
| `+` / `-` | Zoom in or out |
| `0` or Fit | Fit the board to the window |
| `H` | Show a safe hint and its explanation after the first reveal |
| `N` | Start a new game |
| `T` | Cycle the six themes during a game |
| `A` | Toggle animations |
| `[` / `]` | Decrease / increase press-and-hold duration |
| `,` / `.` | Decrease / increase the default zoom |
| `Esc` | Return to the home screen |

Mouse-wheel zoom is disabled. The Settings screen has clickable controls for theme, hold duration, animation, default zoom, text size (Small, Medium, Large), and resetting statistics. The Stats screen shows totals and top times. The hint panel explains the solver deduction when one is available. Engine snapshot history is implemented and tested, but undo and redo are not exposed in the UI.

The terminal fallback accepts `n` to start an Easy game, `r <cell number>` to reveal, `f <cell number>` to flag, and `q` to quit. It prints cell indexes above the board so you can enter a cell number.

## Saves and local data

The app works offline and writes its files in the current working directory:

- `minesweeper.<Difficulty>.save` — resumable game state and move replay.
- `minesweeper.settings` — preferences such as theme, controls, and text size.
- `minesweeper.statistics` — aggregate results.
- `minesweeper.scoreboard` — best-time records.

These are runtime data, not disposable build output. Keep them to preserve progress and preferences. The benchmark writes CSV only when asked to do so, for example:

```sh
./build/minesweeper_benchmark --games 10 --output build/benchmark.csv --seed 12345
```

## How the project uses the syllabus

The uploaded FDSA syllabus lists six units: data structures and complexity; arrays, searching and sorting; stacks and queues; linked lists; trees; and graphs and hashing. Minesweeper gives these ideas a shared practical setting: a grid is stored and traversed, clues drive deductions, and game records are persisted. The implementation uses selected topics from each unit; it does **not** implement every syllabus topic. The detailed audit is in [`docs/DS_ALGO_USAGE.md`](docs/DS_ALGO_USAGE.md), algorithm explanations in [`docs/ALGORITHMS.md`](docs/ALGORITHMS.md), and viva notes in [`docs/VIVA.md`](docs/VIVA.md).

### Algorithms used

| Algorithm | How the project uses it | Implementation |
|---|---|---|
| Fisher–Yates shuffle | Randomizes eligible cells before placing mines, while keeping the board reproducible from its seed. | `Board::place_mines_excluding` in `src/engine/board.cpp` |
| Breadth-first search (BFS) | Reveals connected empty areas in flood fill; also groups connected solver-frontier cells. | `FloodFill::reveal` in `src/engine/flood.cpp`; component search in `src/engine/solver.cpp` |
| Constraint counting | Uses revealed numbers and adjacent flags/known cells to infer safe cells and mines. | Level 1 deductions in `src/engine/solver.cpp` |
| Constraint subset subtraction | Compares overlapping clue constraints; the difference identifies additional safe cells or mines. | Level 2 deductions in `src/engine/solver.cpp` |
| Recursive backtracking / frontier enumeration | Tries valid mine assignments for constrained frontier cells, then derives per-cell mine probabilities and safe hints. | Level 3 solver in `src/engine/solver.cpp` |
| Min-heap priority ordering | Chooses highly constrained frontier variables early during solver enumeration. | `ds::MinHeap` in `include/ds/min_heap.hpp`, used by `src/engine/solver.cpp` |
| Guess-free generation with bounded retries | Generates boards from reproducible attempt seeds and keeps one only if the logical solver can finish it without guessing; otherwise returns a first-click-safe fallback when the attempt or time budget ends. | `GuessFreeGenerator::generate` in `src/engine/generator.cpp` |
| Binary search | Looks up coordinates in sorted sparse-mine storage and checks sorted solver cell lists. | `std::lower_bound` in `include/ds/sparse_matrix.hpp`; `std::binary_search` in `src/engine/solver.cpp` |
| Binary search tree insertion and in-order traversal | Keeps scoreboard times ordered and retrieves them from fastest to slowest. | `ds::BinarySearchTree` in `include/ds/bst.hpp`; `src/services/scoreboard.cpp` |
| Separate chaining in a hash table | Resolves hash collisions with linked bucket chains for keyed service data. | `ds::HashMap` in `include/ds/hash_map.hpp` |
| Standard-library sorting | Orders solver constraints/results and theme names. The project calls `std::sort`; it does not implement a named textbook sort such as merge sort or quicksort. | `src/engine/solver.cpp` and `src/services/themes.cpp` |
| FNV-1a checksum | Detects corrupted or edited saved-game payloads during load. | `Storage::checksum` in `src/services/storage.cpp` |

The recursive solver search is backtracking over mine assignments, not graph DFS. The detailed usage audit distinguishes algorithms used during normal play from those used only by tests or benchmarks. For example, sparse-board lookup and dense-versus-sparse comparisons are primarily exercised in tests and the benchmark; normal games use dense board storage.

| Syllabus unit | Project connection |
|---|---|
| 1. Data structures and complexity | Board generation uses a seeded random generator. Recursive solver enumeration demonstrates recursion. The benchmark compares dense and sparse storage memory estimates and lookup timings. It does not calculate Big-O/Ω/Θ at runtime. |
| 2. Arrays, searching and sorting | The board is a flat row-major vector exposed as rows and columns. Sparse mine storage uses sorted coordinate entries and binary lookup. Preset and neighbor lookups use linear searches. Textbook bubble, selection, insertion, merge, and quick sort are not implemented. |
| 3. Stacks and queues | Flood fill uses a circular queue for breadth-first revealing. The solver uses a min-heap and recursive search. Two stacks store engine snapshots for undo/redo, though the UI does not expose those actions. |
| 4. Linked lists | A singly linked list stores the ordered move log used to save and replay games. Doubly and circular linked lists are not implemented. |
| 5. Trees | A binary search tree stores ordered best times; in-order traversal returns times in order. The solver uses a heap. The project does not include an AVL tree, expression tree, or preorder/postorder traversal. |
| 6. Graphs and hashing | The board stores each cell's neighbors as an adjacency list. BFS drives flood fill and solver component grouping. A chained hash map backs keyed service data. Adjacency matrices, graph DFS, and open addressing are not implemented. |

Additional course topics such as expression conversion, sparse-matrix transpose, deque, and the standard textbook sorting algorithms are outside this project's implemented scope. The benchmark, automated tests, and documentation are included to make the implemented structures and their limits reviewable.

## Project layout

- `include/ds/` — hand-written stack, queue, heap, list, tree, sparse matrix, and hash map.
- `include/engine/`, `src/engine/` — board, generation, game rules, flood fill, history, and solver.
- `include/services/`, `src/services/` — saves/replay, settings, themes, stats, scoreboard, and benchmark.
- `include/gui/`, `src/gui/` — input, camera, screens, animations, and SFML renderer.
- `include/app/`, `src/app/` — controller, desktop/terminal entry point, and benchmark command.
- `tests/` — phase-organized tests for data structures, engine, services, and UI support.
- `docs/` — detailed algorithm, syllabus usage, and viva references.

## Build options

The core and terminal fallback require only a C++17 compiler and CMake. SFML 2 is optional and enables the desktop window. A system font is loaded from available platform paths; the renderer has font fallbacks. CMake builds the test targets by default; configure with `-DMINESWEEPER_BUILD_TESTS=OFF` to omit those targets.

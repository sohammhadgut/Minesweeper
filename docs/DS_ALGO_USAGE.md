# Data Structure and Algorithm Usage Audit

This report describes the current source, not the original design plan. “Used in game” means an active gameplay, controller, or service path invokes the code. Benchmark and test-only use is identified separately. Textbook algorithm names are not inferred from `std::sort` or other library calls unless the project implements that algorithm itself.

## Part A: DS2003 syllabus topics

| Unit | Topic | Status | Where (file and class/function) | What it does in this game | Evidence (call site or test name) |
|---|---|---|---|---|---|
| 1 | Abstract data types | Used in game | `include/engine/game.hpp`, `engine::Game`; `include/ds/queue.hpp`, `ds::CircularQueue` | Encapsulates board actions and FIFO operations behind public interfaces. | `Game::reveal`; `FloodFill::reveal`; Phase 2 tests |
| 1 | Classification of data structures | Not implemented | — | No classification procedure or runtime feature. | No matching implementation or test |
| 1 | Big-O analysis | Not implemented | Complexity appears in comments, not as an executable analysis feature. | No runtime Big-O calculator. | No matching implementation or test |
| 1 | Big-Omega analysis | Not implemented | — | No lower-bound analysis feature. | No matching implementation or test |
| 1 | Big-Theta analysis | Not implemented | — | No tight-bound analysis feature. | No matching implementation or test |
| 1 | Time-space trade-off | Used only in benchmark/tests | `src/services/benchmark.cpp`, `estimated_memory`, dense/sparse benchmark | Compares estimated memory and lookup time for dense and sparse mine storage. | `BenchmarkRunner::run`; Phase 7 benchmark tests |
| 1 | Recursion | Used in game | `src/engine/solver.cpp`, `ComponentEnumerator::recurse` | Enumerates frontier assignments for solver probability deductions. | `Solver::analyse`; Phase 3 solver tests |
| 2 | 1D arrays | Used in game | `include/engine/board.hpp`, `Board::cells_` | Stores row-major cells and mine data. | `Board::index`; Phase 1 board tests |
| 2 | 2D arrays | Used in game | `src/engine/board.cpp`, `Board::index`, `Board::coordinates` | Presents the row-major cell vector as a rows-by-columns grid. It is not a nested C++ array. | `Board::index`; Phase 1 board tests |
| 2 | Sparse matrix representation | Used only in benchmark/tests | `include/ds/sparse_matrix.hpp`, `ds::SparseMatrix`; `Board` sparse storage | Stores mine locations as sorted coordinate triplets. The normal app constructs dense boards. | `test_board_pair`; Phase 1; dense/sparse benchmark rows |
| 2 | Simple transpose | Not implemented | — | Sparse matrix transpose is not provided. | No matching implementation or test |
| 2 | Fast transpose | Not implemented | — | No counting-based sparse transpose is provided. | No matching implementation or test |
| 2 | Linear search | Used in game | `src/app/controller.cpp`, preset `std::find_if`; `src/engine/board.cpp`, `std::find` | Locates a named difficulty and checks local grid neighbors. | `Controller::select_difficulty`; `Board::excluded_by_first_click` |
| 2 | Binary search | Used only in benchmark/tests | `include/ds/sparse_matrix.hpp`, `SparseMatrix::locate` via `std::lower_bound` | Finds a coordinate in sorted sparse mine triplets. Sparse storage is exercised in the comparison tests and benchmark. | `test_board_pair`; Phase 1; `BenchmarkRunner::run` |
| 2 | Bubble sort | Not implemented | — | No bubble-sort implementation. | No matching implementation or test |
| 2 | Selection sort | Not implemented | — | No selection-sort implementation. | No matching implementation or test |
| 2 | Insertion sort | Not implemented | — | No insertion-sort implementation. | No matching implementation or test |
| 2 | Merge sort | Not implemented | — | No merge-sort implementation. | No matching implementation or test |
| 2 | Quick sort | Not implemented | — | No quick-sort implementation. | No matching implementation or test |
| 3 | Stack operations | Used in game | `include/engine/history.hpp`, `History`; `src/engine/game.cpp`, `Game::record_move` | Records snapshots for engine undo/redo history. The GUI does not expose undo/redo. | `Game::record_move`; Phase 2 history tests |
| 3 | Expression evaluation | Not implemented | — | No expression evaluator. | No matching implementation or test |
| 3 | Infix to postfix | Not implemented | — | No expression conversion. | No matching implementation or test |
| 3 | Prefix conversion | Not implemented | — | No prefix conversion. | No matching implementation or test |
| 3 | Implicit and explicit stack | Used in game | `src/engine/solver.cpp`, recursive enumeration; `include/ds/stack.hpp`, `History` | Solver recursion uses the call stack; explicit `ds::Stack` instances hold game snapshots. | `ComponentEnumerator::recurse`; `History::record`; Phase 2 tests |
| 3 | Recursion using stack | Used in game | `src/engine/solver.cpp`, `ComponentEnumerator::recurse` | Backtracks through candidate mine assignments. | `Solver::analyse`; Phase 3 tests |
| 3 | Queue operations | Used in game | `include/ds/queue.hpp`; `src/engine/flood.cpp`, `FloodFill::reveal` | Enqueues discovered safe cells and processes them FIFO. | `FloodFill::reveal`; Phase 2 flood-fill tests |
| 3 | Circular queue | Used in game | `include/ds/queue.hpp`, `ds::CircularQueue` | Implements flood-fill and solver component worklists. | `FloodFill::reveal`; `find_components`; Phase 2 and 3 tests |
| 3 | Priority queue | Used in game | `include/ds/min_heap.hpp`, `ds::MinHeap`; `src/engine/solver.cpp`, `ComponentEnumerator` | Orders frontier variables by constraint degree during solver enumeration. | `ComponentEnumerator` constructor; Phase 3 solver tests |
| 3 | Deque | Not implemented | — | No deque data structure is used. | No matching implementation or test |
| 4 | Singly linked list | Used in game | `include/ds/linked_list.hpp`, `ds::LinkedList`; `Game::move_log_` | Keeps the ordered move log used by save serialization. | `Storage::from_game`; Phase 4 save/replay tests |
| 4 | Doubly linked list | Not implemented | — | No doubly linked list. | No matching implementation or test |
| 4 | Circular linked list | Not implemented | — | No circular linked list. | No matching implementation or test |
| 4 | Insert/delete/traverse/search operations | Used in game | `include/ds/linked_list.hpp`, `push_back`, `pop_front`, `for_each` | Appends moves, clears history and traverses moves for saves. The list itself has no search method. | `Game::record_move`; `Storage::from_game`; Phase 4 tests |
| 4 | Dynamic memory allocation | Used in game | `std::unique_ptr` in `Controller`, linked-list and tree nodes | Owns the active game and dynamically allocated node structures. | `Controller::new_game`; `LinkedList::push_back`; gameplay and service paths |
| 5 | Tree terminology | Not implemented | — | No tree-terminology feature or runtime operation. | No matching implementation or test |
| 5 | Binary tree | Used in game | `include/ds/bst.hpp`, `BinarySearchTree` | The scoreboard’s ordered tree is a binary search tree. | `Scoreboard::record`; Phase 4 scoreboard tests |
| 5 | Binary search tree | Used in game | `include/ds/bst.hpp`; `src/services/scoreboard.cpp` | Orders completion times for top-time queries. | `Scoreboard::top_times`; Phase 4 scoreboard tests |
| 5 | Tree traversals (inorder, preorder, postorder) | Used in game | `include/ds/bst.hpp`, `in_order` | In-order traversal returns scores in ascending order. Preorder and postorder are not implemented. | `Scoreboard::top_times`; Phase 4 scoreboard tests |
| 5 | AVL tree | Not implemented | — | Scoreboard tree is not self-balancing. | `include/ds/bst.hpp`; no AVL tests |
| 5 | Expression tree | Not implemented | — | No expression tree. | No matching implementation or test |
| 5 | Heap tree | Used in game | `include/ds/min_heap.hpp`, `ds::MinHeap` | Maintains priority order for solver frontier variable selection. | `ComponentEnumerator`; Phase 3 solver tests |
| 6 | Graph representation (adjacency list) | Used in game | `Board::neighbours_` in `include/engine/board.hpp` | Stores each grid cell’s adjacent cells. | `Board::build_neighbours`; flood fill and solver |
| 6 | Graph representation (adjacency matrix) | Not implemented | — | The grid graph is not stored as a matrix. | No matching implementation or test |
| 6 | BFS | Used in game | `src/engine/flood.cpp`, `FloodFill::reveal`; solver component walk | Reveals connected zero regions and groups solver frontier cells. | Phase 2 flood-fill tests; Phase 3 solver tests |
| 6 | DFS | Not implemented | — | Solver assignment search is recursive backtracking, not graph DFS. | No DFS implementation or test |
| 6 | Hash tables | Used in game | `include/ds/hash_map.hpp`, `ds::HashMap` | Indexes themes, settings-related services, stats, and score trees by key. | `StatisticsStore::record`; `Scoreboard::record`; Phase 4 tests |
| 6 | Collision resolution by chaining | Used in game | `include/ds/hash_map.hpp`, bucket node chains | Resolves collisions with singly linked bucket chains. | `HashMap::insert_or_assign`; service tests |
| 6 | Collision resolution by open addressing | Not implemented | — | Hash-map collisions do not use probing. | No matching implementation or test |

### Part A summary counts

“Used” combines `Used in game` and `Used only in benchmark/tests`; “not used” combines `Implemented, not used at runtime` and `Not implemented`.

| Unit | Topics | Used | Not used |
|---|---:|---:|---:|
| 1 | 7 | 3 | 4 |
| 2 | 12 | 5 | 7 |
| 3 | 10 | 6 | 4 |
| 4 | 5 | 3 | 2 |
| 5 | 7 | 4 | 3 |
| 6 | 7 | 4 | 3 |
| **Total** | **48** | **25** | **23** |

## Part B: external structures, algorithms, and libraries

| Name | Category | Where | Why it is used | Could a syllabus structure replace it? (Yes/No and how) |
|---|---|---|---|---|
| `std::vector` | STL container | Board, solver, animation, services | Contiguous resizable storage for cells, worklists, moves, and results. | Yes. A 1D array can replace fixed-size board storage; dynamic vectors are more suitable for variable result lists. |
| `std::map` | STL container | `src/engine/solver.cpp`, `find_components`, `ComponentEnumerator` | Maps cell indexes to local frontier positions in sorted key order. | Yes. The project `ds::HashMap` can replace lookup maps, but does not preserve sorted keys. |
| `std::set` | STL container | `src/engine/solver.cpp`, constraint subset/deduction logic | Stores sorted unique constraint cells and supports set difference. | Yes. Sorted vectors can represent these sets; membership and difference logic need explicit implementations. |
| `std::queue` | STL container adaptor | `AnimationTimeline::detonation_order` | FIFO BFS worklist. | Yes. Replace with `ds::CircularQueue`. |
| `std::unique_ptr` | STL ownership utility | Controller and custom node structures | Gives single-owner lifetime for games and linked nodes. | No direct syllabus structure replaces ownership semantics; raw pointers could model links but require manual lifetime handling. |
| `std::optional` | STL value wrapper | Storage parsing, game hints, UI selections | Represents a value that may be absent without a separate validity flag. | No direct syllabus structure; a tagged record could model this, with more manual checks. |
| `std::future` / `std::async` | Concurrency library | `Controller::new_game`, `finish_guess_free_generation` | Runs large guess-free board generation off the UI thread and polls completion. | No. A queue does not provide worker execution or result synchronization. |
| Mutexes / condition variables | Synchronization primitives | Not used | No explicit mutex or condition variable exists. | Not applicable. |
| `std::sort`, `std::find`, `std::find_if`, `std::lower_bound` | STL algorithms | Solver, themes, controller, sparse matrix | Sorts constraints and themes, performs linear lookup and binary lookup in sorted triplets. | Yes. Handwritten linear/binary search and textbook sorting routines could replace specific calls; the source does not implement bubble/selection/insertion/merge/quick sort. |
| `std::mt19937_64` and `std::uniform_int_distribution` | Random library | `include/engine/rng.hpp`, `engine::Random` | Produces reproducible mine-placement choices from a seed. | Yes. A custom PRNG could replace the generator, but should preserve explicit seeding and unbiased range selection. |
| Custom random generator | Random algorithm | Not present | The engine wraps the standard Mersenne Twister; there is no second custom PRNG. | Not applicable. |
| FNV-1a 64-bit | Checksum algorithm | `src/services/storage.cpp`, `Storage::checksum` | Detects corrupted or edited save payloads. | No. Syllabus search/sort/graph structures are not checksums; another checksum could replace it. |
| Particle system | Graphics algorithm | Not present | Current animation cues draw shapes over cells; there is no particle pool or particle simulation. | No. Queues may schedule effects but do not replace particle physics/rendering. |
| Easing/interpolation | Animation math | `Renderer::draw_mode_pill`; animation progress in `AnimationTimeline` | Uses linear interpolation for the pill marker and linear progress/fade values. No easing curve is implemented. | No. This is scalar animation math, not a syllabus data structure. |
| Text and file formats | Persistence formats | Settings key/value text; stats and scores TSV; saves `DS2003_SAVE_V1/V2` with FNV-1a checksum; benchmark CSV | Stores preferences, game replay, stats, scoreboards, and benchmark output offline. | No. File-format parsing is separate from the syllabus structures, though the project’s lists/maps hold parsed records. |
| SFML 2 | Graphics library | `src/app/main.cpp`, `src/gui/renderer.cpp` | Creates the desktop window, polls events, draws tiles/shapes/text, and displays frames. | No. A queue can represent events in tests, but cannot provide a native window or GPU-backed drawing. |

The source does not use `std::unordered_map`, `std::unordered_set`, or `std::deque`; the project's own `ds::HashMap` is separate from the STL hash containers.

## Part C: takeaways

The project uses 25 of the 48 listed syllabus topics in gameplay or benchmark/test paths. It does not implement textbook sorting algorithms, sparse transpose, expression conversion/evaluation, deque, AVL tree, adjacency matrix, DFS, open addressing, or a particle system. The History stacks still record snapshots during engine moves, but the GUI exposes no undo/redo controls. Sparse board storage is compared in the benchmark/tests; normal app games use dense storage.

### Ten lines for the viva

1. The board stores cells in one row-major vector and computes a cell index from its row and column.
2. Each cell’s grid neighbors form an adjacency list for the board graph.
3. Flood fill uses a circular queue to reveal connected safe cells breadth-first.
4. The solver applies local deductions and recursively enumerates constrained frontier assignments.
5. A min-heap orders solver variables by how many constraints involve them.
6. The game move log is a singly linked list, and the History object records snapshots on two stacks.
7. The GUI does not offer undo or redo, but the engine history remains active and tested.
8. The scoreboard uses a binary search tree so in-order traversal returns times in ascending order.
9. The service hash map resolves collisions with separate chaining.
10. Seeded `std::mt19937_64` generation, SFML rendering, and asynchronous generation are external library facilities, not DS2003 structures.

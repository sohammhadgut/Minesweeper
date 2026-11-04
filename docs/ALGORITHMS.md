# Algorithms and Data Structures

This document records the complete implementation. Each section follows the
required eight-part explanation template. Plain language comes first; the
formal complexity notation follows it.

## Stack

### 1) Problem it solves in this game

The future controller needs undo and redo histories, and the Level 3 solver
needs a last-in-first-out backtracking choice list. Phase 1 supplies the
container used by those later algorithms.

### 2) Why this structure or algorithm

A stack matches “reverse the newest move first” directly. A queue would remove
the wrong item, and `std::vector` would hide the required data-structure work.
The implementation uses a dynamic array so the top is cache-friendly.

### 3) How it works step by step

1. `push` appends an item to the vector.
2. `top` reads the last item without removing it.
3. `pop` removes that last item.
4. The vector grows automatically when its capacity is exhausted.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

Suppose moves are `(1,1)`, `(1,2)`, then `(2,2)`.

```text
after push (1,1): [(1,1)]
after push (1,2): [(1,1), (1,2)]  top=(1,2)
after push (2,2): [(1,1), (1,2), (2,2)]
after pop:         [(1,1), (1,2)]  redo receives (2,2) later
```

### 5) Time and space complexity with a short justification

`top`, `pop`, and `empty` are O(1). `push` is amortized O(1), with O(n) only
when a resize copies n items. `clear` is O(n), and storage is O(n).

### 6) Where it lives in the code (file and function)

`include/ds/stack.hpp`, `ds::Stack::push`, `top`, `pop`, and `clear`.

### 7) Syllabus unit

Unit 3.

### 8) Two likely viva questions with model answers

**Q: Why is a stack appropriate for undo?** A: The most recent action must be
undone first, exactly the LIFO rule.

**Q: Why is push amortized O(1)?** A: Most pushes append immediately. An
occasional doubling costs O(n), but that cost is spread over the many pushes
that the new capacity supports.

## Circular queue

### 1) Problem it solves in this game

Flood fill visits cells in breadth-first order, and later the solver and
animation system need FIFO worklists.

### 2) Why this structure or algorithm

A circular queue avoids shifting all remaining cells after each dequeue. A
linked queue was rejected because its allocation per cell is slower and less
cache-friendly; a stack would produce depth-first rather than breadth-first
exploration.

### 3) How it works step by step

1. `front_` points to the oldest item.
2. New items go at `(front_ + size_) % capacity`.
3. Removing advances `front_` modulo capacity.
4. When full, items are copied in logical FIFO order to a doubled buffer.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

Starting at `(1,1)` on a board whose mines block `(0,0)` and `(2,2)`:

```text
queue after seed: [(1,1)]
pop (1,1), enqueue safe neighbours: [(0,1),(0,2),(1,0),(1,2),(2,0),(2,1)]
pop (0,1), enqueue its new safe neighbour: [(0,2),(1,0),(1,2),(2,0),(2,1)]
```

The queue always contains the next shallowest frontier.

### 5) Time and space complexity with a short justification

Push, pop, front, and empty are amortized O(1); resizing is O(n). Storage is
O(n), where n is the largest worklist size.

### 6) Where it lives in the code (file and function)

`include/ds/queue.hpp`, `ds::CircularQueue::enqueue`, `pop`, and `front`.

### 7) Syllabus unit

Unit 3.

### 8) Two likely viva questions with model answers

**Q: Why not erase from the front of a vector?** A: Erasing shifts every
remaining item and makes each dequeue O(n).

**Q: What does circular mean?** A: The logical end wraps to index zero using
modulo arithmetic, reusing freed slots.

## Min-heap

### 1) Problem it solves in this game

The solver will select the lowest-risk guess or the most constrained frontier
cell without scanning every candidate each time.

### 2) Why this structure or algorithm

A heap gives a useful minimum quickly. A sorted vector would make insertion
O(n), while an unsorted vector would make every minimum search O(n).

### 3) How it works step by step

1. Append a candidate at the end of the array.
2. Swap it upward while it is smaller than its parent.
3. Read the root as the minimum.
4. Move the last item to the root after removal and sift it downward.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

Risk candidates are `(0,1):3`, `(1,2):1`, `(2,2):2`.

```text
push 3: [3]
push 1: [1,3]
push 2: [1,3,2]
pop 1: [2,3]
```

The solver examines `(1,2)` first.

### 5) Time and space complexity with a short justification

`top` is O(1), `push` and `pop` are O(log n) because an item moves at most one
heap height, and storage is O(n).

### 6) Where it lives in the code (file and function)

`include/ds/min_heap.hpp`, `ds::MinHeap::push`, `top`, and `pop`.

### 7) Syllabus unit

Units 3 and 5.

### 8) Two likely viva questions with model answers

**Q: Is a heap fully sorted?** A: No. It guarantees only parent-before-child
ordering, which is enough to expose the minimum.

**Q: Why is removal logarithmic?** A: The replacement travels down at most the
height of a complete binary tree, which is log n.

## Binary-search tree

### 1) Problem it solves in this game

Later scoreboard code needs ordered completion times and in-order traversal for
the best ten records.

### 2) Why this structure or algorithm

The BST naturally preserves order while accepting inserts. A hash table is
excellent for lookup but has no sorted traversal; a sorted array makes inserts
expensive. This Phase 1 BST is intentionally basic; an AVL version can keep
height small when a workload needs it.

### 3) How it works step by step

1. Compare the new key with the current node.
2. Recurse left for a smaller key or right for a larger key.
3. Stop at an empty child and create a node.
4. Visit left, node, right to produce sorted output.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

Times `42`, `18`, and `27` seconds arrive:

```text
insert 42: 42
insert 18:   42
            /
           18
insert 27:   42       in-order: 18,27,42
            /
           18
             \
              27
```

### 5) Time and space complexity with a short justification

Insert and lookup are O(h), where h is tree height; in-order traversal is
O(n); storage is O(n). A sorted insertion order can make h=n, motivating an
optional AVL improvement in a later service phase.

### 6) Where it lives in the code (file and function)

`include/ds/bst.hpp`, `insert`, `contains`, and `in_order`.

### 7) Syllabus unit

Unit 5.

### 8) Two likely viva questions with model answers

**Q: What makes a BST search fast?** A: Each comparison discards one subtree
when the tree is reasonably balanced.

**Q: What is the worst case?** A: A chain has h=n, so insertion and search are
O(n); balancing avoids that shape.

## Sparse matrix

### 1) Problem it solves in this game

It stores only mine coordinates so the benchmark can compare sparse storage to
the dense board array.

### 2) Why this structure or algorithm

Mines are a minority of cells on normal boards, so triplets save memory. A
dense matrix was retained as the primary game representation because direct
indexing is faster; a hash set was rejected here because sorted triplets make
the storage layout and binary search explicit for the course.

### 3) How it works step by step

1. Keep triplets sorted by `(row,column)`.
2. Binary-search the first possible position for a coordinate.
3. Return its value if present, otherwise the default zero.
4. Insert or erase while preserving sorted order.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

Mines at `(0,3)` and `(2,1)`:

```text
after set: [(0,3,1)]
after set: [(0,3,1),(2,1,1)]
get (1,1): absent -> 0
get (2,1): present -> 1
```

### 5) Time and space complexity with a short justification

Lookup is O(log t) by binary search. Insert and erase are O(t) because later
triplets may shift. Storage is O(t), with t stored non-default entries.

### 6) Where it lives in the code (file and function)

`include/ds/sparse_matrix.hpp`, `SparseMatrix::locate`, `get`, and `set`.

### 7) Syllabus unit

Unit 2.

### 8) Two likely viva questions with model answers

**Q: When is sparse storage useful?** A: When most matrix values are the same
default, so omitted values outweigh lookup overhead.

**Q: Why sort triplets?** A: Binary search needs a monotonic ordering and uses
less memory overhead than one object per possible cell.

## Linked list

### 1) Problem it solves in this game

Move logs and animation timelines need ordered items and cheap append operations.

### 2) Why this structure or algorithm

A singly linked list demonstrates pointer-based sequential storage and gives
O(1) front and back insertion with a tail pointer. A vector was rejected for
the required Unit 4 demonstration, although vectors are often faster for
random access.

### 3) How it works step by step

1. Each node owns its successor with a smart pointer.
2. `head_` identifies the first node and `tail_` the last.
3. Append links the new node after the tail.
4. Traversal follows `next` until null.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
append reveal(1,1): head -> [reveal(1,1)] -> null
append flag(2,2):   head -> [reveal(1,1)] -> [flag(2,2)] -> null
prepend chord(1,2): head -> [chord(1,2)] -> [reveal(1,1)] -> [flag(2,2)]
```

### 5) Time and space complexity with a short justification

Front and back insertion are O(1) because both ends are stored. Traversal and
clear are O(n), and each node uses O(1) additional space, for O(n) total.

### 6) Where it lives in the code (file and function)

`include/ds/linked_list.hpp`, `push_front`, `push_back`, and `for_each`.

### 7) Syllabus unit

Unit 4.

### 8) Two likely viva questions with model answers

**Q: Why keep a tail pointer?** A: Without it, append would scan n links and
be O(n); with it, append is O(1).

**Q: What is a linked-list drawback?** A: Nodes are not contiguous, so random
access is O(n) and cache locality is weaker than a vector's.

## Chained hash map

### 1) Problem it solves in this game

Themes, save slots, and per-difficulty statistics need key-to-value lookup.

### 2) Why this structure or algorithm

Hashing gives expected constant-time lookup. Chaining handles collisions without
requiring tombstones. A tree gives ordering but slower expected lookup, and
`std::unordered_map` was rejected because this is a hand-written Unit 6
requirement.

### 3) How it works step by step

1. Hash a key and reduce it to a bucket index.
2. Walk that bucket's linked chain comparing keys.
3. Update an existing value or prepend a new node.
4. Double buckets when the load factor approaches 0.75 and re-chain nodes.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
insert "theme" -> "dark": bucket 3: [theme,dark]
insert "save"  -> "A":    bucket 3: [save,A] -> [theme,dark]
find "theme": walk save, then return dark
```

The board size is unrelated; the example uses two settings associated with a
4x4 sample board.

### 5) Time and space complexity with a short justification

Expected insert, find, and erase are O(1) with bounded load; worst-case is
O(n) if keys collide. Rehash is occasionally O(n). Storage is O(n).

### 6) Where it lives in the code (file and function)

`include/ds/hash_map.hpp`, `insert_or_assign`, `find`, `erase`, and
`ensure_capacity`.

### 7) Syllabus unit

Unit 6.

### 8) Two likely viva questions with model answers

**Q: What is a collision?** A: Different keys produce the same bucket index.
Chaining stores both in a linked chain and compares the full keys.

**Q: Why rehash?** A: A smaller average chain keeps expected operations close
to O(1) as the table grows.

## Flat board, neighbour graph, and first-click generation

### 1) Problem it solves in this game

The board needs compact cell state, fast indexing, mine counts, and a safe
opening click. The 8-neighbour relation is a graph over cells.

### 2) Why this structure or algorithm

A flat row-major vector has predictable O(1) indexing and good locality. A
pointer-heavy grid was rejected because it adds allocations. Precomputing the
eight-neighbour lists avoids repeated boundary arithmetic during gameplay.

### 3) How it works step by step

1. Convert `(row,column)` to `row * columns + column`.
2. For each cell, test the eight offsets and retain in-bounds indices.
3. Build candidates excluding the clicked cell and its neighbours.
4. Fisher–Yates shuffle candidates with the seeded RNG.
5. Place the requested mines and count mines in each neighbour list.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

Click `(1,1)`:

```text
excluded cells: (0,0) (0,1) (0,2) (1,0) (1,1) (1,2) (2,0) (2,1) (2,2)
candidate cells: all remaining seven cells
place two mines: for example (0,3), (3,0)
counts at (1,1): 0; all its neighbours are safe
```

### 5) Time and space complexity with a short justification

Neighbour construction, candidate creation, shuffle, and counting are
O(RC + m), with a candidate vector taking O(RC) space. A dense mine lookup is
O(1); a sparse lookup is O(log m). The board and neighbour graph use
O(RC + m) space.

### 6) Where it lives in the code (file and function)

`include/engine/board.hpp` and `src/engine/board.cpp`: `build_neighbours`,
`place_mines_excluding`, `recompute_adjacent_counts`, and `has_mine`.
`src/engine/generator.cpp`: `Generator::generate`.

### 7) Syllabus unit

Units 1, 2, and 6.

### 8) Two likely viva questions with model answers

**Q: Why is the first click guaranteed zero?** A: Every adjacent cell is in
the exclusion set, so the adjacent mine count is zero.

**Q: Why use a seed?** A: It makes a board reproducible, which supports replay,
debugging, testing, and the later save format.

## Flood fill with BFS depth

### 1) Problem it solves in this game

When a player opens a zero, Minesweeper should reveal the connected empty area
and its numbered boundary without making the player click every square. The
animation phase also needs to know how far each revealed cell is from the
clicked cell.

### 2) Why this structure or algorithm

Breadth-first search visits the closest cells first, so its distance is the
shortest ripple depth. A recursive flood fill was rejected for production use
because a large open region can exhaust the call stack; it remains a useful
test reference. A stack would give depth-first order and less useful animation
depths.

### 3) How it works step by step

1. Put the safe starting cell in a circular queue at depth zero.
2. Mark cells discovered when they enter the queue, preventing duplicates.
3. Remove the oldest item, reveal it, and return its index and depth.
4. If its number is zero, enqueue each hidden, safe neighbour at depth + 1.
5. Stop expanding at numbered boundary cells, mines, flags, and revealed cells.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

Use `.` for hidden safe cells, `#` for mines, and `0` for the clicked zero.
Suppose mines are at `(0,3)` and `(3,0)`:

```text
start board:   0 . . #       queue: [(0,0,0)]
pop (0,0):     0 1 . #       queue: [(0,1,1),(1,0,1),(1,1,1)]
pop (0,1):     0 1 . #       queue: [(1,0,1),(1,1,1)]
pop (1,0):     0 1 . #       queue: [(1,1,1),(2,0,2),(2,1,2)]
```

Numbered cells are revealed but do not expand, and every event carries the
shortest queue depth shown in the third coordinate.

### 5) Time and space complexity with a short justification

Each cell enters the queue at most once and each of its at most eight edges is
examined, so time is O(V + E), which is O(V) on this fixed-degree grid.
Visited storage and the queue use O(V) space.

### 6) Where it lives in the code (file and function)

`include/engine/flood.hpp` and `src/engine/flood.cpp`,
`engine::FloodFill::reveal`.

### 7) Syllabus unit

Units 3 and 6.

### 8) Two likely viva questions with model answers

**Q: Why mark a cell when enqueueing rather than when popping?** A: Several
neighbours could discover it before it is processed; marking early prevents
duplicates and keeps the linear bound.

**Q: Why is the numbered boundary revealed?** A: It gives the player the
constraint needed to solve the edge of the zero region, but it is not zero so
the search does not continue through it.

## Game rules: reveal, flag, chord, win, and loss

### 1) Problem it solves in this game

The engine must turn board data into playable rules: start on the first click,
toggle flags, open safe regions, chord a number, and decide when the player has
won or lost.

### 2) Why this structure or algorithm

A small state machine (`Ready`, `Playing`, `Won`, `Lost`) makes illegal moves
explicit and keeps GUI code thin. A full scan for the win condition was chosen
over a fragile counter because it is simple and correct while boards are at
most 1,000 cells in the supplied presets. Chording uses the precomputed graph
instead of reconstructing coordinates each time.

### 3) How it works step by step

1. A reveal in `Ready` seeds the board and excludes the clicked neighbourhood.
2. A safe reveal calls BFS; a mine reveal marks the mistake and enters `Lost`.
3. A flag toggles only on an unrevealed cell during `Playing`.
4. A chord counts adjacent flags. If the count differs from the number, it is
   a no-op. If a flag is wrong or an unflagged adjacent mine exists, it loses.
5. Otherwise it flood-reveals every other hidden neighbour.
6. After a safe action, a scan checks that every non-mine is revealed; if so,
   the status becomes `Won`.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

Let the actual mines be `(0,3)` and `(2,2)` and the revealed number at `(1,1)`
be `2`:

```text
after first reveal:  revealed (1,1)=2; mines remain hidden
after two flags:     flags at (0,3) and (2,2); flag count around (1,1)=2
after chord:         every other hidden neighbour of (1,1) is flood-revealed
wrong chord example: flag (0,2) instead; result=Lost, mistake_index=(0,2)
```

### 5) Time and space complexity with a short justification

Flagging is O(1). Reveal and chord are O(V + E) in the worst case because of
flood fill; the win scan is O(V). The game state uses O(V) board space, plus
history snapshots.

### 6) Where it lives in the code (file and function)

`include/engine/game.hpp` and `src/engine/game.cpp`: `Game::reveal`,
`toggle_flag`, `chord`, `has_won`, and `finish_if_won`.

### 7) Syllabus unit

Units 2, 3, and 6.

### 8) Two likely viva questions with model answers

**Q: Why does a chord require the flag count to equal the number?** A: That is
the player's stated constraint. Opening before it matches could expose cells
without enough information and would not be standard Minesweeper behavior.

**Q: Why can a wrong flag lose during a chord?** A: Matching counts alone do
not prove the flags are correct; checking actual mine data identifies the
mistake and prevents an unsafe reveal from being treated as a success.

## Two-stack snapshot history

### 1) Problem it solves in this game

The course requires undo and redo history without corrupting flags, reveals,
status, or the move log. The data structure remains implemented and tested,
but the game UI does not expose undo or redo.

### 2) Why this structure or algorithm

Two stacks model the two directions directly. A single stack cannot remember
both the states being undone and the states available for redo. Storing a
complete snapshot was selected for Phase 2 correctness; command inversion was
rejected because flood fill and a wrong chord can change many cells.

### 3) How it works step by step

1. Before a changed move, push the current snapshot onto `undo_` and clear
   `redo_`.
2. Undo pushes the current snapshot to `redo_`, then restores the top of
   `undo_`.
3. Redo pushes the current snapshot to `undo_`, then restores the top of
   `redo_`.
4. A new move after undo clears the redo stack, avoiding an invalid branch.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
initial:     undo=[]                 redo=[]
reveal:      undo=[initial]           redo=[]
flag:        undo=[initial,reveal]   redo=[]
undo flag:   undo=[initial]           redo=[flag]
redo flag:   undo=[initial,reveal]   redo=[]
```

Each snapshot contains the complete board state, status, first-click marker,
and linked move log, so restoring it is exact.

### 5) Time and space complexity with a short justification

Stack operations are amortized O(1), but copying a snapshot is O(V), so one
record, undo, or redo is O(V) for a V-cell board. k retained snapshots use
O(kV) space.

### 6) Where it lives in the code (file and function)

`include/engine/history.hpp`, `History::record`, `undo`, and `redo`; game
integration is in `src/engine/game.cpp`, `Game::snapshot`, `undo`, and `redo`.

### 7) Syllabus unit

Units 3 and 4.

### 8) Two likely viva questions with model answers

**Q: Why clear redo after a new move?** A: The new move creates a different
future branch, so old redo states no longer follow the current game.

**Q: Why store full snapshots instead of only the clicked cell?** A: Flood
fill, chording, and terminal status can change many cells; a full snapshot is
straightforward and guarantees exact restoration.

## Solver Level 1: counting rule

### 1) Problem it solves in this game

The player needs a logically certain next move from revealed numbers and known
flags. Level 1 finds the two direct rules: zero remaining mines makes every
hidden neighbour safe, and all remaining hidden neighbours being mines marks
them as mines.

### 2) Why this structure or algorithm

Each revealed number is a small equation, so counting is easy to explain in a
viva and to show in the hint panel. Guessing was rejected because a hint must
be provably safe. The implementation uses sorted vectors for a board-sized
constraint set; a matrix solver would add overhead without helping these
small, local equations.

### 3) How it works step by step

1. For every revealed number, subtract flagged neighbours from its value.
2. Collect its unrevealed, unflagged neighbours as the unknown set.
3. If the remaining count is zero, mark the whole set safe.
4. If the remaining count equals the set size, mark the whole set as mines.
5. Rebuild constraints after deductions and repeat until no new cell is found.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

Use `?` for hidden cells and `F` for known flags:

```text
after reveal:       . . . .       constraint: 2 - 1 flag = 1
                    . 2 F .       unknown set = {(1,0),(1,3)}
                    . . . .
                    . . . .

after counting:     . . . .       one remaining mine among two: no direct mark
                    ? 2 F ?

with one safe left: . . . .       constraint: 1 - 1 flag = 0
                    . 2 F S       the remaining hidden neighbour is safe
```

### 5) Time and space complexity with a short justification

One pass is O(I·8), where I is the number of revealed constraints. Repeating
until no deduction gives O(I²) in the conservative bound; the board storage and
known-cell arrays are O(V).

### 6) Where it lives in the code (file and function)

`include/engine/solver.hpp`, `src/engine/solver.cpp`,
`Solver::analyse`, `build_constraints`, and `apply_counting`.

### 7) Syllabus unit

Units 1 and 6.

### 8) Two likely viva questions with model answers

**Q: Why subtract flags?** A: A flag already accounts for one mine adjacent to
the number, so it must not remain in the unknown set.

**Q: When is a counting deduction sound?** A: When the remaining mine count is
exactly zero or exactly the number of unknown cells; every consistent board
then gives the same classification.

## Solver Level 2: subset rule

### 1) Problem it solves in this game

Counting can stop when every equation has a mixture of safe and mined cells.
Level 2 compares equations to remove a shared set and deduce the difference.

### 2) Why this structure or algorithm

Subset subtraction is the smallest useful extension beyond local counting and
is still easy to explain to a second-year student. Brute-force all board
assignments was rejected because it is exponential and unnecessary for this
deduction. Sorted cell vectors make subset and difference operations explicit.

### 3) How it works step by step

1. Write each visible number as `hidden set = remaining mines`.
2. Find an equation whose hidden set is a strict subset of another.
3. Subtract the smaller set and count from the larger one.
4. Apply the same zero/all rule to the difference.
5. Run Level 1 again and repeat until stable.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
state after reveals:       A and B are hidden near number 1
                            C is an extra hidden cell near number 1

equations:                 {A,B}   = 1
                            {A,B,C} = 1

subtract first from second: {C} = 0
deduction:                  C is safe
```

On the 4x4 board, `A`, `B`, and `C` are ordinary cell coordinates; all other
cells can remain already revealed or outside the two number neighbourhoods.

### 5) Time and space complexity with a short justification

For I constraints containing at most eight local cells, pair comparison is
O(I²·8) and set difference is O(8). Repeated deductions give O(I³) as a safe
upper bound; storage is O(I·8 + V).

### 6) Where it lives in the code (file and function)

`src/engine/solver.cpp`, `is_strict_subset`, `apply_subset`, and the Level 2
branch in `Solver::analyse`.

### 7) Syllabus unit

Units 1, 2, and 6.

### 8) Two likely viva questions with model answers

**Q: Why must the subset be strict?** A: Subtracting equal sets produces no
new cells and therefore no new information.

**Q: Why can counts be subtracted?** A: Both equations count mines in their
sets; the shared mines cancel, leaving the mine count in the difference.

## Solver Level 3: frontier components and enumeration

### 1) Problem it solves in this game

Some boards remain ambiguous after counting and subset rules. Level 3 examines
all assignments in each independent frontier component, counts how often each
cell is a mine, and identifies probability-zero safe cells or probability-one
mines.

### 2) Why this structure or algorithm

Frontier enumeration is exact and therefore suitable for a provably safe hint.
Enumerating the whole board was rejected because its search space is 2^V;
splitting disconnected frontier components reduces it to several smaller 2^F
searches. A 50,000-solution cap keeps the UI responsive; capped components
fall back to Level 2 deductions.

### 3) How it works step by step

1. Build the remaining constraint equations after Levels 1 and 2.
2. Treat frontier cells as graph vertices and connect cells in one equation.
3. BFS the graph into independent components.
4. Order each component's variables by a min-heap, choosing the highest
   constraint degree first.
5. Recursively try safe and mine assignments with partial constraint pruning.
6. Count total assignments and mine occurrences per cell.
7. Mark probability zero/one cells and retain every probability for the hint
   explanation or risk display.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
constraints:       {A,B}=1       {B,C}=1
frontier graph:     A -- B -- C  (one component)
assignment A=0:     B=1, C=0     valid
assignment A=1:     B=0, C=1     valid
probabilities:      P(A)=1/2, P(B)=1/2, P(C)=1/2
```

No cell is provably safe in this tiny state, but the result is exact and the
min-heap can identify the lowest-risk candidate for a later controlled guess.
If another equation says `{A,B,C}=1`, subtraction gives `C=0` before or during
frontier analysis.

### 5) Time and space complexity with a short justification

For a component with F frontier cells, the uncapped search is O(2^F·Q), where
Q is the number of local constraints. Component discovery is O(F + E). The
solution cap bounds completed assignments at about 50,000 per component, and
stored assignments/counts use O(F + Q).

### 6) Where it lives in the code (file and function)

`src/engine/solver.cpp`: `find_components`, `ComponentEnumerator`,
`ComponentEnumerator::recurse`, and the Level 3 branch in `Solver::analyse`.

### 7) Syllabus unit

Units 1, 3, 5, and 6.

### 8) Two likely viva questions with model answers

**Q: Why prune a partial assignment?** A: If assigned mines already exceed a
constraint, or cannot reach its required count even with every unknown mine,
no completion can be valid.

**Q: What happens when the cap is reached?** A: Level 3 reports that the
component was capped and returns the sound Level 2 deductions instead of
claiming an incomplete enumeration is exhaustive.

### Solver pipeline and stuck-board example

```text
revealed cells + flags
          |
          v
  build local equations
          |
          v
 Level 1 counting ---- no change ----> Level 2 subset subtraction
          |                                  |
          +--------- deductions <------------+
                                             v
                              Level 3 component BFS
                                             |
                                             v
                              capped backtracking search
                                             |
                         safe cells / mines / probabilities / hint
```

Level 1 stuck example:

```text
4x4 frontier view:       equations from two visible numbers:
  1 ? ? .                {A,B}=1
  . . . .                {A,B,C}=1
  . . . .
  . . . .

Level 1: neither equation has zero mines or all mines, so it marks nothing.
Level 2: subtracts the first equation from the second: {C}=0.
Result: C is provably safe, and the explanation panel names both source cells.
```

## Hints, explanations, and solver statistics

### 1) Problem it solves in this game

The player needs one safe next action rather than an opaque automatic solve,
and the project needs measurable evidence of how much work each solver level
performed.

### 2) Why this structure or algorithm

`SolverResult` keeps deductions, probabilities, explanations, and counters
together so a controller can show them without coupling the engine to SFML.
Returning the first sorted safe cell makes hints deterministic. A random hint
was rejected because it would make replays and tests less predictable.

### 3) How it works step by step

1. Analyse the board at the requested level.
2. Select the lowest-index safe deduction as the hint.
3. Present its matching explanation text and affected cells.
4. Present constraint counts, deduction counts, component count, recursion
   nodes, solutions, and whether enumeration was capped.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
before hint:  number at (2,2), hidden cells A,B,C
analysis:     constraint says remaining mines = 0
hint:         A (safe)
explanation:   "1 at (2,2) has 3 hidden neighbours, so all are safe."
statistics:   constraints=1, safe_deductions=3, recursion_nodes=0
```

### 5) Time and space complexity with a short justification

Hint has the same analysis cost as its selected solver level and O(S) selection
over S safe deductions; explanations and statistics add O(S + Q) storage.

### 6) Where it lives in the code (file and function)

`include/engine/solver.hpp`, `SolverResult`, `SolverExplanation`,
`SolverStats`, and `Solver::hint`.

### 7) Syllabus unit

Units 1 and 6.

### 8) Two likely viva questions with model answers

**Q: Why does a hint return only a safe cell?** A: A hint must never turn an
uncertain probability into a guaranteed action.

**Q: Why collect recursion nodes?** A: It lets the benchmark and viva explain
the cost of Level 3 rather than reporting only a final answer.

## Guess-free board generation

### 1) Problem it solves in this game

Players should be able to solve a generated board by logic alone from the first
click. Random mine placement can create an unavoidable guess, so the generator
must verify a board before presenting it.

### 2) Why this structure or algorithm

Seeded retry is simple, reproducible, and preserves the original board
generator. A random board without verification was rejected because it breaks
the guess-free promise. The verifier uses the existing Level 3 solver rather
than a second rule implementation. A time and attempt budget prevents a hard
difficulty from blocking the application; the returned fallback is clearly
marked.

### 3) How it works step by step

1. Derive a deterministic attempt seed from the requested seed and attempt
   number.
2. Generate a first-click-safe candidate.
3. Copy it and reveal the first-click region in the verification copy.
4. Repeatedly analyse the visible copy with Level 3.
5. Apply every logically certain mine as a flag and every safe deduction with
   flood fill.
6. Accept the untouched candidate if every non-mine becomes revealed.
7. Otherwise retry until the attempt/time budget, then return a safe fallback
   with a notice.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
candidate 1: first click opens zero region; solver stops at A/B ambiguity
candidate 2: Level 1 flags M; Level 2 reveals S; Level 3 reveals T
candidate 2: repeat until every non-mine is revealed; accept untouched board
```

The verification copy is mutated; the accepted board still starts with all
cells hidden when handed to the game.

### 5) Time and space complexity with a short justification

One attempt costs O(K·A), where K is solver rounds and A is Level 3 analysis;
the total is bounded by attempts and the wall-clock budget. Each attempt uses
O(V) board and solver space.

### 6) Where it lives in the code (file and function)

`include/engine/generator.hpp` and `src/engine/generator.cpp`,
`GuessFreeGenerator::generate` and the private verification workflow
`logically_solves`.

### 7) Syllabus unit

Units 1, 5, and 6.

### 8) Two likely viva questions with model answers

**Q: Why does the returned board need to remain untouched?** A: The solver
copy is only proof; revealing cells on the actual board would skip gameplay.

**Q: Why is a fallback acceptable?** A: The budget guarantees responsiveness;
the result explicitly reports that the logical guarantee was not achieved so a
caller can display the notice or choose another policy.

## Checksummed save format and replay

### 1) Problem it solves in this game

Autosave must restore the exact game without storing a fragile copy of every
mine bit. It must also reject accidental or partial corruption safely.

### 2) Why this structure or algorithm

Seed plus first click plus ordered moves is compact and deterministic. A
canonical text payload was chosen for offline inspection and portability;
binary serialization was rejected because it is harder to debug across
platforms. FNV-1a provides a small integrity checksum without a dependency;
it is not used as encryption.

### 3) How it works step by step

1. Write the version, difficulty, seed, elapsed time, game status, first-click
   row/column, move count, and one encoded move per line.
2. Hash that exact payload with FNV-1a.
3. Append the hexadecimal checksum.
4. On load, isolate the payload, recompute its hash, and parse only if they
   match.
5. Replay moves through `Game`, rejecting invalid moves or a first-click
   mismatch.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
payload:        seed=42, first=(1,1), moves=[R(5),F(10),C(5)]
checksum:       hash(payload)
load:           checksum matches -> parse fields
replay R(5):    same mines and first-click opening
replay F(10):   same flag state
replay C(5):    same final revealed state
```

### 5) Time and space complexity with a short justification

Hashing and parsing are O(M) in move count plus text length. Replay is O(M·V)
in the worst case because a move may flood a board; save data uses O(M) space.

### 6) Where it lives in the code (file and function)

`include/services/storage.hpp`, `src/services/storage.cpp`,
`Storage::serialize`, `deserialize`, `save`, `load`, and `replay`.

### 7) Syllabus unit

Units 1, 4, and 6.

### 8) Two likely viva questions with model answers

**Q: Why include the first click separately if it is also a move?** A: It is a
quick validation field and documents the board-generation input; replay still
uses the ordered move log.

**Q: What happens after checksum failure?** A: The parser returns no save data;
the caller can continue without a save instead of applying corrupted moves.

## Per-difficulty scoreboard using BSTs

### 1) Problem it solves in this game

The game needs the top ten completion times separately for Easy, Medium, Hard,
Expert, and Custom.

### 2) Why this structure or algorithm

An ordered BST gives in-order times directly. A hash map indexes the separate
difficulty trees. An unsorted vector was rejected because every top-ten query
would need a full sort; a hash table alone cannot produce ordered output.

### 3) How it works step by step

1. Hash the difficulty name to its BST.
2. Insert a composite key containing time and a unique insertion order.
3. Traverse in order, converting the first ten keys to score entries.
5. Persist each difficulty and its ordered keys as tab-separated text.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
Easy records: 42s, 18s, 27s
BST in-order: 18s, 27s, 42s
top(2):       [18s, 27s]
```

### 5) Time and space complexity with a short justification

Record is O(h) for tree height h; in-order output is O(n), and selecting k
entries is O(n + k). The hash index is average O(1), and total storage is O(n).

### 6) Where it lives in the code (file and function)

`include/services/scoreboard.hpp`, `src/services/scoreboard.cpp`,
`Scoreboard::record` and `top_times`.

### 7) Syllabus unit

Units 5 and 6.

### 8) Two likely viva questions with model answers

**Q: Why is insertion order part of the key?** A: Two games may have equal
times; a unique tie-breaker prevents one record from replacing the other.

**Q: Why does in-order traversal sort the result?** A: The BST invariant puts
smaller keys in the left subtree and larger keys in the right subtree.

## Statistics and hash-map persistence

### 1) Problem it solves in this game

Players need games played, wins, win rate, best time, and current/best streak
for each difficulty, surviving application restarts.

### 2) Why this structure or algorithm

Statistics are naturally keyed by difficulty, so the hand-written chained hash
map provides direct average-constant updates. A vector scan was rejected
because it couples updates to a fixed ordering of difficulties.

### 3) How it works step by step

1. Look up or create the difficulty counter.
2. Increment games; on a win increment wins and streaks, and update best time.
3. On a loss reset current streak while preserving best streak.
4. Compute win rate as `wins / games` when games is nonzero.
5. Write and reload tab-separated counters.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
start:      games=0 wins=0 current=0 best=0
win 12s:    games=1 wins=1 current=1 best=1 best_time=12s
win 9s:     games=2 wins=2 current=2 best=2 best_time=9s
loss:       games=3 wins=2 current=0 best=2 win_rate=2/3
```

### 5) Time and space complexity with a short justification

Updates and lookup are average O(1); persistence is O(D) for D stored
difficulties; storage is O(D).

### 6) Where it lives in the code (file and function)

`include/services/statistics.hpp`, `src/services/statistics.cpp`,
`StatisticsStore::record`, `get`, `save`, and `load`.

### 7) Syllabus unit

Unit 6.

### 8) Two likely viva questions with model answers

**Q: Why store both current and best streak?** A: Current describes the active
run, while best preserves the historical maximum after a loss.

**Q: Why order by time then insertion order?** A: Equal completion times stay
in a stable order across top-time queries.

## Settings and theme palettes

### 1) Problem it solves in this game

The GUI needs persistent theme choice, hold duration, animation preference,
default zoom, left/right click mode, and text
size. Themes
must be selectable mid-game and remain independent of GUI headers.

### 2) Why this structure or algorithm

Settings use a small validated value object because their keys are fixed. The
six palettes use the required chained hash map by name for direct selection.
A compile-time-only theme switch was rejected because it cannot change while a
game is running.

### 3) How it works step by step

1. Construct defaults: light theme, 400 ms hold, animations enabled, zoom 1.0,
   and normal reveal-left/flag-right clicks.
2. Clamp hold duration to 150..800 ms and zoom to 0.5..3.0.
3. Save or load simple offline key/value settings, including swapped clicks.
4. Register light, dark, ocean, forest, sunset, and lavender palettes.
5. Select a palette by name; the renderer can read its current palette at any
   time.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
default:       theme=light, hold=400ms, zoom=1.0
user changes:  theme=ocean, hold=900ms, zoom=4.0
validation:    theme=ocean, hold=800ms, zoom=3.0
mid-game:      ThemeRegistry::select("lavender") changes current palette
```

### 5) Time and space complexity with a short justification

Setting access, validation, and theme lookup are O(1) average; listing six
themes is O(T log T) because names are sorted for deterministic UI order.
Storage is O(T) for themes and O(1) for settings.

### 6) Where it lives in the code (file and function)

`include/services/settings.hpp`, `src/services/settings.cpp`,
`SettingsStore::set_hold_duration_ms`; and `include/services/themes.hpp`,
`src/services/themes.cpp`, `ThemeRegistry::select` and `find`.

### 7) Syllabus unit

Unit 6.

### 8) Two likely viva questions with model answers

**Q: Why clamp settings at the service boundary?** A: Every caller, including
future GUI controls and loaded files, then receives valid values.

**Q: Why store palettes in a hash map?** A: A theme name is a key, and average
constant lookup makes switching simple while demonstrating chaining.

## Camera transforms, clamping, and culling

### 1) Problem it solves in this game

Expert and custom boards may be larger than the window. Players need to zoom,
pan freely, return to a fitted view, and interact with the correct cell while
the renderer avoids drawing off-screen tiles.

### 2) Why this structure or algorithm

A two-dimensional affine transform is enough for a flat board and is easy to
test without graphics. A scene graph was rejected because the board has one
regular grid and no rotating objects. Visible range culling was chosen over
drawing the whole board because it keeps frame work proportional to the view.

### 3) How it works step by step

1. Convert a cell's world coordinate to `pan + world * tile_size * zoom`.
2. Convert screen input back by reversing that formula and flooring the row and
   column.
3. Clamp pan between the viewport edges and the scaled board edges; center an
   axis when the board is smaller than the viewport.
4. Compute the first and last visible row and column from the inverse transform.
5. Render only that inclusive rectangle.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
board: 4x4, tile=20, viewport=80x80
fit:   zoom=1, pan=(0,0), visible rows=0..3, columns=0..3
zoom:  zoom=2 at screen center, anchor cell remains under the cursor
pan:   delta=(-20,0), visible range shifts right by one world cell
fit:   zoom=1 and pan returns to (0,0)
```

### 5) Time and space complexity with a short justification

All coordinate, clamp, zoom, and visible-range operations are O(1), using only
a fixed number of floating-point values. Rendering is O(V_visible) rather
than O(V_board).

### 6) Where it lives in the code (file and function)

`include/gui/camera.hpp`, `src/gui/camera.cpp`, `Camera::zoom_at`,
`clamp`, `cell_at`, and `visible_range`.

### 7) Syllabus unit

Units 2 and 6.

### 8) Two likely viva questions with model answers

**Q: Why zoom around the cursor?** A: Keeping the world point under the cursor
fixed makes navigation predictable instead of moving the board away from the
user's focus.

**Q: Why clamp each axis independently?** A: Horizontal and vertical board
dimensions can differ; each axis must use its own scaled extent.

## Input event state machine

### 1) Problem it solves in this game

Desktop mouse input supports normal and swapped click modes, a secondary
long-press action, click-based flagging, chording through revealed numbers,
and drag navigation. V opens or closes the level dropdown.

### 2) Why this structure or algorithm

An explicit event state machine records pressed buttons, timestamps, and drag
thresholds once, so the controller does not duplicate input rules. Platform
specific event objects were rejected in the engine-facing layer; a small
portable `InputEvent` is converted by the window adapter.

### 3) How it works step by step

1. Record left-button press position and timestamp.
2. On release, emit the primary action for a short stationary press or the
   secondary action after the configured 150..800 ms hold duration.
3. Emit the secondary action immediately for right press. The controller maps
   primary and secondary actions to reveal or flag based on the saved click
   mode. The in-game pill selects and saves the mapping; `V` opens or closes the level dropdown.
4. Mark a gesture as a drag after four pixels and emit pan deltas for middle
   drag or Space+left drag.
5. Convert plus/minus, fit, hint, difficulty dropdown navigation, and Escape
   keys to commands. Scroll and trackpad zoom events are ignored.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
left press at (2,2), t=100: candidate click
left release at t=180:       Reveal (short press)
left press at t=300:          candidate click
left release at t=700:        Flag (400 ms hold)
middle move by (-12,4):      Pan(-12,4)
wheel / trackpad:             no camera change
```

### 5) Time and space complexity with a short justification

Each event is O(1) and the tracker stores only button, pointer, and timestamp
state, so space is O(1).

### 6) Where it lives in the code (file and function)

`include/gui/input.hpp`, `src/gui/input.cpp`, `InputTracker::handle` and
`set_hold_duration_ms`.

### 7) Syllabus unit

Units 2 and 4.

### 8) Two likely viva questions with model answers

**Q: How do you distinguish a click from a drag?** A: Compare movement with a
small pixel threshold; a gesture that crosses it cannot later become a click.

**Q: Why use the event timestamp instead of a sleep?** A: Timestamp comparison
does not block the event loop and keeps the window responsive.

## Controller and optional renderer boundary

### 1) Problem it solves in this game

The application needs home and game navigation, input dispatch, autosave,
timer/mine HUD data, camera updates, and a renderer that can be replaced by a
terminal fallback.

### 2) Why this structure or algorithm

The controller owns orchestration while engine/services remain free of SFML
headers. A mandatory graphics dependency was rejected because the project must
build on machines without SFML; CMake conditionally adds the SFML renderer and
always builds the terminal executable.

### 3) How it works step by step

1. Convert platform events into portable `InputEvent` values.
2. Let `InputTracker` produce a command.
3. Use `Camera::cell_at` to map board commands to an index.
4. Call `Game::reveal`, `toggle_flag`, or `chord`; update timer and autosave.
5. Render the current screen, palette, HUD, and visible cells, or print a
   terminal board when SFML is absent.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
Home + click New Game:  screen=Game, Game is Ready
first tile click:      board generated, status=Playing, timer starts
right click:           cell flag toggles, autosave writes move log
Escape:                screen=Home, timer pauses
Continue:              save replays to the same board state
```

### 5) Time and space complexity with a short justification

Dispatch and camera operations are O(1) apart from game actions. A reveal may
be O(V), and autosave is O(M) for the move log. Controller-owned state is
O(V + M) through the game and save services.

### 6) Where it lives in the code (file and function)

`include/app/controller.hpp`, `src/app/controller.cpp`, `Controller::handle`,
`apply_game_click`, and `persist_game`; SFML drawing is in
`include/gui/renderer.hpp` and `src/gui/renderer.cpp`.

### 7) Syllabus unit

Units 2, 4, and 6.

### 8) Two likely viva questions with model answers

**Q: Why must the renderer not own game rules?** A: Keeping rules in the engine
allows headless tests, terminal fallback, deterministic replay, and future UI
changes without changing correctness logic.

**Q: What happens when SFML is missing?** A: CMake omits the SFML source and
links the same controller to a standard-library terminal loop.

## Animation timeline

### 1) Problem it solves in this game

Reveals, flags, losses, wins, and theme changes should feel smooth while the
user can disable motion. The engine already provides BFS depths, which should
become ripple timing rather than being discarded.

### 2) Why this structure or algorithm

A timestamped cue queue separates timing from drawing and makes animation
toggle behavior testable without a window. A blocking sleep was rejected
because it would freeze input and frame updates. The timeline uses the Phase 1
circular queue for pending events and a small active list for interpolation.

### 3) How it works step by step

1. Convert each reveal depth to `start_time + depth * ripple_delay`.
2. Move due cues from the pending queue to the active list.
3. Compute progress as elapsed time divided by cue duration.
4. Return active frames to the renderer and discard completed cues.
5. Schedule flag pop, ordered explosion neighbours, diagonal win wave, or
   theme cross-fade with the same mechanism.
6. When animations are disabled, clear pending/active cues and return no
   frames.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
reveal events: (1,depth=0), (2,depth=2)
t=100ms: cue 1 active at progress 0; cue 2 pending
t=170ms: cue 2 starts; both cues may be drawn at different progress values
t=400ms: both complete and are removed
toggle off: pending and active queues clear immediately
```

### 5) Time and space complexity with a short justification

Enqueueing R reveal events is O(R); board win-wave ordering is O(V log V).
Each update is O(P + A), with P pending and A active cues, and storage is
O(P + A).

### 6) Where it lives in the code (file and function)

`include/gui/animation.hpp`, `src/gui/animation.cpp`,
`AnimationTimeline::enqueue_ripple`, `enqueue_explosion`, `enqueue_win_wave`,
and `update`.

### 7) Syllabus unit

Units 3, 4, and 6.

### 8) Two likely viva questions with model answers

**Q: Why use BFS depth for ripple timing?** A: It gives the shortest graph
distance from the clicked cell, so nearby cells appear before distant cells.

**Q: How does disabling animation remain safe?** A: It removes only visual
cues; board mutations already happened synchronously in the engine.

## Results, statistics, and settings screens

### 1) Problem it solves in this game

Players need clear feedback after a win or loss, a useful statistics view,
accessible settings, solver hints, and explanations.

### 2) Why this structure or algorithm

The controller keeps screen state and delegates game mutations to `Game` and
statistics persistence to services. The History structure remains in the engine for course requirements, while
the UI omits undo and redo. A result overlay keeps the final board visible
while communicating the outcome.

### 3) How it works step by step

1. On a terminal action, pause the timer and schedule explosion or win-wave
   cues, then show the result overlay.
2. On `H`, analyse the visible board and retain one safe hint plus its matching
   explanation.
4. Record wins, losses, scores, and streaks through the services layer.
5. Render statistics and top times for the current difficulty.
6. Render settings values and apply theme, animation, and hold-duration
   changes immediately and persistently.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
playing:      H -> safe cell highlighted; explanation panel shows the rule
win:          overlay shows BOARD CLEARED and elapsed time; win wave runs
settings:     A -> animations off; T -> next palette cross-fades immediately
```

### 5) Time and space complexity with a short justification

Screen dispatch is O(1) apart from solver hint analysis and game actions.
Statistics/scoreboard updates are average O(1)/O(h), and result animation
scheduling is O(V) for a win wave. The controller retains O(V) game state,
solver explanation data, and active animation cues.

### 6) Where it lives in the code (file and function)

`src/app/controller.cpp`: `request_hint`, `apply_game_click`, `next_theme`,
`toggle_animations`; rendering is in
`src/gui/renderer.cpp`.

### 7) Syllabus unit

Units 3, 4, 5, and 6.

### 8) Two likely viva questions with model answers

**Q: Is engine history still implemented?** A: Yes. It is required by the
course and tested, but is not exposed in the game UI.

**Q: Why show the explanation with the hint?** A: A DS2003 project should teach
the deduction, not merely reveal an unexplained coordinate.

## Benchmark runner and CSV measurement

### 1) Problem it solves in this game

The project needs evidence for win rate, play time, guesses, solver recursion,
generation cost, and dense-versus-sparse storage trade-offs on every official
difficulty.

### 2) Why this structure or algorithm

A deterministic command-line runner is reproducible in a lab report and works
without SFML. Wall-clock timing was chosen for user-visible performance, while
the seed and fixed loop inputs make comparisons repeatable enough to explain.
A GUI benchmark was rejected because rendering would mix presentation cost into
engine measurements.

### 3) How it works step by step

1. Generate a normal dense board for each difficulty and seed.
2. Auto-play with solver deductions and a min-heap lowest-probability guess,
   recording win/loss, elapsed time, guesses, and Level 3 recursion nodes.
3. Time normal and bounded guess-free generation separately.
4. Estimate dense and sparse memory from cell, neighbour, and mine storage.
5. Repeatedly query dense and sparse boards and divide elapsed nanoseconds by
   lookup count.
6. Write one CSV header and one row per difficulty.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
seed=12:       normal board generated in 0.04 ms
auto-play:     1 win, 0 guesses, 18 Level 3 recursion nodes
storage:       dense=... bytes, sparse=... bytes
CSV row:       Easy,1,1,1.000,...
```

The exact values vary with compiler and machine; the format and seed are
stable.

### 5) Time and space complexity with a short justification

For D difficulties and G games, runtime is O(D·G·(V + solver work)) plus
bounded guess-free attempts. Each measurement uses O(V) temporary board space;
CSV output is O(D).

### 6) Where it lives in the code (file and function)

`include/services/benchmark.hpp`, `src/services/benchmark.cpp`,
`BenchmarkRunner::run`, `play_with_logic`, and `write_csv`; executable entry is
`src/app/benchmark_main.cpp`.

### 7) Syllabus unit

Units 1, 2, 5, and 6.

### 8) Two likely viva questions with model answers

**Q: Why report guesses separately from wins?** A: A game can win after risky
guesses, so win rate alone does not measure logical solving quality.

**Q: Why measure dense and sparse lookup with the same cells?** A: Keeping the
seed, dimensions, and mine pattern equal makes storage representation the main
experimental variable.

## Sanitizer and performance hardening

### 1) Problem it solves in this game

Templates, recursive enumeration, file parsing, and GUI-adjacent controller
code need memory and undefined-behavior checks before the project is submitted.
Large boards also need practical solver and generation limits.

### 2) Why this structure or algorithm

AddressSanitizer finds invalid memory access and leaks; UndefinedBehaviorSanitizer
finds arithmetic and type errors. They were chosen over manual inspection
because the project combines many containers and recursive code. Narrow timing
assertions are used instead of an arbitrary benchmark score.

### 3) How it works step by step

1. Configure a separate build with `-fsanitize=address,undefined` and frame
   pointers.
2. Build every target and run all CTest tests.
3. Time Level 1 and Level 2 on Expert.
4. Time guess-free Hard with a budget; accept either sub-five-second success or
   an explicit fallback notice.
5. Run the CSV benchmark for reportable machine-specific numbers.

### 4) A worked example on a tiny 4x4 board with the state shown after each step

```text
sanitized build:  all phase tests pass
Expert analysis:  Level 1 + Level 2 under the configured threshold
Hard generator:   guess-free within budget OR fallback_used=true with notice
```

### 5) Time and space complexity with a short justification

Sanitizers add runtime and memory overhead but do not change asymptotic bounds.
The performance checks are O(V + solver work) for one board and use O(V)
temporary memory.

### 6) Where it lives in the code (file and function)

The checks are in `tests/phase7_tests.cpp`; the benchmark and generator limits
are in `src/services/benchmark.cpp` and `src/engine/generator.cpp`.

### 7) Syllabus unit

Units 1, 2, 3, and 5.

### 8) Two likely viva questions with model answers

**Q: Why keep sanitizer output in a separate build?** A: Instrumented binaries
are slower and should not replace the normal release/debug build.

**Q: Why allow a documented fallback for Hard generation?** A: A bounded
search preserves responsiveness and reports honestly when proof generation did
not finish in the budget.

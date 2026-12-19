# Chronicle: *Git for your brain*

A versioned note-taking system in **C++17**. You edit notes, **commit** a
snapshot, and later walk back through history, **restore** old versions,
**diff** two versions, work on **branches** and **merge** them, just like Git.

All data structures are **written by hand** in `chronicle.cpp`. The only
library types used are `std::string` and streams for text and printing.
There are no STL containers (`vector`, `map`, `unordered_map`, ...).

## Data structures and why we chose them

| # | Structure | Used for | Why this one |
|---|-----------|----------|--------------|
| 1 | **FNV-1a hash** | Commit IDs | Turns a snapshot into a short, repeatable 8-character ID |
| 2 | **Stack** (linked list) | Undo / redo | The last edit is the first one undone (LIFO) |
| 3 | **Queue** (linked list) | BFS over history | BFS visits commits in order, newest first |
| 4 | **Hash table** (separate chaining) | Commits by ID, branches by name | Lookups by ID happen all the time, so we want O(1) average |
| 5 | **Binary search tree** | Notes, by name | Fast search by name, and in-order traversal lists notes A to Z |
| 6 | **DAG** (commits with 1 or 2 parents) | Version history | Branching gives a commit many children. Merging gives one commit two parents. That is a directed acyclic graph |
| 7 | **LCS** (dynamic programming) | Diff between versions | The longest common subsequence of lines shows exactly what was added or removed |

## Time complexity

`n` = number of notes, `C` = commits, `B` = branches, `L`/`M` = lines in two texts.

| Operation | Structure | Time |
|-----------|-----------|------|
| Add / edit / search / delete a note | BST | O(log n) average, O(n) worst (names added in sorted order) |
| List all notes (A to Z) | BST in-order traversal | O(n) |
| Undo / redo | Stack | O(1) |
| Look up a commit or branch | Hash table | O(1) average |
| Commit | Copy the BST + hash | O(n) |
| Restore a commit / switch branch | Hash lookup + copy the BST | O(n) |
| Merge | Insert other branch's notes into a copy | O(n log n) |
| History | BFS over the DAG | O(C) |
| Diff one note | LCS table | O(L × M) time and memory |
| Hash table rehash (when 75% full) | | O(size), O(1) amortised per insert |

## Build and run

You need a C++17 compiler.

```
g++ -std=c++17 chronicle.cpp -o chronicle
./chronicle
```

On Windows you can also run `build.bat`, or open the folder in
Visual Studio / VS Code (CMake).

## The menu

```
[branch: main]  (uncommitted changes)
  NOTES     1 Add/edit   2 Delete   3 Search   4 List all
  EDITS     5 Undo       6 Redo
  VERSIONS  7 Commit     8 History  9 Restore  10 Diff
  BRANCHES  11 New      12 Switch  13 Merge   14 List
  OTHER     15 Export graph.html   0 Exit
```

Input is checked everywhere: letters or out-of-range numbers in the menu,
empty names, unknown notes, commits or branches, branch names with spaces,
committing with no changes, and switching branch with unsaved work are all
refused with a clear `[!]` message.

Option 15 writes `graph.html`, a page showing every commit on every branch
(merge commits are highlighted). Open it in any browser.

## Tests

`tests.cpp` has 53 checks covering **normal**, **boundary** and **invalid**
input for every data structure and every notebook feature.

```
g++ -std=c++17 tests.cpp -o tests
./tests
```

Expected last line: `53 passed, 0 failed`.

## Quick demo script

1. `1` add note `plan` → `7` commit "first"
2. `11` new branch `idea` → `12` switch to `idea`
3. `1` edit `plan` → `7` commit "new idea"
4. `12` switch to `main` → `13` merge `idea`
5. `8` history (the merge commit has 2 parents) → `10` diff `plan`
6. `15` export and open `graph.html`

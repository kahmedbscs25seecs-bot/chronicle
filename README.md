# Chronicle

Chronicle is a note-taking program in C++17 that keeps every version of your notes, the way Git keeps versions of code. You edit notes, commit a snapshot, and later look back through the history. You can restore an old version, compare two versions line by line, try ideas on a branch and merge the branch back.

We wrote every data structure ourselves. The only library types we use are `std::string` and streams. There is no `vector`, `map` or `unordered_map` anywhere.

## Who owns which part

The code is split into five parts so each team member can explain their own.

| Part | File | What's in it |
|------|------|--------------|
| 1 | `hashtable.h` | FNV-1a hash and the hash table (separate chaining, rehash at 75%) |
| 2 | `notetree.h`, `storage.h` | Binary search tree that holds the notes, sorted by name, and saving everything to a file |
| 3 | `stackqueue.h` | Stack and queue as linked lists. The stack drives undo/redo, the queue drives BFS |
| 4 | `notebook.h` | Commits, branches, merge and history (the commit DAG) |
| 5 | `diff.h`, `main.cpp` | LCS line diff and the menu |
| 6 | `gui.cpp`, `graph.h` | The Windows note app, and the HTML graph export shared by both programs |

`tests.cpp` checks all five parts.

## Why we picked each structure

| Structure | Used for | Reason |
|-----------|----------|--------|
| Hash table | Commits by id, branches by name | We look up commits by id all the time, and this is O(1) on average |
| Binary search tree | Notes | Searching by name is fast, and an in-order walk lists the notes A to Z |
| Stack | Undo and redo | The last edit you made is the first one you want back |
| Queue | Walking the history | BFS finds every commit reachable from a branch, each one once |
| DAG | Version history | A branch gives a commit two children. A merge gives a commit two parents. A linked list can't hold either |
| LCS table | Diff | The longest common run of lines tells us which lines were added or removed |
| FNV-1a | Commit ids | Short and the same every time for the same input |

## Time complexity

n is the number of notes, C the number of commits, L and M the lines in two versions of a note.

| Operation | Structure | Time |
|-----------|-----------|------|
| Add, edit, search or delete a note | BST | O(log n) average, O(n) worst case (names added in sorted order) |
| List all notes | BST in-order walk | O(n) |
| Undo, redo | Stack | O(1) |
| Find a commit or branch | Hash table | O(1) average |
| Commit, restore, switch branch | Copy the BST | O(n) |
| Merge | Find the shared ancestor with BFS, then compare each note three ways | O(C + n log n) |
| History | BFS over the DAG, then insertion sort newest first | O(C) walk, O(C²) sort in the worst case |
| Diff one note | LCS table | O(L × M) time and memory |
| Rehash | Hash table | O(size), but O(1) amortised per insert |
| Save or load | Write or read every commit's notes | O(C × n) |

## Build and run

You need a C++17 compiler.

```
g++ -std=c++17 main.cpp -o chronicle
./chronicle
```

On Windows you can run `build.bat`, or open the folder in Visual Studio or VS Code (CMake).

## The menu

```
[branch: main]  (uncommitted changes)
  NOTES     1 Add/edit   2 Delete   3 Search   4 List all
  EDITS     5 Undo       6 Redo
  VERSIONS  7 Commit     8 History  9 Restore  10 Diff
  BRANCHES  11 New      12 Switch  13 Merge   14 List
  OTHER     15 Export graph.html   0 Exit
```

The program checks its input. Letters in the menu, empty names, unknown notes, commits or branches, branch names with spaces and committing with no changes all get a `[!]` message instead of a crash. Switching branch, restoring a commit and merging all refuse to run while you have edits that would be lost. Closing the input (Ctrl+Z on Windows, Ctrl+D elsewhere) exits cleanly.

History prints newest first, ordered by when each commit was made.

A merge compares each note with the commit both branches started from. A note changed on one side only takes that change, deletes included. A note changed on both sides is a clash: the merged branch's text wins and the program tells you how many clashed.

Your work is saved to `chronicle.dat` when you exit and loaded again when you start. That includes every commit, every branch and any edits you haven't committed yet. Undo history is not saved. If the file is damaged, Chronicle renames it to `chronicle.dat.bad` and starts empty, so nothing gets overwritten.

Option 15 writes `graph.html`, which shows every commit on every branch with merges marked. Open it in a browser.

## The note app window (Windows only)

`gui.cpp` turns the same notebook into a notes app with a warm yellow theme. It uses only the Win32 API that comes with MinGW, so there is nothing extra to install, and it calls the same `Notebook` functions as the menu. No data structure code is repeated.

```
g++ -std=c++17 gui.cpp -o chronicle-gui.exe -mwindows -static -lcomctl32
chronicle-gui
```

`build.bat` builds it too.

**Left sidebar.** A New note button, a search box (it matches titles and text), and a tree of notes. Pinned notes sit in their own group at the top. Each note opens up to show its versions, one per commit that changed it. Click a version to compare it with the current text.

**Middle.** The toolbar has New, Save, Rename, Delete, Pin, Undo, Redo and Export (writes the note to a `.txt` file next to the program). Below it are the title and the text. The status bar shows the word and character count and whether the note is saved. Ctrl+S saves, Ctrl+N starts a new note, Ctrl+F jumps to search.

**Right panel.** Switch branch, make a new branch, merge another branch into this one, commit with a message, the branch history with Restore, and Graph (opens `graph.html` in your browser). At the bottom, Compare picks any two versions of the open note and shows the LCS diff with added lines in green and removed lines in red.

Opening another note, committing, switching branch and merging save the open note first. Changing the title and saving renames the note. Pins are kept in `chronicle.pins`. The window reads and writes the same `chronicle.dat` as the console app and saves after every change. Don't run both at once, or the one that closes last overwrites the other's work.

## Tests

`tests.cpp` has 80 checks. They cover normal use, boundary cases (empty structures, nothing to undo, 1,000 inserts that force rehashing) and invalid input.

```
g++ -std=c++17 tests.cpp -o tests
./tests
```

The last line should read `80 passed, 0 failed`.

## Demo

1. `1` add a note called `plan`, then `7` commit it
2. `11` make a branch `idea`, then `12` switch to it
3. `1` edit `plan`, `5` undo, `6` redo, `7` commit
4. `12` switch back to `main`, `13` merge `idea`
5. `8` show the history (the merge has two parents), `10` diff `plan`
6. `15` export and open `graph.html`

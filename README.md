# Chronicle — *Git for your brain*

A versioned note-taking system written in **C++17**, in one file.

Every edit you make lives in a scratch "working set" until you **commit** it.
A commit snapshots your notes and remembers which commit came before it —
chain enough commits together and you get a full version history you can
walk back through, just like Git.

## Where the DSA lives

| Feature                 | Data structure / algorithm                  |
|--------------------------|---------------------------------------------|
| Fingerprint a commit      | **Hashing** (FNV-1a)                        |
| Store & look up commits   | **Hash map** (`unordered_map<id, Commit>`)  |
| Version history            | **DAG** — each commit points at its parent |
| Walk history                | DAG traversal (follow the parent links)   |
| Visualize the DAG            | Commit graph, printed or exported as HTML |

Everything is built on **one data structure**: a hash map of commits. A
commit holds its own full snapshot of the notes directly, so there's no
separate blob/tree indirection to track — the hash map *is* the store, and
the version history is just commits chained by parent id.

## Build & run

You need a **C++17** compiler. Pick ONE:

### Option A — g++ (MinGW-w64)
```
g++ -std=c++17 chronicle.cpp -o chronicle
./chronicle
```
(Or just run `build.bat`.)

### Option B — Visual Studio
File → Open → **CMake…**, pick this folder, press **▶ Run**.

### Option C — VS Code
Install the *C/C++* and *CMake Tools* extensions, open this folder, hit **Build**.

## Using it

```
1. Add / edit a note
2. Delete a note
3. List current notes
4. Commit (snapshot current notes)
5. Show history
6. Show commit graph (console)
7. Export commit graph (graph.html)
0. Exit
```

Option 7 writes `graph.html` — open it in any browser for a styled view of
the commit chain (newest on top), instead of plain text in the terminal.

# Chronicle — *Git for your brain*

A versioned, linked note-taking system, written in **C++17** and structured with the
**MVC (Model–View–Controller)** architecture.

Underneath a simple note app, Chronicle is almost pure Data Structures & Algorithms:
a **hash map** stores note content by fingerprint, and a **DAG** records how your
notes evolved over time. Later waves add a **graph** of `[[wiki-links]]` between notes
with **BFS/DFS**, connected components, and shortest paths.

---

## Architecture: the folders *are* the MVC

```
src/
├── common/         Shared helper: the hash (fingerprint) function.
├── model/          THE DATA + THE RULES.  All DSA lives here.
│   ├── Objects.h       Blob / Tree / Commit — the 3 stored shapes.
│   ├── ObjectStore.*   Content-addressed HASH MAP (hash -> object).
│   └── Repository.*    Version control: commit(), history() [walks the DAG].
├── view/           What the user SEES. Console printing + input. No logic.
│   └── ConsoleView.*
├── controller/     The TRAFFIC COP. Reads input -> tells model -> tells view.
│   └── AppController.*
└── main.cpp        Ignition: builds the 3 pieces and wires them together.
```

**The one rule of MVC here:** dependencies point *inward*.
`main → controller → view/model`, and `view → model` (for plain data types only).
The **Model never depends on the View or Controller.** That is why you could
replace the console with a GUI by editing only `view/`.

---

## Where the DSA lives (your grade sheet)

| Feature                          | Data structure / algorithm            | Where                     |
|----------------------------------|---------------------------------------|---------------------------|
| Store note versions, de-dupe     | **Hash map** (content-addressed)      | `ObjectStore`             |
| A snapshot of all notes          | **Tree object** (ordered map)         | `Objects.h` / `commit()`  |
| Version history (branches later) | **DAG** (commit -> parent links)      | `Commit.parents`          |
| Walk history                     | **DAG / linked traversal**            | `Repository::history()`   |
| *(Wave 2)* note `[[links]]`      | **Graph** (adjacency list)            | `NoteGraph`               |
| *(Wave 2)* "related notes"       | **BFS / DFS**                         | `NoteGraph`               |
| *(Wave 3)* "how are A & B linked"| **Shortest path (BFS)**               | `NoteGraph`               |

---

## Build & run

You need a **C++17** compiler. Pick ONE of the following.

### Option A — g++ (MinGW-w64), the quick path
Install MSYS2 from https://www.msys2.org, then in its terminal:
`pacman -S mingw-w64-ucrt-x86_64-gcc`
Add `C:\msys64\ucrt64\bin` to your PATH. Then, from this folder:

```
g++ -std=c++17 src/common/Hash.cpp src/model/ObjectStore.cpp src/model/Repository.cpp src/view/ConsoleView.cpp src/controller/AppController.cpp src/main.cpp -o chronicle
./chronicle
```

(Or just run `build.bat` — it does the same thing.)

### Option B — Visual Studio (matches your original choice)
1. Install **Visual Studio Community** with the *"Desktop development with C++"* workload.
2. File → Open → **CMake…** and pick this folder (it uses `CMakeLists.txt`).
3. Press the green **▶ Run** button. Visual Studio builds and runs it.

### Option C — VS Code
Install the *C/C++* and *CMake Tools* extensions plus a compiler (Option A),
then open this folder and hit **Build**.

---

## Roadmap (we build in waves; each wave runs)

- **Wave 1 (done):** notes, commits, history. Hash map + DAG + full MVC skeleton.
- **Wave 2:** `[[wiki-links]]` → note **graph**, `related` (BFS), `orphans`,
  and Graphviz `.dot` export so you can *see* your knowledge graph.
- **Wave 3:** time-travel (checkout an old commit), `path A B` (shortest path),
  and graph **diff** between two commits.

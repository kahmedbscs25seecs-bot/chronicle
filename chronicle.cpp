// =====================================================================
//  CHRONICLE - "Git for your brain"
//  A versioned note-taking system for the DSA semester project.
//
//  Every data structure below is written by hand. The only library
//  types used are std::string and streams (for text and printing).
//
//    1. FNV-1a hash ........ makes a short ID for every commit
//    2. Stack .............. undo / redo           (linked list)
//    3. Queue .............. BFS over the history  (linked list)
//    4. HashTable .......... commits and branches  (separate chaining)
//    5. NoteTree (BST) ..... the notes, kept sorted by name
//    6. Commit DAG ......... version history (a merge has 2 parents)
//    7. LCS diff ........... line-by-line diff     (dynamic programming)
// =====================================================================
#include <iostream>
#include <sstream>
#include <fstream>
#include <string>
#include <ctime>
#include <cstdint>
#include <algorithm>   // only for std::max
using namespace std;

// ---------------------------------------------------------------------
// 1. FNV-1a HASH: turns any text into an 8-character hex fingerprint.
//    Same input -> same output, so it works as a commit ID.      O(n)
// ---------------------------------------------------------------------
string fnv1a(const string& data) {
    uint32_t hash = 2166136261u;
    for (unsigned char c : data) {
        hash ^= c;
        hash *= 16777619u;
    }
    const char* hex = "0123456789abcdef";
    string out(8, '0');
    for (int i = 7; i >= 0; i--) { out[i] = hex[hash & 15]; hash >>= 4; }
    return out;
}

// ---------------------------------------------------------------------
// 2. STACK (singly linked list). push/pop/peek are all O(1).
//    Used for undo and redo: the last change made is the first undone.
// ---------------------------------------------------------------------
template <typename T>
class Stack {
    struct Node { T value; Node* next; };
    Node* top = nullptr;
    int count = 0;
public:
    ~Stack() { clear(); }
    void push(const T& v) { top = new Node{v, top}; count++; }
    T pop() {                       // caller checks empty() first
        Node* old = top;
        T v = old->value;
        top = old->next;
        delete old;
        count--;
        return v;
    }
    bool empty() const { return top == nullptr; }
    int size() const { return count; }
    void clear() { while (!empty()) pop(); }
};

// ---------------------------------------------------------------------
// 3. QUEUE (singly linked list with head and tail). enqueue/dequeue O(1).
//    Used for breadth-first search (BFS) over the commit graph.
// ---------------------------------------------------------------------
template <typename T>
class Queue {
    struct Node { T value; Node* next; };
    Node* head = nullptr;
    Node* tail = nullptr;
public:
    ~Queue() { while (!empty()) dequeue(); }
    void enqueue(const T& v) {
        Node* n = new Node{v, nullptr};
        if (tail) tail->next = n; else head = n;
        tail = n;
    }
    T dequeue() {                   // caller checks empty() first
        Node* old = head;
        T v = old->value;
        head = old->next;
        if (!head) tail = nullptr;
        delete old;
        return v;
    }
    bool empty() const { return head == nullptr; }
};

// ---------------------------------------------------------------------
// 4. HASH TABLE with separate chaining (string key -> value).
//    put / get / remove are O(1) on average. When the table gets
//    more than 75% full it doubles in size (rehash) to stay fast.
// ---------------------------------------------------------------------
template <typename V>
class HashTable {
    struct Entry { string key; V value; Entry* next; };
    Entry** buckets;
    int capacity;
    int count = 0;

    int indexOf(const string& key) const {
        uint32_t h = 2166136261u;                 // FNV-1a again
        for (unsigned char c : key) { h ^= c; h *= 16777619u; }
        return h % capacity;
    }
    void rehash() {
        int oldCap = capacity;
        Entry** old = buckets;
        capacity *= 2;
        buckets = new Entry*[capacity]();
        for (int i = 0; i < oldCap; i++) {
            Entry* e = old[i];
            while (e) {                           // move each entry over
                Entry* next = e->next;
                int idx = indexOf(e->key);
                e->next = buckets[idx];
                buckets[idx] = e;
                e = next;
            }
        }
        delete[] old;
    }
public:
    HashTable(int cap = 8) : buckets(new Entry*[cap]()), capacity(cap) {}
    ~HashTable() {
        for (int i = 0; i < capacity; i++) {
            Entry* e = buckets[i];
            while (e) { Entry* n = e->next; delete e; e = n; }
        }
        delete[] buckets;
    }
    HashTable(const HashTable&) = delete;             // never copied
    HashTable& operator=(const HashTable&) = delete;

    void put(const string& key, const V& value) {     // insert or update
        int idx = indexOf(key);
        for (Entry* e = buckets[idx]; e; e = e->next)
            if (e->key == key) { e->value = value; return; }
        buckets[idx] = new Entry{key, value, buckets[idx]};
        count++;
        if (count * 4 > capacity * 3) rehash();
    }
    V* get(const string& key) {                       // nullptr if missing
        for (Entry* e = buckets[indexOf(key)]; e; e = e->next)
            if (e->key == key) return &e->value;
        return nullptr;
    }
    bool contains(const string& key) { return get(key) != nullptr; }
    bool remove(const string& key) {
        Entry** link = &buckets[indexOf(key)];
        while (*link) {
            if ((*link)->key == key) {
                Entry* dead = *link;
                *link = dead->next;
                delete dead;
                count--;
                return true;
            }
            link = &(*link)->next;
        }
        return false;
    }
    int size() const { return count; }
    template <typename F> void forEach(F visit) {     // traversal, O(n)
        for (int i = 0; i < capacity; i++)
            for (Entry* e = buckets[i]; e; e = e->next) visit(e->key, e->value);
    }
};

// ---------------------------------------------------------------------
// 5. BINARY SEARCH TREE of notes, ordered by note name.
//    insert / search / delete are O(log n) on average (O(n) worst case
//    if names arrive already sorted). In-order traversal lists the
//    notes alphabetically for free.
// ---------------------------------------------------------------------
class NoteTree {
    struct Node { string name, content; Node* left; Node* right; };
    Node* root = nullptr;
    int count = 0;

    static Node* copyOf(Node* n) {
        if (!n) return nullptr;
        return new Node{n->name, n->content, copyOf(n->left), copyOf(n->right)};
    }
    static void destroy(Node* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }
    template <typename F> static void inorder(Node* n, F& visit) {
        if (!n) return;
        inorder(n->left, visit);
        visit(n->name, n->content);
        inorder(n->right, visit);
    }
    // Recursive delete. Returns the new root of this subtree.
    Node* removeFrom(Node* n, const string& name, bool& removed) {
        if (!n) return nullptr;
        if (name < n->name) n->left = removeFrom(n->left, name, removed);
        else if (name > n->name) n->right = removeFrom(n->right, name, removed);
        else {
            removed = true;
            if (!n->left || !n->right) {          // 0 or 1 child: lift it up
                Node* child = n->left ? n->left : n->right;
                delete n;
                return child;
            }
            Node* next = n->right;                // 2 children: copy the
            while (next->left) next = next->left; // in-order successor here
            n->name = next->name;
            n->content = next->content;
            bool dummy = false;
            n->right = removeFrom(n->right, next->name, dummy);
        }
        return n;
    }
public:
    NoteTree() {}
    NoteTree(const NoteTree& other) : root(copyOf(other.root)), count(other.count) {}
    NoteTree& operator=(const NoteTree& other) {      // deep copy
        if (this != &other) {
            destroy(root);
            root = copyOf(other.root);
            count = other.count;
        }
        return *this;
    }
    ~NoteTree() { destroy(root); }

    void put(const string& name, const string& content) {   // insert or update
        Node** link = &root;
        while (*link) {
            if (name == (*link)->name) { (*link)->content = content; return; }
            link = (name < (*link)->name) ? &(*link)->left : &(*link)->right;
        }
        *link = new Node{name, content, nullptr, nullptr};
        count++;
    }
    const string* find(const string& name) const {          // nullptr if missing
        Node* n = root;
        while (n) {
            if (name == n->name) return &n->content;
            n = (name < n->name) ? n->left : n->right;
        }
        return nullptr;
    }
    bool remove(const string& name) {
        bool removed = false;
        root = removeFrom(root, name, removed);
        if (removed) count--;
        return removed;
    }
    int size() const { return count; }
    template <typename F> void forEach(F visit) const { inorder(root, visit); }

    // The whole tree as one string, used to fingerprint and compare.
    string serialize() const {
        string s;
        forEach([&](const string& n, const string& c) {
            s += to_string(n.size()) + ":" + n + to_string(c.size()) + ":" + c;
        });
        return s;
    }
};

// ---------------------------------------------------------------------
// 6. COMMIT DAG. Each commit stores a full snapshot of the notes and
//    the IDs of its parent(s). A normal commit has one parent, a merge
//    commit has two, so the history forms a Directed Acyclic Graph.
// ---------------------------------------------------------------------
struct Commit {
    string id, parent1, parent2;      // "" = no parent
    string message, time;
    NoteTree notes;
};

// One undoable edit: what the note looked like before and after.
struct Edit {
    string name;
    bool existedBefore; string before;
    bool existsAfter;   string after;
};

// ---------------------------------------------------------------------
// 7. LCS DIFF (dynamic programming). Finds the longest common
//    subsequence of lines; everything else is an added or removed line.
//    Time and memory: O(n * m) for n and m lines.
// ---------------------------------------------------------------------
static string* splitLines(const string& text, int& n) {
    n = 0;
    if (text.empty()) return new string[1];
    n = 1;
    for (char c : text) if (c == '\n') n++;
    string* lines = new string[n];
    int i = 0;
    for (char c : text) {
        if (c == '\n') i++; else lines[i] += c;
    }
    return lines;
}

string diffLines(const string& oldText, const string& newText) {
    int n, m;
    string* a = splitLines(oldText, n);
    string* b = splitLines(newText, m);
    // dp[i][j] = LCS length of a[i..] and b[j..], stored in one flat array
    int* dp = new int[(n + 1) * (m + 1)]();
    auto at = [&](int i, int j) -> int& { return dp[i * (m + 1) + j]; };
    for (int i = n - 1; i >= 0; i--)
        for (int j = m - 1; j >= 0; j--)
            at(i, j) = (a[i] == b[j]) ? at(i + 1, j + 1) + 1
                                      : max(at(i + 1, j), at(i, j + 1));
    string out;
    int i = 0, j = 0;
    while (i < n || j < m) {
        if (i < n && j < m && a[i] == b[j]) { out += "  " + a[i] + "\n"; i++; j++; }
        else if (i < n && (j == m || at(i + 1, j) >= at(i, j + 1))) { out += "- " + a[i] + "\n"; i++; }
        else { out += "+ " + b[j] + "\n"; j++; }
    }
    delete[] a; delete[] b; delete[] dp;
    return out;
}

// ---------------------------------------------------------------------
// THE NOTEBOOK: ties everything together.
// ---------------------------------------------------------------------
class Notebook {
    HashTable<Commit> commits;        // commit id   -> commit
    HashTable<string> branches;       // branch name -> id of its newest commit
    string branch = "main";           // branch we are on
    NoteTree working;                 // notes being edited right now
    Stack<Edit> undoStack, redoStack;
    int counter = 0;                  // makes every commit ID unique

    void apply(const string& name, bool exists, const string& content) {
        if (exists) working.put(name, content); else working.remove(name);
    }
    void record(const string& name, bool existsAfter, const string& after) {
        const string* old = working.find(name);
        undoStack.push({name, old != nullptr, old ? *old : "", existsAfter, after});
        redoStack.clear();            // a new edit makes old redos invalid
    }
    static string now() {
        time_t t = time(nullptr);
        char buf[32];
        tm* lt = localtime(&t);
        return (lt && strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", lt)) ? buf : "unknown";
    }
    string makeCommit(const string& message, const string& p1, const string& p2,
                      const NoteTree& notes) {
        Commit c;
        c.parent1 = p1;
        c.parent2 = p2;
        c.message = message.empty() ? "(no message)" : message;
        c.time = now();
        c.notes = notes;
        c.id = fnv1a(p1 + p2 + c.message + c.time + to_string(++counter) + notes.serialize());
        commits.put(c.id, c);
        branches.put(branch, c.id);
        undoStack.clear();
        redoStack.clear();
        return c.id;
    }

public:
    Notebook() { branches.put("main", ""); }

    // --- notes (insert / update / delete / search / traverse) ---------
    bool saveNote(const string& name, const string& content) {
        if (name.empty()) return false;
        record(name, true, content);
        working.put(name, content);
        return true;
    }
    bool deleteNote(const string& name) {
        if (!working.find(name)) return false;
        record(name, false, "");
        working.remove(name);
        return true;
    }
    const string* findNote(const string& name) const { return working.find(name); }
    const NoteTree& notes() const { return working; }

    // --- undo / redo ---------------------------------------------------
    bool undo() {
        if (undoStack.empty()) return false;
        Edit e = undoStack.pop();
        apply(e.name, e.existedBefore, e.before);
        redoStack.push(e);
        return true;
    }
    bool redo() {
        if (redoStack.empty()) return false;
        Edit e = redoStack.pop();
        apply(e.name, e.existsAfter, e.after);
        undoStack.push(e);
        return true;
    }

    // --- commits ---------------------------------------------------------
    string head() { return *branches.get(branch); }
    string currentBranch() const { return branch; }
    Commit* getCommit(const string& id) { return commits.get(id); }
    int commitCount() const { return commits.size(); }

    bool hasUncommittedChanges() {
        Commit* c = commits.get(head());
        return working.serialize() != (c ? c->notes.serialize() : "");
    }
    // Returns the new commit ID, or "" if there was nothing new to save.
    string commit(const string& message) {
        if (!hasUncommittedChanges()) return "";
        return makeCommit(message, head(), "", working);
    }
    // Copy an old commit's notes back into the working notes.
    bool restore(const string& id) {
        Commit* c = commits.get(id);
        if (!c) return false;
        working = c->notes;
        undoStack.clear();
        redoStack.clear();
        return true;
    }

    // BFS from the current branch's newest commit, following every
    // parent link. A "visited" table stops merge ancestors repeating.
    template <typename F> void history(F visit) {
        HashTable<bool> seen;
        Queue<string> q;
        if (!head().empty()) { q.enqueue(head()); seen.put(head(), true); }
        while (!q.empty()) {
            Commit* c = commits.get(q.dequeue());
            visit(*c);
            for (const string& p : {c->parent1, c->parent2})
                if (!p.empty() && !seen.contains(p)) { seen.put(p, true); q.enqueue(p); }
        }
    }

    // --- branches --------------------------------------------------------
    // 0 = ok, 1 = bad name, 2 = already exists, 3 = no commits yet
    int createBranch(const string& name) {
        if (name.empty() || name.find(' ') != string::npos) return 1;
        if (branches.contains(name)) return 2;
        if (head().empty()) return 3;
        branches.put(name, head());
        return 0;
    }
    // 0 = ok, 1 = no such branch, 2 = uncommitted changes
    int switchBranch(const string& name) {
        if (!branches.contains(name)) return 1;
        if (hasUncommittedChanges()) return 2;
        branch = name;
        Commit* c = commits.get(head());
        working = c ? c->notes : NoteTree();
        undoStack.clear();
        redoStack.clear();
        return 0;
    }
    // Merge another branch into this one. Notes from the other branch
    // are added; if both have a note with the same name, theirs wins.
    // Returns -1 if the merge is not possible, else number of conflicts.
    int merge(const string& other, string& newId) {
        if (other == branch || !branches.contains(other)) return -1;
        if (hasUncommittedChanges() || head().empty()) return -1;
        string theirId = *branches.get(other);
        if (theirId.empty() || theirId == head()) return -1;
        int conflicts = 0;
        NoteTree result = commits.get(head())->notes;
        commits.get(theirId)->notes.forEach([&](const string& n, const string& c) {
            const string* mine = result.find(n);
            if (mine && *mine != c) conflicts++;
            result.put(n, c);
        });
        newId = makeCommit("Merge " + other + " into " + branch, head(), theirId, result);
        working = result;
        return conflicts;
    }
    template <typename F> void forEachBranch(F visit) { branches.forEach(visit); }

    // Every commit on every branch, reached with one BFS from all branch tips.
    template <typename F> void allCommits(F visit) {
        HashTable<bool> seen;
        Queue<string> q;
        branches.forEach([&](const string&, const string& id) {
            if (!id.empty() && !seen.contains(id)) { seen.put(id, true); q.enqueue(id); }
        });
        while (!q.empty()) {
            Commit* c = commits.get(q.dequeue());
            visit(*c);
            for (const string& p : {c->parent1, c->parent2})
                if (!p.empty() && !seen.contains(p)) { seen.put(p, true); q.enqueue(p); }
        }
    }
};

// ---------------------------------------------------------------------
// HTML export of the whole commit graph (open graph.html in a browser).
// ---------------------------------------------------------------------
string escapeHtml(const string& s) {
    string out;
    for (char c : s) {
        if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '&') out += "&amp;";
        else out += c;
    }
    return out;
}

void exportGraph(Notebook& nb, const string& path) {
    ofstream out(path);
    out << "<!DOCTYPE html><html><head><meta charset='utf-8'><title>Chronicle graph</title>"
           "<style>body{font-family:sans-serif;background:#1e1e2e;color:#eee;padding:30px}"
           ".c{background:#2a2a3d;border-left:4px solid #7aa2f7;border-radius:8px;"
           "padding:10px 16px;margin:10px 0;max-width:520px}.m{border-color:#e0af68}"
           ".id{font-family:monospace;color:#7aa2f7}.b{background:#9ece6a;color:#000;"
           "border-radius:4px;padding:1px 6px;margin-left:6px;font-size:.8em}"
           ".t{color:#999;font-size:.85em}</style></head><body>"
           "<h2>Chronicle commit graph</h2>";
    nb.allCommits([&](const Commit& c) {
        out << "<div class='c" << (c.parent2.empty() ? "" : " m") << "'><span class='id'>"
            << c.id << "</span>";
        nb.forEachBranch([&](const string& name, const string& id) {
            if (id == c.id) out << "<span class='b'>" << escapeHtml(name) << "</span>";
        });
        out << "<div>" << escapeHtml(c.message) << "</div><div class='t'>" << c.time;
        if (!c.parent1.empty()) out << " &middot; parent " << c.parent1;
        if (!c.parent2.empty()) out << " + " << c.parent2;
        out << " &middot; " << c.notes.size() << " note(s)</div></div>";
    });
    out << "</body></html>";
}

// ---------------------------------------------------------------------
// MENU (console interface with input validation)
// ---------------------------------------------------------------------
#ifndef CHRONICLE_NO_MAIN

string ask(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) return "";
    // trim spaces at both ends
    size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == string::npos ? "" : s.substr(a, b - a + 1);
}

int askNumber(const string& prompt) {
    string s = ask(prompt);
    if (s.empty() || s.size() > 3) return -1;
    for (char c : s) if (c < '0' || c > '9') return -1;
    return stoi(s);
}

void printCommit(const Commit& c) {
    cout << "  * " << c.id << "  [" << c.time << "]  " << c.message;
    if (!c.parent2.empty()) cout << "   (merge of " << c.parent1 << " + " << c.parent2 << ")";
    cout << "\n";
}

int main() {
    Notebook nb;
    cout << "\n  =====================================\n"
            "    CHRONICLE  -  Git for your brain\n"
            "  =====================================\n";

    while (true) {
        cout << "\n[branch: " << nb.currentBranch() << "]"
             << (nb.hasUncommittedChanges() ? "  (uncommitted changes)" : "") << "\n"
             << "  NOTES     1 Add/edit   2 Delete   3 Search   4 List all\n"
             << "  EDITS     5 Undo       6 Redo\n"
             << "  VERSIONS  7 Commit     8 History  9 Restore  10 Diff\n"
             << "  BRANCHES  11 New      12 Switch  13 Merge   14 List\n"
             << "  OTHER     15 Export graph.html   0 Exit\n";
        int choice = askNumber("Choose: ");

        if (choice == 0) { cout << "  Goodbye. Your brain is safely versioned.\n"; break; }

        switch (choice) {
        case 1: {
            string name = ask("Note name: ");
            if (name.empty()) { cout << "  [!] Name cannot be empty.\n"; break; }
            cout << "Content (finish with a line containing only '.'):\n";
            string content, line;
            bool first = true;
            while (getline(cin, line) && line != ".") {
                content += (first ? "" : "\n") + line;
                first = false;
            }
            nb.saveNote(name, content);
            cout << "  Saved '" << name << "'.\n";
            break;
        }
        case 2: {
            string name = ask("Note to delete: ");
            cout << (nb.deleteNote(name) ? "  Deleted.\n" : "  [!] No note with that name.\n");
            break;
        }
        case 3: {
            const string* text = nb.findNote(ask("Note name: "));
            if (text) cout << "-----\n" << *text << "\n-----\n";
            else cout << "  [!] No note with that name.\n";
            break;
        }
        case 4:
            if (nb.notes().size() == 0) cout << "  (no notes)\n";
            nb.notes().forEach([](const string& n, const string& c) {
                string preview = c.substr(0, c.find('\n')).substr(0, 40);
                cout << "  - " << n << " : " << preview << "\n";
            });
            break;
        case 5: cout << (nb.undo() ? "  Undone.\n" : "  [!] Nothing to undo.\n"); break;
        case 6: cout << (nb.redo() ? "  Redone.\n" : "  [!] Nothing to redo.\n"); break;
        case 7: {
            if (!nb.hasUncommittedChanges()) { cout << "  [!] Nothing changed since the last commit.\n"; break; }
            string id = nb.commit(ask("Commit message: "));
            cout << "  Committed " << id << ".\n";
            break;
        }
        case 8:
            if (nb.head().empty()) cout << "  (no commits yet)\n";
            nb.history(printCommit);
            break;
        case 9: {
            string id = ask("Commit ID to restore: ");
            cout << (nb.restore(id) ? "  Notes restored. Commit to keep them.\n"
                                    : "  [!] No commit with that ID.\n");
            break;
        }
        case 10: {
            string name = ask("Note name: ");
            Commit* a = nb.getCommit(ask("Older commit ID: "));
            Commit* b = nb.getCommit(ask("Newer commit ID (blank = current notes): "));
            if (!a) { cout << "  [!] No commit with that ID.\n"; break; }
            const string* oldText = a->notes.find(name);
            const string* newText = b ? b->notes.find(name) : nb.findNote(name);
            if (!oldText && !newText) { cout << "  [!] That note is in neither version.\n"; break; }
            cout << diffLines(oldText ? *oldText : "", newText ? *newText : "");
            break;
        }
        case 11: {
            int r = nb.createBranch(ask("New branch name: "));
            const char* msg[] = {"  Branch created.\n", "  [!] Name must be one word.\n",
                                 "  [!] That branch already exists.\n", "  [!] Commit something first.\n"};
            cout << msg[r];
            break;
        }
        case 12: {
            int r = nb.switchBranch(ask("Switch to branch: "));
            const char* msg[] = {"  Switched.\n", "  [!] No such branch.\n",
                                 "  [!] Commit or undo your changes first.\n"};
            cout << msg[r];
            break;
        }
        case 13: {
            string id;
            int r = nb.merge(ask("Merge which branch into this one? "), id);
            if (r < 0) cout << "  [!] Cannot merge (check the name, commit first, or nothing to merge).\n";
            else cout << "  Merged as " << id << " (" << r << " conflicting note(s), theirs kept).\n";
            break;
        }
        case 14:
            nb.forEachBranch([&](const string& name, const string& id) {
                cout << (name == nb.currentBranch() ? "  * " : "    ") << name
                     << "  -> " << (id.empty() ? "(no commits)" : id) << "\n";
            });
            break;
        case 15:
            exportGraph(nb, "graph.html");
            cout << "  Wrote graph.html. Open it in a browser.\n";
            break;
        default:
            cout << "  [!] Please type a number from the menu.\n";
        }
    }
    return 0;
}
#endif

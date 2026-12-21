//tests for chronicle
//build: g++ -std=c++17 tests.cpp -o tests
#include <iostream>
#include <cstdio>
#include <fstream>
#include "storage.h"
#include "diff.h"

int passed = 0, failed = 0;
void check(bool ok, const string& what) {
    if (ok) passed++;
    else { failed++; cout << "  FAIL: " << what << "\n"; }
}

void testHash() {
    cout << "Hash function\n";
    check(fnv1a("abc") == fnv1a("abc"), "same input gives same hash");
    check(fnv1a("abc") != fnv1a("abd"), "different input gives different hash");
    check(fnv1a("").size() == 8, "boundary: empty string still gives 8 chars");
}

void testStackQueue() {
    cout << "Stack and queue\n";
    Stack<int> s;
    check(s.empty(), "boundary: new stack is empty");
    for (int i = 1; i <= 3; i++) s.push(i);
    check(s.pop() == 3 && s.pop() == 2 && s.size() == 1, "stack is last-in first-out");
    Queue<int> q;
    check(q.empty(), "boundary: new queue is empty");
    for (int i = 1; i <= 3; i++) q.enqueue(i);
    check(q.dequeue() == 1 && q.dequeue() == 2, "queue is first-in first-out");
}

void testHashTable() {
    cout << "Hash table\n";
    HashTable<int> t(2);   //tiny so it has to rehash
    for (int i = 0; i < 1000; i++) t.put("k" + to_string(i), i);
    check(t.size() == 1000, "1000 inserts kept");
    check(*t.get("k777") == 777, "lookup after many rehashes");
    t.put("k5", 50);
    check(*t.get("k5") == 50 && t.size() == 1000, "put on existing key updates it");
    check(t.remove("k5") && !t.contains("k5"), "remove works");
    check(!t.remove("k5"), "invalid: removing a missing key returns false");
    check(t.get("nope") == nullptr, "invalid: missing key returns nullptr");
}

void testTree() {
    cout << "Binary search tree\n";
    NoteTree t;
    check(t.size() == 0 && t.find("x") == nullptr, "boundary: empty tree");
    for (string n : {"m", "c", "t", "a", "e", "s", "z"}) t.put(n, n + "!");
    string order;
    t.forEach([&](const string& n, const string&) { order += n; });
    check(order == "acemstz", "in-order traversal is alphabetical");
    t.put("e", "new");
    check(*t.find("e") == "new" && t.size() == 7, "update keeps size");
    check(t.remove("a"), "delete leaf");
    check(t.remove("t"), "delete node with two children");
    check(t.remove("m"), "delete root");
    order = "";
    t.forEach([&](const string& n, const string&) { order += n; });
    check(order == "cesz" && t.size() == 4, "tree still sorted after deletes");
    check(!t.remove("m"), "invalid: delete missing note");
    NoteTree copy = t;
    copy.put("c", "changed");
    check(*t.find("c") == "c!", "copies are independent (deep copy)");
}

void testDiff() {
    cout << "LCS diff\n";
    check(diffLines("a\nb\nc", "a\nc\nd") == "  a\n- b\n  c\n+ d\n", "added and removed lines");
    check(diffLines("", "x") == "+ x\n", "boundary: from empty text");
    check(diffLines("x\ny", "x\nz") == "  x\n- y\n+ z\n", "changed line shows - then +");
    check(diffLines("same", "same") == "  same\n", "no changes");
    check(diffLines("buy milk", "buy milks") == "~ buy milk[+s]\n", "one added character");
    check(diffLines("buy milk", "buy mlk") == "~ buy m[-i]lk\n", "one removed character");
    check(diffLines("cat\nhello world", "cat\nhello there world") == "  cat\n~ hello [+there ]world\n", "added word inside a line");
    check(diffLines("apples", "zebra") == "- apples\n+ zebra\n", "boundary: lines with little in common stay whole");
    string marked;
    check(diffChars("milk", "silk", marked) && marked == "[-m][+s]ilk", "character diff marks a swap");
    check(!diffChars("", "abc", marked), "boundary: empty line gives no character diff");
}

void testNotebook() {
    cout << "Notebook: notes, undo/redo, commits\n";
    Notebook nb;
    check(!nb.saveNote("", "x"), "invalid: empty note name rejected");
    check(!nb.deleteNote("ghost"), "invalid: delete missing note");
    check(nb.commit("empty") == "", "boundary: nothing to commit at start");
    nb.saveNote("todo", "milk");
    nb.saveNote("todo", "milk\neggs");
    check(nb.undo() && *nb.findNote("todo") == "milk", "undo an edit");
    check(nb.undo() && !nb.findNote("todo"), "undo a create");
    check(!nb.undo(), "boundary: nothing left to undo");
    check(nb.redo() && nb.redo() && *nb.findNote("todo") == "milk\neggs", "redo twice");
    check(!nb.redo(), "boundary: nothing left to redo");

    string c1 = nb.commit("first");
    check(c1.size() == 8 && nb.head() == c1, "commit moves head");
    check(nb.commit("again") == "", "no duplicate commit without changes");
    nb.deleteNote("todo");
    nb.saveNote("idea", "fly");
    string c2 = nb.commit("second");
    check(nb.getCommit(c2)->parent1 == c1, "commit points to its parent");
    check(nb.restore(c1) == 0 && *nb.findNote("todo") == "milk\neggs", "restore old version");
    check(nb.restore("00000000") == 1, "invalid: restore unknown commit");
    check(nb.restore(c2) == 0, "restore again right after a restore");
    int count = 0;
    nb.history([&](const Commit&) { count++; });
    check(count == 2, "history walks back through 2 commits");
}

void testBranches() {
    cout << "Notebook: branches and merge\n";
    Notebook nb;
    check(nb.createBranch("idea") == 3, "invalid: branch before any commit");
    nb.saveNote("plan", "v1");
    nb.commit("start");
    check(nb.createBranch("my idea") == 1, "invalid: branch name with space");
    check(nb.createBranch("idea") == 0, "create branch");
    check(nb.createBranch("idea") == 2, "invalid: duplicate branch");
    check(nb.switchBranch("nope") == 1, "invalid: switch to missing branch");
    nb.saveNote("x", "y");
    check(nb.switchBranch("idea") == 2, "can't switch with uncommitted changes");
    nb.undo();
    check(nb.switchBranch("idea") == 0, "switch branch");
    nb.saveNote("plan", "v2");
    nb.saveNote("extra", "e");
    nb.commit("on idea");
    nb.switchBranch("main");
    check(*nb.findNote("plan") == "v1" && !nb.findNote("extra"), "branches keep separate notes");
    nb.saveNote("mainonly", "m");
    nb.commit("on main");
    string id;
    check(nb.merge("main", id) == -1, "invalid: merge a branch into itself");
    check(nb.merge("idea", id) == 0, "no clash when only one side changed a note");
    check(*nb.findNote("plan") == "v2" && nb.findNote("extra") && nb.findNote("mainonly"),
          "merge combines notes");
    Commit* m = nb.getCommit(id);
    check(!m->parent1.empty() && !m->parent2.empty(), "merge commit has 2 parents (DAG)");
    int count = 0;
    nb.history([&](const Commit&) { count++; });
    check(count == 4, "BFS visits shared ancestor only once");
}

void testFixes() {
    cout << "Fixes from review\n";
    {
        //only main changed the note, so the merge must keep main's text
        Notebook nb;
        nb.saveNote("n", "v1");
        nb.saveNote("gone", "x");
        nb.commit("start");
        nb.createBranch("idea");
        nb.switchBranch("idea");
        nb.saveNote("other", "o");
        nb.commit("idea work");
        nb.switchBranch("main");
        nb.saveNote("n", "v2");
        nb.deleteNote("gone");
        nb.commit("main work");
        string id;
        check(nb.merge("idea", id) == 0, "merge with no clash");
        check(*nb.findNote("n") == "v2", "merge keeps our newer text");
        check(!nb.findNote("gone"), "merge keeps our delete");
        check(nb.findNote("other") != nullptr, "merge brings in their new note");
        check(nb.merge("idea", id) == -1, "invalid: merging the same branch twice");
    }
    {
        //both sides changed the same note
        Notebook nb;
        nb.saveNote("n", "v1");
        nb.commit("start");
        nb.createBranch("idea");
        nb.switchBranch("idea");
        nb.saveNote("n", "theirs");
        nb.commit("t");
        nb.switchBranch("main");
        nb.saveNote("n", "ours");
        nb.commit("o");
        string id;
        check(nb.merge("idea", id) == 1 && *nb.findNote("n") == "theirs", "real clash counted, theirs wins");
    }
    {
        //uneven branches: history must still be newest first
        Notebook nb;
        nb.saveNote("a", "1");
        nb.commit("A");
        nb.createBranch("idea");
        nb.switchBranch("idea");
        for (int i = 0; i < 3; i++) {
            nb.saveNote("i", to_string(i));
            nb.commit("idea");
        }
        nb.switchBranch("main");
        nb.saveNote("m", "1");
        nb.commit("E");
        string id;
        nb.merge("idea", id);
        int last = 1000, count = 0;
        bool ordered = true;
        nb.history([&](const Commit& c) {
            if (c.seq > last) ordered = false;
            last = c.seq;
            count++;
        });
        check(ordered && count == 6, "history is newest first");
    }
    {
        Notebook nb;
        nb.saveNote("a", "1");
        string c1 = nb.commit("A");
        nb.saveNote("a", "unsaved");
        check(nb.restore(c1) == 2 && *nb.findNote("a") == "unsaved", "restore refuses to wipe unsaved edits");
        check(nb.undo() && nb.restore(c1) == 0, "restore works after undo");

        string out;
        check(nb.diff("a", c1, "typo", out) == 2, "invalid: diff with an unknown newer id");
        check(nb.diff("a", "typo", "", out) == 1, "invalid: diff with an unknown older id");
        check(nb.diff("zzz", c1, "", out) == 3, "invalid: diff a note in neither version");
        nb.saveNote("a", "2");
        check(nb.diff("a", c1, "", out) == 0 && out == "- 1\n+ 2\n", "diff against current notes");
    }
}

void testSaving() {
    cout << "Saving and loading\n";
    const string path = "test_save.dat";
    string c1, c2;
    {
        Notebook nb;
        nb.saveNote("plan", "line: one\nline 2");   //colon and newline inside
        c1 = nb.commit("first");
        nb.createBranch("idea");
        nb.switchBranch("idea");
        nb.saveNote("plan", "v2");
        c2 = nb.commit("second");
        nb.saveNote("wip", "not committed");
        check(saveNotebook(nb, path), "save writes the file");
    }
    {
        Notebook nb;
        check(loadNotebook(nb, path) == 0, "load reads it back");
        check(nb.currentBranch() == "idea" && nb.head() == c2, "branch and head restored");
        check(*nb.getCommit(c1)->notes.find("plan") == "line: one\nline 2", "multi-line note survives");
        check(nb.getCommit(c2)->parent1 == c1, "parent links survive");
        check(nb.findNote("wip") && nb.hasUncommittedChanges(), "uncommitted edits survive");
        string c3 = nb.commit("third");
        check(nb.getCommit(c3)->seq == 3, "commit numbers carry on after loading");
        nb.switchBranch("main");
        check(*nb.findNote("plan") == "line: one\nline 2", "other branch still works");
    }
    {
        Notebook empty, loaded;
        check(saveNotebook(empty, path) && loadNotebook(loaded, path) == 0, "boundary: empty notebook round trip");
        check(loaded.head().empty() && loaded.notes().size() == 0, "boundary: empty notebook stays empty");
    }
    {
        Notebook nb;
        check(loadNotebook(nb, "no_such_file.dat") == 1, "invalid: missing file");
        ofstream(path) << "chronicle 1\n4:main\n1\n1\n4:main\n";   //cut short
        Notebook nb2;
        check(loadNotebook(nb2, path) == 2, "invalid: truncated file");
        ofstream(path) << "chronicle 1\n4:main\n0\n1\n4:main\n8:deadbeef\n0\n0\n";   //branch points nowhere
        Notebook nb3;
        check(loadNotebook(nb3, path) == 2, "invalid: branch pointing at a missing commit");
        ofstream(path) << "chronicle 1\n99999999999:main\n";   //length far too big
        Notebook nb4;
        check(loadNotebook(nb4, path) == 2, "invalid: huge length is refused, no crash");
        ofstream(path) << "chronicle 1\n-5:main\n";
        Notebook nb5;
        check(loadNotebook(nb5, path) == 2, "invalid: negative length is refused, no crash");
    }
    remove(path.c_str());
}

void testBigDiff() {
    cout << "Very long notes\n";
    string a, b;
    for (int i = 0; i < 6000; i++) {
        a += "old " + to_string(i) + "\n";
        b += "new " + to_string(i) + "\n";
    }
    string out = diffLines(a, b);
    check(out.find("too long") != string::npos && out.find("- old 5999") != string::npos &&
          out.find("+ new 5999") != string::npos, "boundary: huge diff falls back instead of crashing");
}

int main() {
    testHash();
    testStackQueue();
    testHashTable();
    testTree();
    testDiff();
    testNotebook();
    testBranches();
    testFixes();
    testSaving();
    testBigDiff();
    cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}

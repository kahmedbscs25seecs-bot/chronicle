//part 4: commits, branches and merge (the commit DAG)
#pragma once
#include <string>
#include <ctime>
#include "hashtable.h"
#include "notetree.h"
#include "stackqueue.h"
#include "diff.h"
using namespace std;

//a snapshot of the notes plus up to two parents (two = merge)
struct Commit {
    string id, parent1, parent2;
    string message, time;
    int seq;                       //1 for the first commit, 2 for the next...
    NoteTree notes;
};

//one undoable edit: the note before and after
struct Edit {
    string name;
    bool existedBefore;
    string before;
    bool existsAfter;
    string after;
};

class Notebook;
bool saveNotebook(Notebook& nb, const string& path);
int loadNotebook(Notebook& nb, const string& path);

class Notebook {
    friend bool saveNotebook(Notebook& nb, const string& path);
    friend int loadNotebook(Notebook& nb, const string& path);

    HashTable<Commit> commits;     //id -> commit
    HashTable<string> branches;    //branch name -> newest commit id
    string branch = "main";
    NoteTree working;              //notes being edited now
    string loaded;                 //notes as they were after the last commit, restore or switch
    Stack<Edit> undoStack, redoStack;
    int counter = 0;

    void apply(const string& name, bool exists, const string& content) {
        if (exists) working.put(name, content);
        else working.remove(name);
    }

    void record(const string& name, bool existsAfter, const string& after) {
        const string* old = working.find(name);
        undoStack.push({name, old != nullptr, old ? *old : "", existsAfter, after});
        redoStack.clear();
    }

    static string now() {
        time_t t = time(nullptr);
        char buf[32];
        tm* local = localtime(&t);
        if (local && strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", local)) return buf;
        return "unknown";
    }

    string makeCommit(const string& message, const string& p1, const string& p2, const NoteTree& notes) {
        Commit c;
        c.parent1 = p1;
        c.parent2 = p2;
        c.message = message.empty() ? "(no message)" : message;
        c.time = now();
        c.notes = notes;
        c.seq = ++counter;
        c.id = fnv1a(p1 + p2 + c.message + c.time + to_string(c.seq) + notes.serialize());
        while (commits.contains(c.id)) c.id = fnv1a(c.id + "x");   //rare clash, hash again

        commits.put(c.id, c);
        branches.put(branch, c.id);
        load(notes);
        return c.id;
    }

    void load(const NoteTree& notes) {
        working = notes;
        loaded = notes.serialize();
        undoStack.clear();
        redoStack.clear();
    }

    //BFS over parent links, the seen table stops shared ancestors repeating
    void bfs(Queue<string>& queue, HashTable<bool>& seen) {
        while (!queue.empty()) {
            Commit* c = commits.get(queue.dequeue());
            for (const string& p : {c->parent1, c->parent2}) {
                if (!p.empty() && !seen.contains(p)) {
                    seen.put(p, true);
                    queue.enqueue(p);
                }
            }
        }
    }

    //everything seen, newest first (insertion sort on seq)
    template <typename F>
    void visitNewestFirst(HashTable<bool>& seen, F visit) {
        int n = 0;
        Commit** list = new Commit*[seen.size() + 1];
        seen.forEach([&](const string& id, bool) {
            Commit* c = commits.get(id);
            int i = n++;
            while (i > 0 && list[i - 1]->seq < c->seq) {
                list[i] = list[i - 1];
                i--;
            }
            list[i] = c;
        });
        for (int i = 0; i < n; i++) visit(*list[i]);
        delete[] list;
    }

    void markAncestors(const string& start, HashTable<bool>& seen) {
        Queue<string> queue;
        if (!start.empty()) {
            seen.put(start, true);
            queue.enqueue(start);
        }
        bfs(queue, seen);
    }

    //nearest commit that both branches came from
    string commonAncestor(const string& a, const string& b) {
        HashTable<bool> fromA;
        markAncestors(a, fromA);
        string best;
        int bestSeq = 0;
        HashTable<bool> fromB;
        markAncestors(b, fromB);
        fromB.forEach([&](const string& id, bool) {
            Commit* c = commits.get(id);
            if (fromA.contains(id) && c->seq > bestSeq) {
                best = id;
                bestSeq = c->seq;
            }
        });
        return best;
    }

public:
    Notebook() {
        branches.put("main", "");
        loaded = working.serialize();
    }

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

    string head() { return *branches.get(branch); }
    string currentBranch() const { return branch; }
    Commit* getCommit(const string& id) { return commits.get(id); }

    bool hasUncommittedChanges() {
        Commit* c = commits.get(head());
        return working.serialize() != (c ? c->notes.serialize() : "");
    }

    //edits made since the last commit, restore or switch
    bool hasUnsavedEdits() const { return working.serialize() != loaded; }

    //returns "" when nothing changed
    string commit(const string& message) {
        if (!hasUncommittedChanges()) return "";
        return makeCommit(message, head(), "", working);
    }

    //0 ok, 1 no such commit, 2 unsaved edits would be lost
    int restore(const string& id) {
        Commit* c = commits.get(id);
        if (!c) return 1;
        if (hasUnsavedEdits()) return 2;
        load(c->notes);
        return 0;
    }

    //newerId "" means the current notes
    //0 ok, 1 older id unknown, 2 newer id unknown, 3 note in neither
    int diff(const string& name, const string& olderId, const string& newerId, string& out) {
        Commit* older = commits.get(olderId);
        if (!older) return 1;
        Commit* newer = newerId.empty() ? nullptr : commits.get(newerId);
        if (!newerId.empty() && !newer) return 2;

        const string* oldText = older->notes.find(name);
        const string* newText = newer ? newer->notes.find(name) : working.find(name);
        if (!oldText && !newText) return 3;
        out = diffLines(oldText ? *oldText : "", newText ? *newText : "");
        return 0;
    }

    template <typename F>
    void history(F visit) {
        HashTable<bool> seen;
        markAncestors(head(), seen);
        visitNewestFirst(seen, visit);
    }

    //every commit on every branch
    template <typename F>
    void allCommits(F visit) {
        HashTable<bool> seen;
        Queue<string> queue;
        branches.forEach([&](const string&, const string& id) {
            if (!id.empty() && !seen.contains(id)) {
                seen.put(id, true);
                queue.enqueue(id);
            }
        });
        bfs(queue, seen);
        visitNewestFirst(seen, visit);
    }

    //0 ok, 1 bad name, 2 already exists, 3 no commits yet
    int createBranch(const string& name) {
        if (name.empty() || name.find(' ') != string::npos) return 1;
        if (branches.contains(name)) return 2;
        if (head().empty()) return 3;
        branches.put(name, head());
        return 0;
    }

    //0 ok, 1 no such branch, 2 uncommitted changes
    int switchBranch(const string& name) {
        if (!branches.contains(name)) return 1;
        if (hasUncommittedChanges()) return 2;

        branch = name;
        Commit* c = commits.get(head());
        load(c ? c->notes : NoteTree());
        return 0;
    }

    //three-way merge: compare both sides with the commit they share
    //a note changed on one side only takes that change (deletes too)
    //changed on both sides is a clash, and theirs wins
    //returns -1 if not possible, else the number of clashes
    int merge(const string& other, string& newId) {
        if (other == branch || !branches.contains(other)) return -1;
        if (hasUncommittedChanges() || head().empty()) return -1;

        string theirId = *branches.get(other);
        string baseId = commonAncestor(head(), theirId);
        if (theirId.empty() || baseId == theirId) return -1;   //nothing new to bring in

        NoteTree empty;
        const NoteTree& base = baseId.empty() ? empty : commits.get(baseId)->notes;
        const NoteTree& ours = commits.get(head())->notes;
        const NoteTree& theirs = commits.get(theirId)->notes;

        NoteTree result = ours;
        int conflicts = 0;
        HashTable<bool> done;
        auto mergeNote = [&](const string& name, const string&) {
            if (done.contains(name)) return;
            done.put(name, true);
            const string* b = base.find(name);
            const string* o = ours.find(name);
            const string* t = theirs.find(name);
            auto same = [](const string* x, const string* y) {
                return (!x && !y) || (x && y && *x == *y);
            };
            if (same(t, b) || same(o, t)) return;              //keep ours
            if (!same(o, b)) conflicts++;                     //both changed it
            if (t) result.put(name, *t);
            else result.remove(name);
        };
        base.forEach(mergeNote);
        ours.forEach(mergeNote);
        theirs.forEach(mergeNote);

        newId = makeCommit("Merge " + other + " into " + branch, head(), theirId, result);
        return conflicts;
    }

    template <typename F>
    void forEachBranch(F visit) { branches.forEach(visit); }
};

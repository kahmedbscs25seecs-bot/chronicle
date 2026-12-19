//part 4: commits, branches and merge (the commit DAG)
#pragma once
#include <string>
#include <ctime>
#include "hashtable.h"
#include "notetree.h"
#include "stackqueue.h"
using namespace std;

//a snapshot of the notes plus up to two parents (two = merge)
struct Commit {
    string id, parent1, parent2;
    string message, time;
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

class Notebook {
    HashTable<Commit> commits;     //id -> commit
    HashTable<string> branches;    //branch name -> newest commit id
    string branch = "main";
    NoteTree working;              //notes being edited now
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
        c.id = fnv1a(p1 + p2 + c.message + c.time + to_string(++counter) + notes.serialize());

        commits.put(c.id, c);
        branches.put(branch, c.id);
        undoStack.clear();
        redoStack.clear();
        return c.id;
    }

    //BFS over parent links, the seen table stops shared ancestors repeating
    template <typename F>
    void bfs(Queue<string>& queue, HashTable<bool>& seen, F visit) {
        while (!queue.empty()) {
            Commit* c = commits.get(queue.dequeue());
            visit(*c);
            for (const string& p : {c->parent1, c->parent2}) {
                if (!p.empty() && !seen.contains(p)) {
                    seen.put(p, true);
                    queue.enqueue(p);
                }
            }
        }
    }

public:
    Notebook() { branches.put("main", ""); }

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

    //returns "" when nothing changed
    string commit(const string& message) {
        if (!hasUncommittedChanges()) return "";
        return makeCommit(message, head(), "", working);
    }

    bool restore(const string& id) {
        Commit* c = commits.get(id);
        if (!c) return false;
        working = c->notes;
        undoStack.clear();
        redoStack.clear();
        return true;
    }

    template <typename F>
    void history(F visit) {
        HashTable<bool> seen;
        Queue<string> queue;
        if (!head().empty()) {
            queue.enqueue(head());
            seen.put(head(), true);
        }
        bfs(queue, seen, visit);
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
        bfs(queue, seen, visit);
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
        working = c ? c->notes : NoteTree();
        undoStack.clear();
        redoStack.clear();
        return 0;
    }

    //their notes are added to ours, on a clash theirs wins
    //returns -1 if not possible, else the number of clashes
    int merge(const string& other, string& newId) {
        if (other == branch || !branches.contains(other)) return -1;
        if (hasUncommittedChanges() || head().empty()) return -1;

        string theirId = *branches.get(other);
        if (theirId.empty() || theirId == head()) return -1;

        int conflicts = 0;
        NoteTree result = commits.get(head())->notes;
        commits.get(theirId)->notes.forEach([&](const string& name, const string& text) {
            const string* mine = result.find(name);
            if (mine && *mine != text) conflicts++;
            result.put(name, text);
        });

        newId = makeCommit("Merge " + other + " into " + branch, head(), theirId, result);
        working = result;
        return conflicts;
    }

    template <typename F>
    void forEachBranch(F visit) { branches.forEach(visit); }
};

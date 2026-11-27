#pragma once
// ============================================================================
//  Repository.h  -  The high-level "version control" operations.
//
//  ObjectStore is the dumb warehouse (hash -> object). Repository is the
//  smart librarian on top of it. It knows about:
//
//     * the WORKING SET : the notes you are editing right now (a map).
//     * HEAD            : the fingerprint of the latest commit ("where we are").
//     * commit()        : take a snapshot of the working set and pin it in time.
//     * history()       : walk the parent-links backwards -> traverse the DAG.
//
//  This class is the top of the MODEL layer. Notice: it has NO printing and NO
//  input reading. It only knows data + rules. The View and Controller will use
//  it, but it never depends on them. That one-way dependency is the essence
//  of MVC.
// ============================================================================
#include "Objects.h"
#include "ObjectStore.h"
#include <string>
#include <map>
#include <vector>
#include <utility>

namespace chronicle {

// A small bundle we hand to the View when it wants to show history:
// the commit itself plus its own fingerprint.
struct HistoryEntry {
    std::string hash;
    Commit commit;
};

class Repository {
public:
    // ---- Working-set editing (before you commit) ---------------------------
    void addOrEditNote(const std::string& name, const std::string& content);
    bool deleteNote(const std::string& name);          // false if it didn't exist
    bool getNote(const std::string& name, std::string& outContent) const;

    // The current notes on your "desk", as (name -> content).
    const std::map<std::string, std::string>& workingNotes() const;

    // ---- Version control ---------------------------------------------------
    // Snapshot the working set into a new commit. Returns the commit fingerprint.
    // The new commit's parent is whatever HEAD was, which is how the DAG grows.
    std::string commit(const std::string& message);

    // Walk from HEAD backwards along parent links: newest commit first.
    // THIS is a DAG traversal -- the "time machine" of the project.
    std::vector<HistoryEntry> history() const;

    bool hasCommits() const { return !head_.empty(); }
    const std::string& head() const { return head_; }

    // Exposed so later waves (graph building, checkout) can read stored objects.
    const ObjectStore& store() const { return store_; }

private:
    ObjectStore store_;                                   // the hash-map warehouse
    std::map<std::string, std::string> working_;          // name -> current content
    std::string head_;                                    // fingerprint of latest commit ("" = none yet)
};

} // namespace chronicle

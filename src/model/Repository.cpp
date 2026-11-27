// ============================================================================
//  Repository.cpp  -  Implementation of the version-control operations.
// ============================================================================
// Visual Studio flags std::localtime as "deprecated/unsafe" and can turn that
// warning into a hard error under its default security checks. This define
// tells MSVC "I know, let me use the standard function" -- and it is harmless
// on g++/clang, so the code stays portable.
#define _CRT_SECURE_NO_WARNINGS
#include "Repository.h"
#include <ctime>
#include <cstring>

namespace chronicle {

// ---- Working-set editing ---------------------------------------------------

void Repository::addOrEditNote(const std::string& name, const std::string& content) {
    working_[name] = content;   // insert if new, overwrite if it already exists
}

bool Repository::deleteNote(const std::string& name) {
    return working_.erase(name) > 0;   // erase returns how many were removed
}

bool Repository::getNote(const std::string& name, std::string& outContent) const {
    auto it = working_.find(name);
    if (it == working_.end()) return false;
    outContent = it->second;
    return true;
}

const std::map<std::string, std::string>& Repository::workingNotes() const {
    return working_;
}

// ---- The commit: freeze the working set into history -----------------------

std::string Repository::commit(const std::string& message) {
    // STEP 1: Store every current note's content as a Blob, and build a Tree
    //         (snapshot) that records which Blob each note points to.
    Tree tree;
    for (const auto& note : working_) {
        Blob blob;
        blob.content = note.second;                 // the note's text
        std::string blobHash = store_.putBlob(blob); // -> fingerprint (deduped)
        tree.entries[note.first] = blobHash;         // name -> blob fingerprint
    }

    // STEP 2: Store the Tree itself. Its fingerprint identifies this snapshot.
    std::string treeHash = store_.putTree(tree);

    // STEP 3: Build the Commit. Its parent is the OLD head. This single line is
    //         what links commits into a DAG stretching back through time.
    Commit c;
    c.treeHash = treeHash;
    if (!head_.empty()) {
        c.parents.push_back(head_);   // link back to the previous commit
    }
    c.message = message;

    // A human-readable timestamp. std::time gives seconds since 1970; we format
    // it. (We keep it as text so serialization stays simple and deterministic.)
    std::time_t now = std::time(nullptr);
    char buf[64];
    std::tm* lt = std::localtime(&now);
    if (lt && std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", lt)) {
        c.timestamp = buf;
    } else {
        c.timestamp = "unknown-time";
    }

    // STEP 4: Store the commit and move HEAD forward to it.
    std::string commitHash = store_.putCommit(c);
    head_ = commitHash;   // HEAD now points at the commit we just made
    return commitHash;
}

// ---- History: walk the DAG backwards ---------------------------------------

std::vector<HistoryEntry> Repository::history() const {
    std::vector<HistoryEntry> result;

    // Start at HEAD and follow the FIRST parent link each step. For our linear
    // history (no branches yet) this visits every commit newest -> oldest.
    // This is exactly a linked-list / DAG traversal: "follow the pointer".
    std::string current = head_;
    while (!current.empty()) {
        Commit c;
        if (!store_.getCommit(current, c)) break;   // safety: missing object

        HistoryEntry entry;
        entry.hash = current;
        entry.commit = c;
        result.push_back(entry);

        // Move to the parent. If there are no parents, we've reached the very
        // first commit and the loop ends.
        if (c.parents.empty()) {
            current.clear();
        } else {
            current = c.parents.front();
        }
    }

    return result;
}

} // namespace chronicle

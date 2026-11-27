#pragma once
// ============================================================================
//  Objects.h  -  The three kinds of things Chronicle stores.
//
//  Just like Git, the entire system is built from THREE object types. Read
//  these top-to-bottom and you understand the whole data model:
//
//     Blob   = the content of ONE note, at ONE moment.
//     Tree   = a SNAPSHOT: the names of all notes + which Blob each points to.
//     Commit = a point in TIME: which snapshot, plus a link to what came before.
//
//  The Commit's "parents" field is the crucial one: because each commit points
//  back to its parent(s), the commits form a DAG (Directed Acyclic Graph) --
//  the "version history" you can walk backwards through time.
// ============================================================================
#include <string>
#include <map>
#include <vector>

namespace chronicle {

// A Blob is the raw text of a single note version. Nothing else.
// Its identity is its content: hash(content) is its address in the store.
struct Blob {
    std::string content;
};

// A Tree is a full snapshot of the "desk" at commit time:
//   which notes exist, and which Blob (content-fingerprint) each note holds.
// We use std::map (an ordered, balanced-BST-backed container) on purpose:
//   ordering makes the snapshot DETERMINISTIC, so the same set of notes always
//   serializes the same way and therefore hashes to the same fingerprint.
struct Tree {
    std::map<std::string, std::string> entries; // noteName -> blobHash
};

// A Commit is one saved point in history.
struct Commit {
    std::string treeHash;               // fingerprint of the snapshot (Tree)
    std::vector<std::string> parents;   // fingerprints of previous commit(s)
    std::string message;                // human note, e.g. "added graph theory"
    std::string timestamp;              // when it was made (human readable)
};

} // namespace chronicle

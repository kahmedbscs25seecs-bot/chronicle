#pragma once
// ============================================================================
//  ObjectStore.h  -  The content-addressed database (a HASH MAP).
//
//  This is the "hard drive" of Chronicle. You hand it an object; it hashes the
//  object's content, files it under that fingerprint, and hands the fingerprint
//  back to you. Later you look the object up by fingerprint in O(1).
//
//  Data structure: std::unordered_map  (a HASH TABLE).
//     key   = content fingerprint (from hashContent)
//     value = the object itself
//
//  Why a hash table and not, say, a list? Because lookups are constant time on
//  average -- "fetch object a3f9c2" is one jump, not a scan through everything.
//  And because identical content hashes to the same key, duplicate saves are
//  stored exactly once. That free de-duplication is a gift of the hash table.
// ============================================================================
#include "Objects.h"
#include <unordered_map>
#include <string>

namespace chronicle {

class ObjectStore {
public:
    // "put" = store an object, get its fingerprint back.
    // If the same content was stored before, we simply return the existing
    // fingerprint (the hash map already holds it) -- that IS de-duplication.
    std::string putBlob(const Blob& blob);
    std::string putTree(const Tree& tree);
    std::string putCommit(const Commit& commit);

    // "get" = look an object up by its fingerprint.
    // Returns true and fills `out` if found; false if no such fingerprint.
    bool getBlob(const std::string& hash, Blob& out) const;
    bool getTree(const std::string& hash, Tree& out) const;
    bool getCommit(const std::string& hash, Commit& out) const;

    // Handy for the demo: how many unique objects are we storing?
    std::size_t size() const;

private:
    // Serialization: turn an object into a single canonical string so we can
    // hash it. Same object -> same string -> same fingerprint, every time.
    static std::string serializeTree(const Tree& tree);
    static std::string serializeCommit(const Commit& commit);

    // The three hash tables. Split by type so lookups stay clean and typed.
    std::unordered_map<std::string, Blob>   blobs_;
    std::unordered_map<std::string, Tree>   trees_;
    std::unordered_map<std::string, Commit> commits_;
};

} // namespace chronicle

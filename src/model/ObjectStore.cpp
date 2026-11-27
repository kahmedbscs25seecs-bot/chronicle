// ============================================================================
//  ObjectStore.cpp  -  Implementation of the content-addressed hash store.
// ============================================================================
#include "ObjectStore.h"
#include "../common/Hash.h"
#include <sstream>

namespace chronicle {

// ---- Serialization ---------------------------------------------------------
// To hash a Tree or Commit we first flatten it into ONE canonical string.
// "Canonical" means: the same logical object always produces the exact same
// text, so it always produces the same fingerprint. We rely on std::map being
// ordered so the entries always come out in the same sequence.

std::string ObjectStore::serializeTree(const Tree& tree) {
    std::ostringstream oss;
    oss << "tree\n";
    for (const auto& entry : tree.entries) {
        // entry.first = note name, entry.second = blob fingerprint
        oss << entry.first << ' ' << entry.second << '\n';
    }
    return oss.str();
}

std::string ObjectStore::serializeCommit(const Commit& commit) {
    std::ostringstream oss;
    oss << "commit\n";
    oss << "tree " << commit.treeHash << '\n';
    for (const auto& parent : commit.parents) {
        oss << "parent " << parent << '\n';
    }
    oss << "time " << commit.timestamp << '\n';
    oss << "message " << commit.message << '\n';
    return oss.str();
}

// ---- put: store and return the fingerprint ---------------------------------

std::string ObjectStore::putBlob(const Blob& blob) {
    // A blob's identity is simply the hash of its content.
    std::string id = hashContent(blob.content);
    blobs_[id] = blob;   // if id already exists, this just overwrites with
                         // identical data -> effectively free de-duplication.
    return id;
}

std::string ObjectStore::putTree(const Tree& tree) {
    std::string id = hashContent(serializeTree(tree));
    trees_[id] = tree;
    return id;
}

std::string ObjectStore::putCommit(const Commit& commit) {
    std::string id = hashContent(serializeCommit(commit));
    commits_[id] = commit;
    return id;
}

// ---- get: look up by fingerprint (O(1) average on the hash table) ----------

bool ObjectStore::getBlob(const std::string& hash, Blob& out) const {
    auto it = blobs_.find(hash);
    if (it == blobs_.end()) return false;
    out = it->second;
    return true;
}

bool ObjectStore::getTree(const std::string& hash, Tree& out) const {
    auto it = trees_.find(hash);
    if (it == trees_.end()) return false;
    out = it->second;
    return true;
}

bool ObjectStore::getCommit(const std::string& hash, Commit& out) const {
    auto it = commits_.find(hash);
    if (it == commits_.end()) return false;
    out = it->second;
    return true;
}

std::size_t ObjectStore::size() const {
    return blobs_.size() + trees_.size() + commits_.size();
}

} // namespace chronicle

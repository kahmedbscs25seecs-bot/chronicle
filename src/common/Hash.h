#pragma once
// ============================================================================
//  Hash.h  -  Turning any text into a short, fixed-length "fingerprint".
//
//  This is the heart of a content-addressed store. We use the FNV-1a hashing
//  algorithm: it is tiny, fast, and good enough for a teaching version-control
//  system. (Real Git uses SHA-1/SHA-256; the IDEA is identical.)
//
//  A hash function must have two properties for us:
//    1. DETERMINISTIC : same input  -> always the same fingerprint.
//    2. AVALANCHE     : tiny change -> completely different fingerprint.
// ============================================================================
#include <string>
#include <cstdint>

namespace chronicle {

// Hash a piece of text and return its fingerprint as a hex string like "9a3f1c...".
std::string hashContent(const std::string& data);

} // namespace chronicle

// ============================================================================
//  Hash.cpp  -  Implementation of the FNV-1a hash.
// ============================================================================
#include "Hash.h"
#include <sstream>
#include <iomanip>

namespace chronicle {

std::string hashContent(const std::string& data) {
    // ---- FNV-1a, 64-bit variant --------------------------------------------
    // We start from a fixed "offset basis" and, for every byte, we:
    //    1. XOR the byte into our running number,
    //    2. multiply by a fixed large prime.
    // The multiply-and-mix is what causes the "avalanche" effect: one changed
    // byte cascades into a totally different final number.
    const uint64_t FNV_OFFSET = 1469598103934665603ULL; // starting value
    const uint64_t FNV_PRIME  = 1099511628211ULL;        // the magic prime

    uint64_t hash = FNV_OFFSET;
    for (unsigned char byte : data) {   // unsigned so values are 0..255
        hash ^= byte;                   // step 1: fold the byte in
        hash *= FNV_PRIME;              // step 2: stir the pot
    }

    // Convert the 64-bit number into a readable 16-character hex string.
    // std::hex switches the stream to base-16; setw/setfill pad short values
    // with leading zeros so every fingerprint is the same length.
    std::ostringstream oss;
    oss << std::hex << std::setw(16) << std::setfill('0') << hash;
    return oss.str();
}

} // namespace chronicle

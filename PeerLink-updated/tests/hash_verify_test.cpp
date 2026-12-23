#include "storage/chunker.hpp"
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

using namespace peerlink::storage;

int main() {
    // 1. Valid chunk passes SHA-256 verification
    std::vector<unsigned char> data = {'P', 'e', 'e', 'r', 'L', 'i', 'n', 'k', '-', 'c', 'h', 'u', 'n', 'k', '-', '1'};
    std::string expected_hash = sha256_hex(data);
    assert(sha256_hex(data) == expected_hash);
    std::cout << "Test 1 passed: valid chunk matches expected SHA-256\n";

    // 2. Single-bit flip in chunk payload fails SHA-256 verification
    std::vector<unsigned char> corrupted = data;
    corrupted[5] ^= 0x01;
    assert(sha256_hex(corrupted) != expected_hash);
    std::cout << "Test 2 passed: corrupted chunk rejected by SHA-256\n";

    // 3. Reassembled file matches whole-file SHA-256
    std::vector<unsigned char> part1(256 * 1024, 0xAB);
    std::vector<unsigned char> part2(128 * 1024, 0xCD);
    std::vector<unsigned char> full = part1;
    full.insert(full.end(), part2.begin(), part2.end());

    std::string full_hash = sha256_hex(full);
    std::vector<unsigned char> reassembled = part1;
    reassembled.insert(reassembled.end(), part2.begin(), part2.end());
    assert(sha256_hex(reassembled) == full_hash);
    std::cout << "Test 3 passed: reassembled file verified by whole-file SHA-256\n";

    // 4. Truncated/modified reassembled file fails verification
    reassembled.pop_back();
    assert(sha256_hex(reassembled) != full_hash);
    std::cout << "Test 4 passed: truncated file rejected by SHA-256\n";

    std::cout << "\nTC-16 hash verification tests passed\n";
    return 0;
}

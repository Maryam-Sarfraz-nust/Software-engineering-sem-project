#include "storage/chunker.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

int main() {
    using namespace peerlink::storage;

    // Test 1: SHA-256 known test value
    const std::string text = "abc";

    std::vector<std::uint8_t> input(
        text.begin(), text.end()
    );

    assert(
        sha256_hex(input) ==
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
    );

    std::cout << "Test 1 passed: SHA-256\n";

    // Test 2: Create a 2 MB test file in memory
    constexpr std::size_t FILE_SIZE = 2U * 1024U * 1024U;

    std::vector<std::uint8_t> file_data(FILE_SIZE);

    for (std::size_t i = 0; i < file_data.size(); ++i) {
        file_data[i] = static_cast<std::uint8_t>(i % 251);
    }

    // Test 3: Split file into chunks
    FileManifest manifest =
        split_into_chunks("testfile.bin", file_data);

    assert(manifest.total_size == FILE_SIZE);
    assert(manifest.file_name == "testfile.bin");
    assert(manifest.chunks.size() == 8);

    std::cout << "Test 2 passed: 2 MB file split into 8 chunks\n";

    // Test 4: Verify chunk sizes and hashes
    for (std::size_t i = 0; i < manifest.chunks.size(); ++i) {
        const auto& chunk = manifest.chunks[i];

        assert(chunk.index == i);
        assert(chunk.data.size() == CHUNK_SIZE_BYTES);
        assert(chunk.chunk_id == sha256_hex(chunk.data));
        assert(chunk.chunk_id.size() == 64);
    }

    std::cout << "Test 3 passed: 256 KB chunks and SHA-256 hashes\n";

    // Test 5: Verify whole-file hash
    assert(manifest.file_id == sha256_hex(file_data));

    std::cout << "Test 4 passed: Whole-file SHA-256\n";

    // Test 6: FILE_ANNOUNCE encoding/decoding
    auto encoded = encode_file_announce(manifest);

    FileManifest decoded;

    assert(decode_file_announce(encoded, decoded));

    assert(decoded.file_id == manifest.file_id);
    assert(decoded.file_name == manifest.file_name);
    assert(decoded.total_size == manifest.total_size);
    assert(decoded.chunks.size() == manifest.chunks.size());

    for (std::size_t i = 0; i < decoded.chunks.size(); ++i) {
        assert(decoded.chunks[i].index == manifest.chunks[i].index);
        assert(decoded.chunks[i].chunk_id == manifest.chunks[i].chunk_id);
    }

    std::cout << "Test 5 passed: FILE_ANNOUNCE codec\n";

    // Test 7: Reject corrupted FILE_ANNOUNCE
    encoded.pop_back();

    FileManifest invalid;

    assert(!decode_file_announce(encoded, invalid));

    std::cout << "Test 6 passed: Invalid payload rejected\n";

    std::cout << "\nTC-11 chunker tests passed\n";

    return 0;
}

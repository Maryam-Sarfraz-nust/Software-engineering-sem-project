#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace peerlink::storage {

constexpr std::size_t CHUNK_SIZE_BYTES = 256U * 1024U; // 256 KB

struct Chunk {
    std::uint32_t index{0};
    std::string chunk_id; // hex SHA-256
    std::vector<std::uint8_t> data;
};

struct FileManifest {
    std::string file_id;   // hex SHA-256 of whole file
    std::string file_name;
    std::uint64_t total_size{0};
    std::vector<Chunk> chunks;
};

std::string sha256_hex(const std::uint8_t* data, std::size_t len);
std::string sha256_hex(const std::vector<std::uint8_t>& data);

FileManifest split_into_chunks(
    const std::string& file_name,
    const std::vector<std::uint8_t>& file_bytes,
    std::size_t chunk_size = CHUNK_SIZE_BYTES);

std::vector<std::uint8_t> encode_file_announce(const FileManifest& manifest);
bool decode_file_announce(const std::vector<std::uint8_t>& payload, FileManifest& out);

}

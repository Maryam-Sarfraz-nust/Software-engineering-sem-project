#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace peerlink::storage {

struct ChunkLocation {
    std::string chunk_id;
    std::uint32_t chunk_index{0};
    std::vector<std::string> holder_peer_ids;
};

struct FileIndexEntry {
    std::string file_id;
    std::string file_name;
    std::uint64_t total_size{0};
    std::vector<ChunkLocation> chunks;
};

struct PeerIndex {
    std::map<std::string, FileIndexEntry> files;

    void upsert_file(const FileIndexEntry& entry);
    bool has_file(const std::string& file_id) const;
    bool has_complete_chunks_for(const std::string& file_id, std::size_t expected_chunks) const;
};

std::vector<std::uint8_t> encode_index_sync(const PeerIndex& index);
bool decode_index_sync(const std::vector<std::uint8_t>& payload, PeerIndex& out);
void apply_index_sync(PeerIndex& joiner_index, const std::vector<std::uint8_t>& payload);

}

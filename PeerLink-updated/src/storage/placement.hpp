#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace peerlink::storage {
constexpr std::size_t REPLICATION_FACTOR = 2;

struct PlacementResult {
    bool ok{false};
    std::string error;
    std::map<std::string, std::vector<std::string>> chunk_to_peers;
};

std::uint64_t fnv1a_64(const std::string& value);
PlacementResult plan_chunk_placement(
    const std::vector<std::string>& chunk_ids,
    const std::vector<std::string>& peer_ids);

std::vector<std::uint8_t> encode_chunk_store(
    const std::string& file_id,
    std::uint32_t chunk_index,
    const std::string& chunk_id,
    const std::vector<std::uint8_t>& data);

bool decode_chunk_store(
    const std::vector<std::uint8_t>& payload,
    std::string& file_id,
    std::uint32_t& chunk_index,
    std::string& chunk_id,
    std::vector<std::uint8_t>& data);

std::vector<std::uint8_t> encode_chunk_stored(
    const std::string& chunk_id,
    std::uint8_t status);

bool decode_chunk_stored(
    const std::vector<std::uint8_t>& payload,
    std::string& chunk_id,
    std::uint8_t& status);
}

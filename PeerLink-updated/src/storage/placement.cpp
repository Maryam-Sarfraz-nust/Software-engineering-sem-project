#include "storage/placement.hpp"
#include "protocol/header.hpp"
#include <algorithm>
#include <set>

namespace peerlink::storage {
namespace {
struct Candidate {
    std::string peer_id;
    std::uint64_t score;
};

void write_str(std::vector<std::uint8_t>& out, const std::string& s) {
    peerlink::put_u16(out, static_cast<std::uint16_t>(s.size()));
    out.insert(out.end(), s.begin(), s.end());
}

bool read_str(const std::vector<std::uint8_t>& in, std::size_t& pos, std::string& out) {
    std::uint16_t len = 0;
    if (!peerlink::get_u16(in, pos, len)) return false;
    if (pos + len > in.size()) return false;
    out.assign(reinterpret_cast<const char*>(in.data() + pos), len);
    pos += len;
    return true;
}
} // namespace

std::uint64_t fnv1a_64(const std::string& value) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (unsigned char c : value) {
        hash ^= static_cast<std::uint64_t>(c);
        hash *= 1099511628211ULL;
    }
    return hash;
}

PlacementResult plan_chunk_placement(
    const std::vector<std::string>& chunk_ids,
    const std::vector<std::string>& peer_ids) {
    PlacementResult res;
    std::set<std::string> unique_peers(peer_ids.begin(), peer_ids.end());
    if (unique_peers.size() < REPLICATION_FACTOR) {
        res.error = "Need at least 2 distinct peers for replication";
        return res;
    }
    if (chunk_ids.size() >= 2 && unique_peers.size() < 3) {
        res.error = "Need at least 3 peers so no single peer holds all chunks";
        return res;
    }

    std::map<std::string, std::size_t> peer_counts;
    for (const auto& cid : chunk_ids) {
        std::vector<Candidate> ranked;
        ranked.reserve(unique_peers.size());
        for (const auto& pid : unique_peers) {
            ranked.push_back({pid, fnv1a_64(cid + ":" + pid)});
        }
        std::sort(ranked.begin(), ranked.end(), [](const Candidate& a, const Candidate& b) {
            if (a.score != b.score) return a.score > b.score;
            return a.peer_id < b.peer_id;
        });
        std::vector<std::string> chosen;
        for (std::size_t i = 0; i < REPLICATION_FACTOR; ++i) {
            chosen.push_back(ranked[i].peer_id);
            peer_counts[ranked[i].peer_id]++;
        }
        res.chunk_to_peers[cid] = std::move(chosen);
    }

    if (chunk_ids.size() >= 2) {
        for (const auto& pid : unique_peers) {
            if (peer_counts[pid] >= chunk_ids.size()) {
                bool swapped = false;
                for (auto& [cid, holders] : res.chunk_to_peers) {
                    auto it = std::find(holders.begin(), holders.end(), pid);
                    if (it == holders.end()) continue;
                    for (const auto& alt : unique_peers) {
                        if (alt == pid) continue;
                        if (std::find(holders.begin(), holders.end(), alt) != holders.end()) continue;
                        if (peer_counts[alt] + 1 < chunk_ids.size()) {
                            *it = alt;
                            peer_counts[pid]--;
                            peer_counts[alt]++;
                            swapped = true;
                            break;
                        }
                    }
                    if (swapped && peer_counts[pid] < chunk_ids.size()) break;
                }
                if (peer_counts[pid] >= chunk_ids.size()) {
                    res.error = "Unable to satisfy no-whole-file rule";
                    return res;
                }
            }
        }
    }

    res.ok = true;
    return res;
}

std::vector<std::uint8_t> encode_chunk_store(
    const std::string& file_id,
    std::uint32_t chunk_index,
    const std::string& chunk_id,
    const std::vector<std::uint8_t>& data) {
    std::vector<std::uint8_t> out;
    write_str(out, file_id);
    peerlink::put_u32(out, chunk_index);
    write_str(out, chunk_id);
    peerlink::put_u32(out, static_cast<std::uint32_t>(data.size()));
    out.insert(out.end(), data.begin(), data.end());
    return out;
}

bool decode_chunk_store(
    const std::vector<std::uint8_t>& payload,
    std::string& file_id,
    std::uint32_t& chunk_index,
    std::string& chunk_id,
    std::vector<std::uint8_t>& data) {
    std::size_t pos = 0;
    if (!read_str(payload, pos, file_id)) return false;
    if (!peerlink::get_u32(payload, pos, chunk_index)) return false;
    if (!read_str(payload, pos, chunk_id)) return false;
    std::uint32_t len = 0;
    if (!peerlink::get_u32(payload, pos, len)) return false;
    if (pos + len > payload.size()) return false;
    data.assign(payload.begin() + pos, payload.begin() + pos + len);
    return true;
}

std::vector<std::uint8_t> encode_chunk_stored(
    const std::string& chunk_id,
    std::uint8_t status) {
    std::vector<std::uint8_t> out;
    write_str(out, chunk_id);
    out.push_back(status);
    return out;
}

bool decode_chunk_stored(
    const std::vector<std::uint8_t>& payload,
    std::string& chunk_id,
    std::uint8_t& status) {
    std::size_t pos = 0;
    if (!read_str(payload, pos, chunk_id)) return false;
    if (pos >= payload.size()) return false;
    status = payload[pos];
    return true;
}
}

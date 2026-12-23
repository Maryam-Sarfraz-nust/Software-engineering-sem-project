#include "storage/index_sync.hpp"
#include "protocol/header.hpp"

namespace peerlink::storage {
namespace {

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

void write_u64(std::vector<std::uint8_t>& out, std::uint64_t v) {
    peerlink::put_u32(out, static_cast<std::uint32_t>(v >> 32));
    peerlink::put_u32(out, static_cast<std::uint32_t>(v & 0xFFFFFFFFULL));
}

bool read_u64(const std::vector<std::uint8_t>& in, std::size_t& pos, std::uint64_t& v) {
    std::uint32_t hi = 0, lo = 0;
    if (!peerlink::get_u32(in, pos, hi)) return false;
    if (!peerlink::get_u32(in, pos, lo)) return false;
    v = (static_cast<std::uint64_t>(hi) << 32) | lo;
    return true;
}

} // namespace

void PeerIndex::upsert_file(const FileIndexEntry& entry) {
    files[entry.file_id] = entry;
}

bool PeerIndex::has_file(const std::string& file_id) const {
    return files.find(file_id) != files.end();
}

bool PeerIndex::has_complete_chunks_for(const std::string& file_id, std::size_t expected_chunks) const {
    auto it = files.find(file_id);
    if (it == files.end()) return false;
    return it->second.chunks.size() == expected_chunks;
}

std::vector<std::uint8_t> encode_index_sync(const PeerIndex& index) {
    std::vector<std::uint8_t> out;
    peerlink::put_u16(out, static_cast<std::uint16_t>(index.files.size()));
    for (const auto& [fid, entry] : index.files) {
        (void)fid;
        write_str(out, entry.file_id);
        write_str(out, entry.file_name);
        write_u64(out, entry.total_size);
        peerlink::put_u16(out, static_cast<std::uint16_t>(entry.chunks.size()));
        for (const auto& chunk : entry.chunks) {
            write_str(out, chunk.chunk_id);
            peerlink::put_u32(out, chunk.chunk_index);
            peerlink::put_u16(out, static_cast<std::uint16_t>(chunk.holder_peer_ids.size()));
            for (const auto& pid : chunk.holder_peer_ids) {
                write_str(out, pid);
            }
        }
    }
    return out;
}

bool decode_index_sync(const std::vector<std::uint8_t>& payload, PeerIndex& out) {
    PeerIndex parsed;
    std::size_t pos = 0;
    std::uint16_t file_count = 0;
    if (!peerlink::get_u16(payload, pos, file_count)) return false;

    for (std::uint16_t f = 0; f < file_count; ++f) {
        FileIndexEntry entry;
        if (!read_str(payload, pos, entry.file_id)) return false;
        if (!read_str(payload, pos, entry.file_name)) return false;
        if (!read_u64(payload, pos, entry.total_size)) return false;

        std::uint16_t chunk_count = 0;
        if (!peerlink::get_u16(payload, pos, chunk_count)) return false;
        for (std::uint16_t c = 0; c < chunk_count; ++c) {
            ChunkLocation chunk;
            if (!read_str(payload, pos, chunk.chunk_id)) return false;
            if (!peerlink::get_u32(payload, pos, chunk.chunk_index)) return false;

            std::uint16_t holder_count = 0;
            if (!peerlink::get_u16(payload, pos, holder_count)) return false;
            for (std::uint16_t h = 0; h < holder_count; ++h) {
                std::string pid;
                if (!read_str(payload, pos, pid)) return false;
                chunk.holder_peer_ids.push_back(pid);
            }
            entry.chunks.push_back(std::move(chunk));
        }
        parsed.upsert_file(entry);
    }

    out = std::move(parsed);
    return true;
}

void apply_index_sync(PeerIndex& joiner_index, const std::vector<std::uint8_t>& payload) {
    PeerIndex incoming;
    if (!decode_index_sync(payload, incoming)) return;
    for (const auto& [fid, entry] : incoming.files) {
        (void)fid;
        joiner_index.upsert_file(entry);
    }
}

}

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace peerlink::storage {

struct DownloadChunk {
    std::uint32_t index{};
    std::string chunk_id;
    std::vector<std::string> holders;
};

struct DownloadResult {
    bool ok{false};
    std::string error;
    std::vector<std::uint8_t> file_data;
    std::size_t workers_used{0};
    double throughput_mbps{0.0};
};

using ChunkFetcher = std::function<bool(
    const std::string& peer_id,
    const DownloadChunk& chunk,
    std::vector<std::uint8_t>& data
)>;

DownloadResult download_parallel(
    const std::vector<DownloadChunk>& chunks,
    const ChunkFetcher& fetcher,
    std::size_t worker_count = 2
);

std::vector<std::uint8_t> encode_chunk_request(
    const std::string& chunk_id
);

bool decode_chunk_request(
    const std::vector<std::uint8_t>& payload,
    std::string& chunk_id
);

std::vector<std::uint8_t> encode_chunk_data(
    const std::string& chunk_id,
    const std::vector<std::uint8_t>& data
);

bool decode_chunk_data(
    const std::vector<std::uint8_t>& payload,
    std::string& chunk_id,
    std::vector<std::uint8_t>& data
);

}

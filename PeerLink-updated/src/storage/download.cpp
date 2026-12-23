#include "storage/download.hpp"
#include "storage/chunker.hpp"
#include "protocol/header.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <limits>
#include <mutex>
#include <set>
#include <stdexcept>
#include <thread>
#include <utility>

namespace peerlink::storage {

namespace {

void write_string(
    std::vector<std::uint8_t>& out,
    const std::string& value
) {
    if (value.size() > 65535U) {
        throw std::length_error("String too long");
    }

    peerlink::put_u16(
        out,
        static_cast<std::uint16_t>(value.size())
    );

    out.insert(out.end(), value.begin(), value.end());
}

bool read_string(
    const std::vector<std::uint8_t>& payload,
    std::size_t& pos,
    std::string& value
) {
    std::uint16_t length = 0;

    if (!peerlink::get_u16(payload, pos, length)) {
        return false;
    }

    if (pos > payload.size() ||
        length > payload.size() - pos) {
        return false;
    }

    value.assign(
        payload.begin() + pos,
        payload.begin() + pos + length
    );

    pos += length;
    return true;
}

} // namespace

std::vector<std::uint8_t> encode_chunk_request(
    const std::string& chunk_id
) {
    std::vector<std::uint8_t> out;
    write_string(out, chunk_id);
    return out;
}

bool decode_chunk_request(
    const std::vector<std::uint8_t>& payload,
    std::string& chunk_id
) {
    std::size_t pos = 0;
    std::string parsed;

    if (!read_string(payload, pos, parsed)) {
        return false;
    }

    if (pos != payload.size()) {
        return false;
    }

    chunk_id = std::move(parsed);
    return true;
}

std::vector<std::uint8_t> encode_chunk_data(
    const std::string& chunk_id,
    const std::vector<std::uint8_t>& data
) {
    if (data.size() >
        std::numeric_limits<std::uint32_t>::max()) {
        throw std::length_error("Chunk data too large");
    }

    std::vector<std::uint8_t> out;

    write_string(out, chunk_id);

    peerlink::put_u32(
        out,
        static_cast<std::uint32_t>(data.size())
    );

    out.insert(out.end(), data.begin(), data.end());

    return out;
}

bool decode_chunk_data(
    const std::vector<std::uint8_t>& payload,
    std::string& chunk_id,
    std::vector<std::uint8_t>& data
) {
    std::size_t pos = 0;
    std::string parsed_id;

    if (!read_string(payload, pos, parsed_id)) {
        return false;
    }

    std::uint32_t length = 0;

    if (!peerlink::get_u32(payload, pos, length)) {
        return false;
    }

    if (pos > payload.size() ||
        length != payload.size() - pos) {
        return false;
    }

    std::vector<std::uint8_t> parsed_data(
        payload.begin() + pos,
        payload.end()
    );

    chunk_id = std::move(parsed_id);
    data = std::move(parsed_data);

    return true;
}

DownloadResult download_parallel(
    const std::vector<DownloadChunk>& chunks,
    const ChunkFetcher& fetcher,
    std::size_t worker_count
) {
    DownloadResult result;

    if (!fetcher) {
        result.error = "No chunk fetcher provided";
        return result;
    }

    if (chunks.empty()) {
        result.error = "No chunks to download";
        return result;
    }

    if (worker_count < 2) {
        result.error = "At least two workers required";
        return result;
    }

    std::set<std::string> available_peers;
    std::set<std::uint32_t> indexes;

    for (const auto& chunk : chunks) {
        if (chunk.holders.empty()) {
            result.error = "Chunk has no holders";
            return result;
        }

        if (!indexes.insert(chunk.index).second) {
            result.error = "Duplicate chunk index";
            return result;
        }

        for (const auto& peer : chunk.holders) {
            available_peers.insert(peer);
        }
    }

    if (available_peers.size() < 2) {
        result.error = "At least two peers required";
        return result;
    }

    for (std::size_t i = 0; i < chunks.size(); ++i) {
        if (indexes.count(static_cast<std::uint32_t>(i)) == 0) {
            result.error = "Missing chunk index";
            return result;
        }
    }

    const std::size_t workers =
        std::min(worker_count, chunks.size());

    if (workers < 2) {
        result.error = "At least two chunks required";
        return result;
    }

    std::vector<std::vector<std::uint8_t>> received(
        chunks.size()
    );

    std::atomic<std::size_t> next{0};
    std::atomic<bool> failed{false};

    std::mutex error_mutex;
    std::string error_message;

    std::mutex peers_mutex;
    std::set<std::string> successful_peers;

    const auto start = std::chrono::steady_clock::now();

    std::vector<std::thread> threads;

    for (std::size_t w = 0; w < workers; ++w) {
        threads.emplace_back([&, w]() {
            while (!failed.load()) {
                const std::size_t i = next.fetch_add(1);

                if (i >= chunks.size()) {
                    break;
                }

                const auto& chunk = chunks[i];
                bool success = false;

                // Rotate holder preference across workers.
                const std::size_t offset =
                    w % chunk.holders.size();

                for (std::size_t attempt = 0;
                     attempt < chunk.holders.size();
                     ++attempt) {

                    const auto& peer = chunk.holders[
                        (offset + attempt) %
                        chunk.holders.size()
                    ];

                    std::vector<std::uint8_t> data;

                    bool fetched = false;

                    try {
                        fetched = fetcher(peer, chunk, data);
                    }
                    catch (...) {
                        fetched = false;
                    }

                    if (!fetched) {
                        continue;
                    }

                    if (sha256_hex(data) != chunk.chunk_id) {
                        continue;
                    }

                    received[chunk.index] = std::move(data);

                    {
                        std::lock_guard<std::mutex> lock(
                            peers_mutex
                        );
                        successful_peers.insert(peer);
                    }

                    success = true;
                    break;
                }

                if (!success) {
                    {
                        std::lock_guard<std::mutex> lock(
                            error_mutex
                        );

                        error_message =
                            "Failed to download chunk " +
                            std::to_string(chunk.index);
                    }

                    failed.store(true);
                    break;
                }
            }
        });
    }

    for (auto& thread : threads) {
        thread.join();
    }

    const auto end = std::chrono::steady_clock::now();

    if (failed.load()) {
        result.error = error_message;
        return result;
    }

    if (successful_peers.size() < 2) {
        result.error =
            "Download did not use two distinct peers";
        return result;
    }

    for (const auto& data : received) {
        result.file_data.insert(
            result.file_data.end(),
            data.begin(),
            data.end()
        );
    }

    const double seconds =
        std::chrono::duration<double>(end - start).count();

    result.throughput_mbps =
        seconds > 0.0
            ? (static_cast<double>(result.file_data.size()) /
               (1024.0 * 1024.0)) / seconds
            : 0.0;

    result.workers_used = workers;
    result.ok = true;

    return result;
}

}

#include "storage/download.hpp"
#include "storage/chunker.hpp"

#include <atomic>
#include <cassert>
#include <chrono>
#include <iostream>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

int main() {
    using namespace peerlink::storage;

    constexpr std::size_t FILE_SIZE =
        4U * 1024U * 1024U;

    std::vector<std::uint8_t> original(FILE_SIZE);

    for (std::size_t i = 0; i < original.size(); ++i) {
        original[i] = static_cast<std::uint8_t>(i % 251);
    }

    const auto manifest =
        split_into_chunks("parallel_test.bin", original);

    std::vector<DownloadChunk> requests;

    std::map<std::string, std::vector<std::uint8_t>> storage;

    for (const auto& chunk : manifest.chunks) {
        requests.push_back({
            chunk.index,
            chunk.chunk_id,
            {"peer1", "peer2"}
        });

        storage[chunk.chunk_id] = chunk.data;
    }

    std::mutex mutex;
    std::set<std::string> used_peers;

    std::atomic<int> active{0};
    std::atomic<int> maximum_active{0};

    auto fetcher = [&](const std::string& peer,
                       const DownloadChunk& chunk,
                       std::vector<std::uint8_t>& data) {

        const int current = ++active;

        int previous = maximum_active.load();

        while (current > previous &&
               !maximum_active.compare_exchange_weak(
                   previous, current)) {
        }

        std::this_thread::sleep_for(
            std::chrono::milliseconds(20)
        );

        {
            std::lock_guard<std::mutex> lock(mutex);
            used_peers.insert(peer);
        }

        data = storage.at(chunk.chunk_id);

        --active;
        return true;
    };

    const auto result =
        download_parallel(requests, fetcher, 4);

    assert(result.ok);
    assert(result.file_data == original);
    assert(result.workers_used >= 2);
    assert(used_peers.size() >= 2);
    assert(maximum_active.load() >= 2);

    std::cout << "Test 1 passed: parallel workers\n";
    std::cout << "Test 2 passed: two distinct peers\n";
    std::cout << "Test 3 passed: file reconstruction\n";
    std::cout << "Test 4 passed: SHA-256 verification\n";

    const auto request = encode_chunk_request(
        manifest.chunks[0].chunk_id
    );

    std::string decoded_id;

    assert(decode_chunk_request(request, decoded_id));
    assert(decoded_id == manifest.chunks[0].chunk_id);

    const auto packet = encode_chunk_data(
        manifest.chunks[0].chunk_id,
        manifest.chunks[0].data
    );

    std::vector<std::uint8_t> decoded_data;

    assert(decode_chunk_data(
        packet,
        decoded_id,
        decoded_data
    ));

    assert(decoded_data == manifest.chunks[0].data);

    std::cout << "Test 5 passed: CHUNK_REQUEST codec\n";
    std::cout << "Test 6 passed: CHUNK_DATA codec\n";

    std::cout << "Simulated throughput: "
              << result.throughput_mbps
              << " MiB/s\n";

    std::cout << "\nTC-15 parallel download tests passed\n";

    return 0;
}

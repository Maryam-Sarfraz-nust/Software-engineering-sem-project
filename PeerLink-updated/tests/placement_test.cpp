#include "storage/placement.hpp"
#include <cassert>
#include <iostream>
#include <map>
#include <string>
#include <vector>

int main() {
    using namespace peerlink::storage;
    std::vector<std::string> chunks = {"c0", "c1", "c2", "c3", "c4", "c5"};
    std::vector<std::string> peers = {"p1", "p2", "p3", "p4"};

    auto r1 = plan_chunk_placement(chunks, peers);
    auto r2 = plan_chunk_placement(chunks, peers);
    assert(r1.ok && r2.ok);
    assert(r1.chunk_to_peers == r2.chunk_to_peers);

    std::map<std::string, std::size_t> counts;
    for (const auto& cid : chunks) {
        const auto& holders = r1.chunk_to_peers.at(cid);
        assert(holders.size() == 2);
        assert(holders[0] != holders[1]);
        counts[holders[0]]++;
        counts[holders[1]]++;
    }
    for (const auto& [pid, cnt] : counts) {
        assert(cnt < chunks.size());
    }

    auto bad = plan_chunk_placement(chunks, {"p1", "p2"});
    assert(!bad.ok);

    std::vector<std::uint8_t> raw = {1, 2, 3, 4};
    auto enc = encode_chunk_store("file1", 0, "c0", raw);
    std::string fid, cid;
    std::uint32_t idx = 99;
    std::vector<std::uint8_t> dec_raw;
    assert(decode_chunk_store(enc, fid, idx, cid, dec_raw));
    assert(fid == "file1" && idx == 0 && cid == "c0" && dec_raw == raw);

    auto ack = encode_chunk_stored("c0", 0);
    std::string ack_cid;
    std::uint8_t status = 255;
    assert(decode_chunk_stored(ack, ack_cid, status));
    assert(ack_cid == "c0" && status == 0);

    std::cout << "TC-12 placement tests passed\n";
    return 0;
}

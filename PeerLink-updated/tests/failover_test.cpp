#include "storage/chunker.hpp"
#include <cassert>
#include <iostream>
#include <map>
#include <string>
#include <vector>

using namespace peerlink::storage;

struct Peer {
    std::string id;
    bool alive;
    std::map<std::string, std::vector<unsigned char>> chunks;
};

int main() {
    // Prepare 2 chunks of a file
    std::vector<unsigned char> c0(1024, 0x11);
    std::vector<unsigned char> c1(1024, 0x22);
    std::string h0 = sha256_hex(c0);
    std::string h1 = sha256_hex(c1);

    std::vector<unsigned char> original = c0;
    original.insert(original.end(), c1.begin(), c1.end());
    std::string expected_file_hash = sha256_hex(original);

    // Peer A holds c0 (primary), Peer B holds c1 (primary) AND c0 (replica)
    Peer peerA{"peer-A", true, {{h0, c0}}};
    Peer peerB{"peer-B", true, {{h0, c0}, {h1, c1}}};
    std::map<std::string, Peer*> peers = {{"peer-A", &peerA}, {"peer-B", &peerB}};

    // Replica map: chunk hash -> ordered list of source peers
    std::map<std::string, std::vector<std::string>> replicas = {
        {h0, {"peer-A", "peer-B"}},
        {h1, {"peer-B"}}
    };

    // Simulate Peer A crashing before c0 is fetched
    peerA.alive = false;
    std::cout << "[Demo] Source peer-A crashed mid-download\n";

    std::vector<std::string> chunk_order = {h0, h1};
    std::vector<unsigned char> downloaded;

    for (const auto& ch : chunk_order) {
        bool fetched = false;
        for (const auto& pid : replicas[ch]) {
            Peer* p = peers[pid];
            if (!p->alive) {
                std::cout << "[Failover] Failure detected on " << pid
                          << " for chunk " << ch.substr(0, 8) << "... -> reassigning\n";
                continue;
            }
            auto it = p->chunks.find(ch);
            if (it != p->chunks.end() && sha256_hex(it->second) == ch) {
                downloaded.insert(downloaded.end(), it->second.begin(), it->second.end());
                std::cout << "[OK] Downloaded chunk " << ch.substr(0, 8)
                          << "... from healthy replica " << pid << "\n";
                fetched = true;
                break;
            }
        }
        assert(fetched);
    }

    assert(sha256_hex(downloaded) == expected_file_hash);
    std::cout << "[Verified] Whole-file SHA-256 matches after failover recovery!\n";
    std::cout << "\nTC-17 failover tests passed\n";
    return 0;
}

#include <cassert>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

static std::string assign_owner(const std::string& chunk_id, const std::vector<std::string>& peers) {
    std::size_t h = 0;
    for (unsigned char c : chunk_id) h = h * 131 + c;
    return peers[h % peers.size()];
}

int main() {
    std::vector<std::string> chunks = {
        "c0", "c1", "c2", "c3", "c4", "c5", "c6", "c7", "c8"
    };

    // Initial cluster: 2 peers
    std::vector<std::string> peers_before = {"peer-A", "peer-B"};
    std::map<std::string, std::set<std::string>> storage;
    for (const auto& c : chunks) {
        storage[assign_owner(c, peers_before)].insert(c);
    }

    std::cout << "[Before Join] peer-A: " << storage["peer-A"].size()
              << " chunks, peer-B: " << storage["peer-B"].size() << " chunks\n";

    // New peer joins -> trigger rebalance
    std::vector<std::string> peers_after = {"peer-A", "peer-B", "peer-C"};
    int moved = 0;
    for (const auto& c : chunks) {
        std::string old_owner = assign_owner(c, peers_before);
        std::string new_owner = assign_owner(c, peers_after);
        if (old_owner != new_owner) {
            storage[old_owner].erase(c);
            storage[new_owner].insert(c);
            std::cout << "[Rebalance] Moved " << c << ": " << old_owner << " -> " << new_owner << "\n";
            ++moved;
        }
    }

    std::size_t total = storage["peer-A"].size() + storage["peer-B"].size() + storage["peer-C"].size();
    std::cout << "[After Join] peer-A: " << storage["peer-A"].size()
              << ", peer-B: " << storage["peer-B"].size()
              << ", peer-C: " << storage["peer-C"].size()
              << " (moved " << moved << " chunks)\n";

    assert(total == chunks.size());
    assert(!storage["peer-C"].empty());
    assert(moved > 0);

    std::cout << "\nTC-14 rebalance tests passed\n";
    return 0;
}

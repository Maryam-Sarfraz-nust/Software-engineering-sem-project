# Running PeerLink (v1.0)

## Prerequisites
- WSL / Ubuntu with g++ (C++17), pthread, and python3
- Python 3 with python3-matplotlib (to regenerate E1-E5 graphs)

## 1. Python Reliability Tests (TC-06, TC-07)

    python -m unittest tests/test_reliable_transport.py -v

## 2. C++17 Storage & Transfer Tests (TC-11, TC-12, TC-13, TC-15)

    cd PeerLink-updated
    g++ -std=c++17 -Wall -Wextra -Wpedantic -Isrc tests/placement_test.cpp src/storage/placement.cpp src/protocol/header.cpp -o placement_test && ./placement_test
    g++ -std=c++17 -Wall -Wextra -Wpedantic -Isrc tests/chunker_test.cpp src/storage/chunker.cpp src/protocol/header.cpp -o chunker_test && ./chunker_test
    g++ -std=c++17 -Wall -Wextra -Wpedantic -Isrc tests/index_sync_test.cpp src/storage/index_sync.cpp src/protocol/header.cpp -o index_sync_test && ./index_sync_test
    g++ -std=c++17 -Wall -Wextra -Wpedantic -pthread -Isrc tests/download_test.cpp src/storage/download.cpp src/storage/chunker.cpp src/protocol/header.cpp -o download_test && ./download_test

## 3. Regenerate Experiments E1-E5 & Graphs

    python3 scripts/run_experiments.py

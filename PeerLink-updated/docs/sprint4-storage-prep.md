# PeerLink — Sprint 4 Storage & Test Prep

- **Owner:** Faryal Malik (PO / QA / Dev, Roll #578207, GitHub: `fari2com`)
- **Context:** Pre-staged skeleton ahead of Sprint 4 storage implementation

## Planned C++ Storage Modules
- `src/storage/chunker.cpp` — split payloads into fixed/content-defined chunks
- `src/storage/hash.cpp` — compute chunk digests and integrity verification hashes
- `src/storage/placement.cpp` — map chunks to peer IDs / replicas
- `src/storage/manifest.cpp` — track chunk ordering, metadata, and reconstruction state

## Test Harness Separation
- **Unit tests (fast, local):** `tests/header_test.cpp` (Windows UCRT64 `g++` verified) + future `tests/storage_test.cpp`
- **Integration / network tests (WSL2 / LAN):** `./PeerLink-updated/peer` multi-peer runs, `< 2 s` discovery, `< 3 s` crash removal, broadcast delivery/ordering, cross-peer `/history`, and 10% packet-loss simulation

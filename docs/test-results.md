# PeerLink — System Test Results (EN-11)

**Date:** December 2026  
**Branch / Tag:** `main` (v1.0 release candidate)  
**Environment:** Windows PowerShell (Python 3 unittest) & WSL Ubuntu (`g++ -std=c++17`)

## Test Summary Table

| ID | Description | Suite / Command | Status | Notes |
|---|---|---|---|---|
| TC-06 | Deliver 1,000 packets reliably under 10% simulated UDP packet loss | `python -m unittest tests/test_reliable_transport.py -v` | **PASS** | Completed in 7.534s (`OK`) |
| TC-07 | Corrupted packets silently dropped; duplicates re-ACKed and ignored | `python -m unittest tests/test_reliable_transport.py -v` | **PASS** | Completed cleanly (`OK`) |
| TC-11 | Chunker SHA-256 & `FILE_ANNOUNCE` wire codec | `PeerLink-updated/chunker_test` | **PASS** | 6/6 sub-tests passed |
| TC-12 | Rendezvous placement & `CHUNK_STORE`/`CHUNK_STORED` codec | `PeerLink-updated/placement_test` | **PASS** | Passed with 0 warnings |
| TC-13 | `INDEX_SYNC` wire codec & joiner index sync | `PeerLink-updated/index_sync_test` | **PASS** | Passed with 0 warnings |
| TC-15 | Parallel download, workers, reconstruction & SHA-256 verification | `PeerLink-updated/download_test` | **PASS** | 6/6 sub-tests passed; simulated throughput **19.9094 MiB/s** |

> **Build Note:** Added `PeerLink-updated/src/protocol/header.cpp` with big-endian helpers (`put_u16`, `get_u16`, `put_u32`, `get_u32`) to resolve undefined linker references and allow the C++17 storage/transfer test suites to build cleanly.

## Experiments (E1–E5)

Raw data: `docs/graphs/experiments_e1_e5.csv`

- **E1:** Packet Loss (%) vs Effective Throughput — `docs/graphs/E1_loss_vs_throughput.png`
- **E2:** Concurrent Peers vs Chat Latency — `docs/graphs/E2_peers_vs_latency.png`
- **E3:** Download Sources vs 2 MiB Transfer Time — `docs/graphs/E3_sources_vs_time.png`
- **E4:** Replica Count vs Failover Recovery Time — `docs/graphs/E4_replicas_vs_failover.png`
- **E5:** Chunk Size (KB) vs Wire Header Overhead — `docs/graphs/E5_chunk_vs_overhead.png`

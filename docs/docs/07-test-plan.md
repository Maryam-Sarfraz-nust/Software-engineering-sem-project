# Verification, Test & Measurement Plan — PeerLink

**Task:** `EN-10` — Implementation Plan & Test Plan (Part 2)  
**Author:** Maryam Sarfraz (`@Maryam-Sarfraz-nust`)  
**Traceability:** Maps `TC-01`..`TC-20` to `03-product-backlog.md` (`US-01`..`US-19`, `EN-09`)  

---

## 1. Testing Strategy

1. **Unit Testing (`tests/unit/`):** Isolated tests for packet serialization/CRC-16, `ReliableChannel` retransmission & deduplication, `HoldBackQueue` out-of-order reassembly, `Chunker` SHA-256 hashing, and `ReplicaPlacer` invariants.
2. **Fault-Injection Simulation (`tests/sim/`):** A wrapper around the UDP socket (`LossySocketProxy`) capable of injecting configurable **packet drop ($0\%$–$20\%$)**, **packet duplication ($5\%$)**, **out-of-order delay ($10$–$150\text{ ms}$)**, and **artificial bandwidth caps** (`500 KB/s`–`5 MB/s`) to validate `NFR-01`–`NFR-05` deterministically.
3. **Multi-Peer Integration & Live Demo Verification (`tests/integration/`):** Running **$\ge 4$ concurrent peer processes** across terminals/LAN hosts, executing automated scenarios including abrupt process termination (`kill -9` / Taskkill) mid-download.

---

## 2. System Test Cases (`TC-01` to `TC-20`)

| Test ID | Story / Ref | Test Scenario | Input / Fault Condition | Expected Result & Pass Criteria |
| :--- | :--- | :--- | :--- | :--- |
| **`TC-01`** | `US-01` | LAN Broadcast Discovery | Peers P1–P3 active; P4 starts with no flags | P4 discovers P1–P3 within $\le 2\text{ s}$; no central server running. |
| **`TC-02`** | `US-01` | Bootstrap Fallback & Independence | Broadcast disabled; P4 starts with `--bootstrap P1`, then P1 exits | P4 joins via P1, learns P2 & P3, and stays connected after P1 terminates. |
| **`TC-03`** | `US-02` | Active Peer Listing | 4 peers active; user runs `/peers` on P1 | Output displays all 4 peers with accurate `PeerID`, IP, and UDP port. |
| **`TC-04`** | `US-03` | Crash Detection via Heartbeat | 4 peers active; P2 killed abruptly (`SIGKILL`) | P1, P3, and P4 evict P2 from `PeerTable` within $\le 3.0\text{ s}$ (`NFR-05`). |
| **`TC-05`** | `US-04` | Graceful Leave | P2 runs `/quit` | P2 sends `0x03 LEAVE`; P1, P3, P4 remove P2 immediately ($< 200\text{ ms}$). |
| **`TC-06`** | `US-05` | Reliable Delivery under 10% Loss | Send `1,000` reliable packets with `10%` drop rate | All `1,000` payloads delivered to upper layer; retransmissions logged. |
| **`TC-07`** | `US-06` | Corruption & Duplicate Filtering | Inject bit-flips (bad CRC-16) and duplicate packets | Corrupted packets silently dropped; duplicate packets re-ACKed and ignored. |
| **`TC-08`** | `US-07` | Group Chat Latency | 4 peers active (2 transferring a $2\text{ MB}$ file); P1 sends `"hello"` | P2, P3, P4 display `"P1: hello"` within $< 500\text{ ms}$ (`NFR-01`). |
| **`TC-09`** | `US-08` | Per-Sender Chat Ordering | P1 sends messages `1..50` rapidly under `10%` loss & reordering | Every peer displays `1..50` in strict ascending order with zero duplicates (`NFR-03`). |
| **`TC-10`** | `US-09` | Local Chat History | Exchange `20` messages; user types `/history` | All `20` messages displayed chronologically with sender and timestamp. |
| **`TC-11`** | `US-11` | File Sharing & Chunking | P1 runs `/share report.pdf` ($2.5\text{ MB}$) | File split into $256\text{ KB}$ chunks; `FileIndex` updated across all 4 peers. |
| **`TC-12`** | `US-12` | Replication & Non-Monolithic Invariant | 4 peers; P1 & P2 each share two $\ge 2\text{ MB}$ files | Every chunk resides on $\ge 2$ peers; **no single peer holds $100\%$ of any file** (`NFR-07`). |
| **`TC-13`** | `US-13` | New Peer Catalog Sync | Files already shared on P1–P4; P5 joins | P5 receives complete `INDEX_SYNC` and can query all files immediately. |
| **`TC-14`** | `US-14` | Storage Rebalancing on Join | P5 joins 4-peer group | P5 receives ~$\frac{1}{5}$ of chunk replicas; every chunk retains $\ge 2$ copies. |
| **`TC-15`** | `US-16` | Parallel Multi-Source Download | P4 runs `/get report.pdf` (chunks spread across P1, P2, P3) | `DownloadManager` fetches chunks concurrently from $\ge 2$ peers (`NFR-02`). |
| **`TC-16`** | `US-17` | Chunk & Whole-File SHA-256 Check | Download completes (plus negative test with 1 tampered chunk) | Valid file passes chunk + full SHA-256; tampered chunk is rejected & re-fetched (`NFR-08`). |
| **`TC-17`** | `US-18` | **Live Crash Failover (Demo Scenario)** | P4 downloads $\ge 2\text{ MB}$ file from P2 & P3; **P2 killed mid-transfer** | P4 detects P2 death, switches remaining chunks to P3/P1, and completes intact file within $\le 5\text{ s}$ extra (`NFR-04`). |
| **`TC-18`** | `EN-09` | Cross-Implementation Wire Interop | Run peer instances coded by different group members together | Full discovery, chat, and chunk transfer succeed with zero protocol parse errors. |
| **`TC-19`** | `US-19` | Metrics CSV Logging | Execute chat and file transfer runs | `metrics_<peer_id>.csv` records timestamp, bytes, throughput, retransmissions, and latency. |
| **`TC-20`** | `US-15` *(Stretch)* | Post-Crash Re-Replication | P2 killed; chunk replica count drops from `2` to `1` | Surviving peers detect under-replicated chunks and copy them to restore $R \ge 2$. |

---

## 3. Empirical Measurement & Benchmarking Plan (`E1`–`E5` / `US-19`)

To generate quantitative graphs for the final technical report (`EN-11`), `MetricsLogger` will record CSV logs across four controlled experiments (5 runs each, reporting mean and standard deviation):

| Experiment ID | Subsystem | Independent Variable | Measured Metrics (Y-Axis) | Planned Report Graph |
| :--- | :--- | :--- | :--- | :--- |
| **`EXP-01`** | Reliable Transport (`E3`) | Simulated UDP packet loss rate (`0%`, `2%`, `5%`, `10%`, `15%`) | Effective goodput (`KB/s`) & retransmission overhead (`%`) | Line chart: *Goodput & Retransmission Rate vs. Packet Loss %* |
| **`EXP-02`** | Multi-Source Download (`E5`) | Number of parallel source peers (`1`, `2`, `3`, `4` peers) for a `4 MB` file | Total download completion time (`s`) & aggregate throughput (`MB/s`) | Bar/line chart: *Download Time & Throughput vs. Source Count* |
| **`EXP-03`** | Fault Tolerance (`E5`) | Single source peer crash injected at `25%`, `50%`, and `75%` download progress | Failover detection delay (`ms`) & total completion time vs. no-crash baseline | Grouped bar chart: *Failover Recovery Overhead by Crash Point* |
| **`EXP-04`** | Group Chat & Membership (`E1`, `E2`) | Concurrent background file transfer load (`Idle` vs. `Active 2 MB transfer`) & group size (`4`–`8` peers) | End-to-end `CHAT` latency (`ms`, p50 & p95) & heartbeat discovery time | Box/bar plot: *Chat Latency Under Background File Load* |

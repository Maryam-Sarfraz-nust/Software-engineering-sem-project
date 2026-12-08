# Implementation Plan — PeerLink

**Task:** `EN-10` — Implementation Plan & Test Plan (Part 1)  
**Author:** Maryam Sarfraz (`@Maryam-Sarfraz-nust`)  
**Target Sprints:** Sprint 3 (`US-01`–`US-09`, 32 SP) & Sprint 4 (`US-11`–`US-19`, 46 SP)  

---

## 1. Technology Stack & Environment

* **Language:** Python 3.11+ (standard library `socket`, `struct`, `threading`, `hashlib`, `time`, `csv`) or C++17 (POSIX/Winsock2 UDP sockets) — chosen for cross-platform compatibility on **Windows and Linux** without external heavy dependencies.
* **Serialization:** Binary packing via network byte order (`!BBBIIIHHI` in `struct`) strictly adhering to `docs/05-protocol-specification.md`.
* **Concurrency Model:**
  * **Receiver Thread:** Single non-blocking/select UDP receive loop dispatching incoming datagrams by `MsgType` after `CRC-16` validation.
  * **Timer & Heartbeat Thread:** Periodic `250 ms` tick checking `RTO` retransmission queues and `1000 ms` `HEARTBEAT` emission / `3000 ms` dead-peer eviction.
  * **Download Worker Pool:** Bounded thread pool (`4` concurrent workers) pulling chunks from distinct replica holders in parallel.
  * **CLI / UI Main Thread:** Reads user commands (`/peers`, `/share <file>`, `/get <file>`, `/history`, `/quit`, or chat text).

---

## 2. Incremental Build Order (Dependency-Driven)

Modules are built and integrated bottom-up across Sprints 3 and 4 so every layer is unit-tested before higher layers depend on it:

| Build Phase | Sprint | Modules & Files (`src/`) | Stories Covered | Exit Milestone |
| :--- | :--- | :--- | :--- | :--- |
| **Phase 1: Framing & Reliable UDP** | Sprint 3 (Week 1) | `src/protocol.py` (header pack/unpack, CRC-16), `src/reliable_channel.py` (`ReliableChannel`, RTO timers, deduplication cache) | `US-05`, `US-06` | 1,000 packets sent under 10% simulated drop arrive once in order. |
| **Phase 2: Discovery & Membership** | Sprint 3 (Week 1) | `src/membership.py` (`PeerTable`, `MembershipManager`, `HeartbeatMonitor`, LAN broadcast + `--bootstrap`) | `US-01`, `US-02`, `US-03`, `US-04` | 4 peers discover each other within 2 s; crash detected within 3 s. |
| **Phase 3: Ordered Group Chat** | Sprint 3 (Week 2) | `src/chat.py` (`ChatService`, `HoldBackQueue`, `ChatHistory`) | `US-07`, `US-08`, `US-09` | Concurrent chat across 4 peers shows per-sender FIFO order and `/history`. |
| **Phase 4: Chunking & Distributed Storage** | Sprint 4 (Week 1) | `src/storage.py` (`Chunker`, `ReplicaPlacer`, `FileIndex`, SHA-256 verification) | `US-11`, `US-12`, `US-13`, `US-14` | $\ge 2\text{ MB}$ files split into $256\text{ KB}$ chunks on $\ge 2$ peers; no peer holds 100%; new peer rebalances. |
| **Phase 5: Multi-Source Download & Failover** | Sprint 4 (Week 2) | `src/downloader.py` (`DownloadManager`), `src/metrics.py` (`MetricsLogger`), `src/main.py` (CLI) | `US-16`, `US-17`, `US-18`, `US-19`, `EN-11`, `EN-12` | Parallel download survives live `SIGKILL` of a source peer; CSV metrics plotted. |

---

## 3. Coding Standards & Repository Hygiene

1. **Protocol Compliance:** No magic numbers in socket code; all message opcodes, header offsets, and timeout constants must be imported from `src/protocol.py`.
2. **Thread Safety:** Shared state (`PeerTable`, `FileIndex`, `HoldBackQueue`, retransmission map) must be guarded by fine-grained `threading.RLock` locks with consistent lock acquisition order (`PeerTable` $\rightarrow$ `FileIndex` $\rightarrow$ `ReliableChannel`) to prevent deadlocks.
3. **Warning-Free Builds:** Code must run cleanly with zero compiler/linter warnings (`ruff`/`flake8` for Python or `-Wall -Wextra` for C++) on both Windows and Linux.
4. **Git Branching & PR Rules:**
   * Feature branches: `feat/<story-id>-<short-name>` (e.g., `feat/us-05-reliable-udp`)
   * Bug-fix branches: `fix/<issue-short-name>`
   * Commit message format: `#<ClickUp-ID> <US-xx/EN-xx>: <concise summary>`
   * Every PR requires passing unit tests and review/merge by the Scrum Master before entering `main`.

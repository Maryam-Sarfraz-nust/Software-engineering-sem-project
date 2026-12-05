# Software Requirements Specification (SRS) — PeerLink

**Project:** PeerLink — Decentralized UDP-Based P2P Group Communication & File-Sharing System  
**Task Reference:** `EN-04` (`#z8rzdgcxec`) — Requirements: FR, NFR, Constraints, Trade-offs  
**Courses:** Computer Networks (EC-330) & Software Engineering (EC-360)  
**Repository:** `Maryam-Sarfraz-nust/Software-engineering-sem-project`  
**Document Version:** v0.1 (Sprint 1)

---

## 1. System Scope & Problem Context

**PeerLink** eliminates central servers and central storage by enabling a group of at least **4 peers** to communicate and share files directly over **UDP**. Because UDP provides best-effort, connectionless datagram delivery without ordering, retransmission, or flow guarantees, PeerLink engineers application-layer reliability, causal/per-sender message ordering, distributed chunk storage, and fault-tolerant multi-source transfers.

---

## 2. Functional Requirements (FR)

### 2.1 Peer Discovery & Membership (`FR-01` to `FR-04`)
* **`FR-01` Serverless Discovery:** A peer shall discover active group members without relying on a central directory server, using LAN UDP broadcast/multicast or an optional bootstrap peer that is not required after initial join.
* **`FR-02` Active Membership Table:** Every peer shall maintain an up-to-date local membership table recording each active peer's unique Peer ID, IP address, UDP port, and liveness timestamp.
* **`FR-03` Join & Graceful Leave Announcements:** When a peer joins (`JOIN`) or leaves gracefully (`LEAVE`), all active peers shall update their membership tables and synchronize metadata accordingly.
* **`FR-04` Failure / Crash Detection:** Every peer shall emit periodic `HEARTBEAT` messages and mark a peer as crashed/offline if no packets or heartbeats are received within a bounded timeout window ($T_{\text{dead}}$).

### 2.2 Ordered Group Chat (`FR-05` to `FR-07`)
* **`FR-05` Group Broadcast Messaging:** Any active peer shall be able to send real-time text messages (`CHAT`) to all other active peers in the group.
* **`FR-06` Per-Sender FIFO Ordering:** Messages originating from the same sender shall be delivered to the application layer of every receiving peer strictly in the order they were sent, even if UDP packets arrive out of order.
* **`FR-07` Duplicate Suppression:** Receiving peers shall detect and discard duplicate `CHAT` packets caused by sender retransmissions so no message is displayed more than once.

### 2.3 Reliable Data Transfer over UDP (`FR-08` to `FR-10`)
* **`FR-08` Packet Framing & Sequence Numbering:** Every protocol packet shall carry a standardized header containing a protocol version, message type, sender ID, sequence/chunk identifier, and payload length in network byte order (big-endian).
* **`FR-09` Acknowledgments & Retransmission:** Reliable control, chat, and file-transfer messages shall require explicit `ACK` responses; unacknowledged packets shall be retransmitted upon timeout (`RTO`) up to a configurable retry limit.
* **`FR-10` Multiplexed Logical Flows:** A peer shall concurrently handle control traffic (`HEARTBEAT`, `JOIN`, `LEAVE`), real-time `CHAT` messages, and multiple `CHUNK_REQUEST`/`CHUNK_DATA` streams over UDP without blocking user interaction.

### 2.4 Distributed File Storage & Join Rebalancing (`FR-11` to `FR-14`)
* **`FR-11` Initial File Sharing & Fixed-Size Chunking:** Each participant shall contribute at least **2 shared files** ($\ge 2\text{ MB}$ each). Each file shall be partitioned into fixed-size chunks (e.g., $64\text{ KB}$ or $256\text{ KB}$) identified by `(File_ID, Chunk_Index)`.
* **`FR-12` Non-Monolithic Distribution:** Chunks of any shared file shall be distributed across distinct peers such that **no single peer stores all chunks of a complete file**.
* **`FR-13` Minimum $2\times$ Chunk Replication:** Every chunk of every shared file shall be stored on **at least 2 distinct peers** so that a single peer departure or crash causes zero data loss.
* **`FR-14` Dynamic Catalog Sync & Storage Takeover on Join:** When a new peer joins, existing peers shall transmit the shared file catalog and chunk-location map, and the new peer shall accept and store its assigned share of replicated chunks.

### 2.5 Multi-Source Download & Fault Tolerance (`FR-15` to `FR-18`)
* **`FR-15` Parallel Multi-Source Fetching:** Any peer shall download a shared file by concurrently requesting and receiving distinct chunks from **at least 2 replica-holding peers** in parallel.
* **`FR-16` File & Chunk Integrity Verification:** Each chunk and reassembled file shall be verified against cryptographic or checksum digests (e.g., SHA-256 / CRC32) before committing to disk.
* **`FR-17` Live Failover During Download:** If an active source peer leaves or crashes mid-download, the downloading peer shall detect the timeout/membership change, reassign outstanding chunks to surviving replica holders, and complete the download without restarting from zero.
* **`FR-18` Optional Enhancements (Stretch Goals):** Support proactive re-replication when replica count drops below 2 after a crash, one-to-one private messaging, and authenticated encryption of chat/file payloads.

---

## 3. Non-Functional Requirements (NFR) & Acceptance Criteria

| ID | Quality Attribute | Measurable Target / Metric | Verification Method (Given–When–Then) |
| :--- | :--- | :--- | :--- |
| **`NFR-01`** | **Reliability & Delivery Guarantee** | $100\%$ ordered, duplicate-free delivery of `CHAT` and `CHUNK_DATA` under up to **$10\%$ simulated UDP packet loss/reordering**. | **Given** 4 peers with $10\%$ artificial packet drop/reorder, **When** 100 chat messages and a $2\text{ MB}$ file are sent, **Then** all messages arrive in per-sender order with zero duplicates and the file hash matches $100\%$. |
| **`NFR-02`** | **Fault Tolerance & Recovery Time** | Crash detection within **$\le 3\text{ seconds}$** ($3 \times 1\text{ s}$ heartbeat interval); download failover completes with **$0\%$ data loss**. | **Given** a 4-peer swarm where Peer A downloads a $\ge 2\text{ MB}$ file from Peers B and C, **When** Peer B is terminated mid-transfer, **Then** Peer A switches to Peer D/C within $3\text{ s}$ and completes the intact file. |
| **`NFR-03`** | **Chat Responsiveness (Latency)** | End-to-end group chat delivery latency **$< 150\text{ ms}$** on a LAN, even during active concurrent file downloads. | **Given** two peers transferring a $\ge 2\text{ MB}$ file at full rate, **When** a third peer sends a `CHAT` message, **Then** all peers display the message in $< 150\text{ ms}$. |
| **`NFR-04`** | **Multi-Source Transfer Efficiency** | Parallel download from $\ge 2$ peers achieves measurably higher throughput than single-peer sequential download under rate-limited links. | **Given** a $4\text{ MB}$ file replicated across 3 peers, **When** downloaded concurrently from 2+ peers, **Then** completion time is lower than single-source retrieval. |
| **`NFR-05`** | **Concurrency & Thread Safety** | Zero deadlocks, race conditions, or socket crashes under simultaneous chat, heartbeats, and multi-chunk I/O across $\ge 4$ peers. | **Given** 4+ active nodes running simultaneous chat and transfers for 10 minutes, **Then** no unhandled exceptions or corrupted state tables occur. |
| **`NFR-06`** | **Protocol Interoperability** | Strict byte-level compliance with `docs/01-protocol-spec.md` (network byte order, fixed header offsets, version field). | **Given** peer instances built independently by different team members, **When** connected on the same LAN, **Then** discovery, chat, and chunk transfers interoperate seamlessly. |

---

## 4. System & Design Constraints

1. **Zero Central Infrastructure (`CON-01`):** No central server, tracker, database, or shared filesystem is permitted; all state must be decentralized across peers.
2. **Transport Layer Restriction (`CON-02`):** All network communication must use **UDP sockets** directly. TCP may not be used for control, chat, or file transfer.
3. **Congestion Control Exclusion (`CON-03`):** Per project specification, TCP-style congestion control (cwnd/slow-start) is out of scope, though reliability (`ACK`, timeouts, sequence numbers) is mandatory.
4. **Minimum Scale & Workload (`CON-04`):** Live demonstration and testing must support **at least 4 concurrent peers**, with each peer contributing **at least 2 shared files of size $\ge 2\text{ MB}$**.
5. **Storage Distribution Rule (`CON-05`):** No single peer is allowed to hold $100\%$ of a shared file's chunks, and every chunk must exist on **at least 2 peers**.
6. **Specification-First Development (`CON-06`):** The custom application-layer wire protocol (message types, header fields/sizes, byte order, version, sequence flows) must be formally documented before implementation.

---

## 5. Engineering Trade-Off Analysis (CEP Attributes `WP2` & `WP3`)

| Trade-Off Dimension | Competing Concerns | Design Decision in PeerLink | Rationale & Impact |
| :--- | :--- | :--- | :--- |
| **1. Transfer Speed vs. Reliability** | Smaller stop-and-wait windows guarantee simplicity but stall on high-latency/lossy links; large sliding windows boost speed but complicate buffer/retransmission state. | **Selective/Windowed `ACK`s with Tuned `RTO`:** Use per-chunk/packet sequence numbers, selective acknowledgments, and a bounded sliding window without congestion control. | Maximizes LAN file throughput while recovering individual lost UDP datagrams without retransmitting entire chunks. |
| **2. Replication Factor ($R$) vs. Storage & Bandwidth** | Higher replication ($R \ge 3$) improves fault survival against simultaneous crashes, but increases storage footprint ($R \times \text{file size}$) and join-sync bandwidth. | **Baseline $R = 2$ (with optional re-replication):** Store each chunk on 2 distinct peers initially (satisfying single-node crash tolerance) and trigger background re-replication only when a peer dies. | Halves network/disk overhead during normal operation compared to $R=3$ while preserving availability under single-peer failures. |
| **3. Low-Latency Chat vs. High File Throughput** | Unthrottled `CHUNK_DATA` bursts can saturate UDP receive buffers, causing `CHAT` and `HEARTBEAT` packets to drop or queue behind large transfers. | **Application-Level Priority Scheduling:** Separate incoming/outgoing queues so `HEARTBEAT`, `ACK`, and `CHAT` frames are dispatched ahead of `CHUNK_DATA` packets. | Keeps interactive chat latency below $150\text{ ms}$ and prevents false crash detections during heavy file downloads. |
| **4. Fixed Chunk Size Granularity** | Tiny chunks ($4\text{ KB}$) increase metadata map size and per-chunk request overhead; huge chunks ($1\text{ MB}$) reduce multi-source parallelism and waste work on mid-chunk peer failure. | **Moderate Fixed Chunk Size ($64\text{ KB}$–$256\text{ KB}$):** Splits a $2\text{ MB}$ file into $8$–$32$ chunks. | Balances low metadata overhead with fine-grained parallel fetching across multiple peers and fast failover recovery. |

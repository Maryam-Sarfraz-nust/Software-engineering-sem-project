# PeerLink — Decentralized UDP-Based P2P Group Communication & File-Sharing System

**Course:** Computer Networks & Software Engineering (EC-360)  
**Repository:** `Maryam-Sarfraz-nust/Software-engineering-sem-project`

---

## 1. Project Overview

**PeerLink** is a decentralized, multi-party peer-to-peer (P2P) group communication and distributed file-sharing application built directly on top of **UDP** with **no central server or central storage**.

Because UDP is connectionless and unreliable, PeerLink implements an application-layer reliability, ordering, and fault-tolerance protocol to support at least **4 concurrent peers** communicating and sharing files in real time.

### Core Capabilities
* **Serverless Peer Discovery & Membership:** Peers discover each other via LAN broadcast/multicast or an optional initial bootstrap peer (not required post-join), maintain an active peer table, and detect joins, graceful leaves, and crashes via heartbeats.
* **Ordered & Duplicate-Free Group Chat:** Real-time group messaging where messages from each sender are delivered in order without duplicates despite packet loss or reordering.
* **Reliable Data Transfer over UDP:** Custom sequence numbers, acknowledgments (`ACK`), timeouts, and retransmissions providing TCP-like reliability (excluding congestion control).
* **Distributed Chunked File Storage:** Each participant shares at least two files ($\ge 2\text{ MB}$ each). Files are split into fixed-size chunks distributed across peers so no single peer stores a complete file, with every chunk replicated across **at least two peers**.
* **Dynamic Join & Chunk Rebalancing:** Newly joining peers receive the active file/chunk metadata catalog and take over their share of chunk storage.
* **Parallel Multi-Source Download & Fault Tolerance:** Peers download chunks from at least two peers in parallel, verify file integrity, and seamlessly fail over to another replica if a source peer leaves or crashes mid-transfer.

---

## 2. Team Members & Scrum Roles

| Member | GitHub / ClickUp Handle | Scrum Role | Primary Focus |
| :--- | :--- | :--- | :--- |
| **Maryam Sarfraz** | `@Maryam-Sarfraz-nust` | Scrum Master & Developer | Sprint coordination, PR reviews/releases, Project Plan (`EN-02`), Requirements (`EN-04`), core protocol & networking |
| **Mariam Mukhtiar** | `@Mariam Mukhtiar` | Product Owner / Developer | Backlog setup (`EN-01`), prioritization, protocol & distributed storage modules |
| **Faryal Malik** | `@Faryal Malik` | Developer / QA | Group chat ordering, fault-tolerance testing, benchmarking & documentation |

---

## 3. Repository Structure

```text
Software-engineering-sem-project/
├── clickup/
│   └── backlog.csv               # Product & sprint backlog imported into ClickUp
├── docs/
│   ├── 00-project-plan.md        # SDLC methodology, Scrum workflow, Sprint schedule, DoR & DoD
│   ├── 01-protocol-spec.md       # Custom UDP application-layer wire protocol specification
│   ├── 02-requirements.md        # Functional & Non-Functional Requirements, Constraints, Trade-offs
│   └── 03-architecture-design.md # High-Level (HLD) & Low-Level (LLD) design diagrams
├── src/                          # PeerLink source code (networking, protocol, storage, CLI/UI)
├── tests/                        # Unit & integration tests (packet loss, churn, multi-peer tests)
└── README.md                     # Project overview, setup, and usage guide

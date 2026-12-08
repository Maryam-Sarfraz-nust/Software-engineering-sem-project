# 4. Software Architecture and Design (Sprint 2)

This Software Architecture Document (SAD) follows the UP template and the **4+1 View Model** from Week 9. Every diagram is written as **Mermaid** code (Week 6 "Diagrams-as-Code"), so GitHub draws it and Git tracks every change.

## 4.1 Architectural goals and constraints

- **Goals:**
  - no single point of failure (FR-01, FR-14)
  - reliability over an unreliable network (FR-06, NFR-03)
  - fast multi-source transfer without starving chat (NFR-01, NFR-02)
  - independent work by 3 members (NFR-10)
- **Constraints:**
  - UDP only
  - no server and no central storage
  - C++17 on Windows and Linux
  - a demo with ≥ 4 peers

## 4.2 Fundamental architectural questions (Week 9)

| Question | Our answer |
|---|---|
| How is the system distributed across machines? | Every peer runs the same program; there is no special node. Data (chunks) is spread across peers, and metadata (the file index) is copied to every peer. |
| Which architectural styles and patterns? | **Peer-to-peer** at system level; **layered architecture** inside each peer; **event-driven dispatcher** (publish–subscribe by message type) between layers |
| How are components decomposed? | Five subsystems (Transport, Membership, Chat, Storage, Transfer) plus the CLI and Metrics; see the package and component diagrams |
| How is the architecture documented? | This SAD: 4+1 views, UML in Mermaid, ADRs (below) |
| Which style best delivers the NFRs? | P2P with replication → availability; layering → maintainability; a priority queue → chat latency (see 4.4) |

## 4.3 Architecture Decision Records (ADRs)

| ADR | Decision | Alternatives rejected | Consequences |
|---|---|---|---|
| **ADR-001** | **Fully decentralised P2P**: every peer is both client and server | Client–server (single point of failure, bottleneck); BitTorrent-style central tracker (still a central point) | (+) no single point of failure · (−) every peer must keep membership and the index consistent |
| **ADR-002** | **Layered peer** with a message **dispatcher**: UDP socket → ReliableChannel → Dispatcher → services → CLI | One monolithic loop handling every packet | (+) each member owns one layer; layers testable alone · (−) more interfaces to define |
| **ADR-003** | **Selective Repeat ARQ** per peer pair: 32-bit sequence numbers, window = 32, per-packet ACK, adaptive timeout (initial RTO 200 ms, Jacobson/Karels estimate), max 8 retries. **No congestion control** (allowed by the statement). | Stop-and-wait (too slow); Go-Back-N (resends too much under loss) | (+) reliable and pipelined (WP2: speed vs reliability) · (−) needs receive buffers per peer |
| **ADR-004** | **Discovery by UDP broadcast** (port 47000), with `--bootstrap <ip>` as a fallback; **heartbeat every 1 s, crash after 3 missed** | Multicast only (often blocked); a fixed bootstrap server (central dependency) | (+) zero configuration on the LAN · (−) limited to one broadcast domain (accepted: LAN scope) |
| **ADR-005** | **Per-sender FIFO ordering**: each chat message carries the sender's message number; receivers hold out-of-order messages in a **hold-back queue** and drop duplicates by (sender, msgNo) | Total ordering through a sequencer (needs a coordinator: violates ADR-001) | (+) meets FR-05 exactly · (−) messages from *different* senders may appear in different orders on different peers (not required) |
| **ADR-006** | **Fixed 256 KB chunks**; **replication factor 2**; holders chosen by **rendezvous (highest-random-weight) hashing** over active peers, with the rule "no peer holds every chunk of a file" | Random placement (unbalanced); DHT ring (too complex for 26 days) | (+) deterministic, balanced, easy to recompute when peers join (US-14) · (−) storage = 2× file size (WP2 trade-off) |
| **ADR-007** | **Fully replicated file index** (files, chunk hashes, holders) on every peer, sent to joiners with INDEX_SYNC | DHT lookup | (+) any peer can plan a download alone · (−) index updates must reach all peers (reliable broadcast reused from chat) |
| **ADR-008** | **Multi-source scheduler**: chunks spread across distinct holders, ≤ 4 outstanding requests per source; a failed source (heartbeat loss, or 2 request timeouts of 2 s) → its chunks are **reassigned to the other replica** | Single-source download with a retry later | (+) speed and fault tolerance (FR-12, FR-14) · (−) scheduler complexity: the vital 20% |
| **ADR-009** | **Logical streams + priority send queue**: stream 0 = control, 1 = chat, ≥ 2 = file transfers; control and chat are always sent before chunk data | One FIFO send queue | (+) low chat latency during big transfers (WP2: chat vs throughput) |

## 4.4 NFRs → architecture strategies, and the vital 20% (Pareto)

| NFR | Strategy (Week 9) | Where |
|---|---|---|
| Availability (NFR-04, NFR-05) | Redundancy (2 replicas), fault detection (heartbeats), failover | ADR-004, 006, 008 |
| Reliability (NFR-03) | Error detection (CRC-32), retransmission, duplicate suppression, ordering | ADR-003, 005 |
| Performance (NFR-01, NFR-02) | Parallel execution (multi-source), pipelining (window), priority for chat | ADR-003, 008, 009 |
| Maintainability (NFR-10) | Layered, self-contained modules communicating through interfaces; no shared data structures between subsystems | ADR-002 |
| Security (FR-20, optional) | Isolation of the transport layer, so encryption can be added there later | Future (perfective maintenance) |

**Vital 20%:** following the 80/20 rule, most of the risk sits in two components:

1. **ReliableChannel** (Selective Repeat ARQ): every feature depends on it.
2. **DownloadManager** (scheduling and failover): the demo is judged on it.

These two get the most design detail below (state machine and sequence diagrams), the most tests, and pair review.

---

## 4.5 The 4+1 views at a glance

```mermaid
flowchart TB
    UC["Use-Case View (+1)<br/>Use case diagram, scenarios"]
    LV["Logical View<br/>Package, class, object diagrams"]
    PV["Process View<br/>Sequence, activity, state diagrams, threads"]
    IV["Implementation View<br/>Component diagram, source layout"]
    DV["Deployment View<br/>Deployment diagram (4+ lab PCs)"]
    UC --- LV
    UC --- PV
    UC --- IV
    UC --- DV
    LV --- IV
    PV --- DV
```

## 4.6 Use-Case View

```mermaid
flowchart LR
    User([User])
    Timer([Heartbeat Timer])
    Peer([Remote Peer])
    subgraph PeerLink["PeerLink system"]
        UC1([Join group])
        UC2([Leave group])
        UC3([View peers])
        UC4([Send group message])
        UC5([View chat history])
        UC6([Share file])
        UC7([Download file])
        UC8([Send private message])
        UC9([Detect peer failure])
        UC10([Store chunk for others])
        I1([Discover peers])
        I2([Receive file index])
        I3([Reliable send])
        I4([Split into chunks])
        I5([Place replicas])
        I6([Verify integrity])
        X1([Switch replica])
    end
    User --- UC1
    User --- UC2
    User --- UC3
    User --- UC4
    User --- UC5
    User --- UC6
    User --- UC7
    User --- UC8
    Timer --- UC9
    Peer --- UC10
    UC1 -. include .-> I1
    UC1 -. include .-> I2
    UC4 -. include .-> I3
    UC6 -. include .-> I4
    UC6 -. include .-> I5
    UC7 -. include .-> I6
    X1 -. extend .-> UC7
    UC8 -. extend .-> UC4
```

*`Switch replica` **extends** `Download file`: it runs only when a source fails. The time actor `Heartbeat Timer` triggers failure detection.*

---

## 4.7 Logical View

### 4.7.1 Package diagram (layers)

```mermaid
flowchart TB
    subgraph UI["«package» Presentation"]
        CLI[CommandLineInterface]
    end
    subgraph APP["«package» Application Services"]
        CHAT[ChatService]
        STORE[StorageService]
        XFER[TransferService]
    end
    subgraph MEM["«package» Membership"]
        MM[MembershipManager]
        HB[HeartbeatMonitor]
    end
    subgraph NET["«package» Transport"]
        DISP[MessageDispatcher]
        RC[ReliableChannel]
        UDP[UdpSocket]
    end
    subgraph COMMON["«package» Common"]
        PROTO[Protocol: Header, MessageType, Codec]
        MET[MetricsLogger]
    end
    CLI --> CHAT
    CLI --> STORE
    CLI --> XFER
    CLI --> MM
    CHAT --> DISP
    STORE --> DISP
    XFER --> DISP
    XFER --> STORE
    MM --> DISP
    HB --> MM
    DISP --> RC
    RC --> UDP
    NET --> PROTO
    APP --> MET
    NET --> MET
```

### 4.7.2 Class diagram

```mermaid
classDiagram
    direction TB
    class Peer {
        -PeerId id
        -MembershipManager membership
        -ChatService chat
        -StorageService storage
        -TransferService transfer
        +start(port, bootstrap)
        +stop()
    }
    class UdpSocket {
        +bind(port)
        +sendTo(addr, bytes)
        +receive() Datagram
        +broadcast(port, bytes)
    }
    class Header {
        +uint8 version
        +uint8 type
        +uint16 flags
        +uint32 senderId
        +uint16 streamId
        +uint32 seq
        +uint32 ack
        +uint16 payloadLen
        +uint32 crc32
    }
    class Codec {
        +encode(Header, payload)$ bytes
        +decode(bytes)$ Message
    }
    class ReliableChannel {
        -map~PeerId, SendWindow~ send
        -map~PeerId, RecvWindow~ recv
        -PriorityQueue outQueue
        +sendReliable(peer, stream, type, payload)
        +onDatagram(Datagram)
        -onTimeout(peer, seq)
    }
    class SendWindow {
        -uint32 base
        -uint32 nextSeq
        -int size = 32
        -Duration rto
        +canSend() bool
        +markAcked(seq)
    }
    class RecvWindow {
        -uint32 expected
        -set~uint32~ received
        +accept(seq) bool
    }
    class MessageDispatcher {
        -map~MessageType, Handler~ handlers
        +subscribe(type, handler)
        +dispatch(Message)
    }
    class MembershipManager {
        -PeerTable table
        +join()
        +leave()
        +activePeers() list~PeerInfo~
        +onPeerDown(callback)
    }
    class PeerInfo {
        +PeerId id
        +string ip
        +uint16 port
        +time lastSeen
        +PeerState state
    }
    class HeartbeatMonitor {
        -Duration interval = 1s
        -int missLimit = 3
        +tick()
    }
    class ChatService {
        -uint32 myMsgNo
        -map~PeerId, HoldBackQueue~ holdBack
        -ChatHistory history
        +sendGroup(text)
        +onChat(Message)
    }
    class HoldBackQueue {
        -uint32 nextExpected
        -map~uint32, ChatMessage~ pending
        +offer(msg) list~ChatMessage~
    }
    class StorageService {
        -FileIndex index
        -ChunkStore store
        +share(path) FileId
        +placeReplicas(FileMeta)
        +rebalance(newPeer)
    }
    class FileIndex {
        -map~FileId, FileMeta~ files
        +holders(fileId, chunkNo) list~PeerId~
        +merge(snapshot)
    }
    class FileMeta {
        +FileId id
        +string name
        +uint64 size
        +string sha256
        +vector~ChunkMeta~ chunks
    }
    class ChunkMeta {
        +uint32 index
        +string sha256
        +list~PeerId~ holders
    }
    class TransferService {
        +download(fileId, dest)
    }
    class DownloadManager {
        -map~uint32, PeerId~ assignment
        -int maxPerSource = 4
        +start()
        +onChunk(Message)
        +onSourceFailed(PeerId)
        -reassign(chunkNo)
    }
    class MetricsLogger {
        +record(event, value)
        +flushCsv(path)
    }
    Peer *-- MembershipManager
    Peer *-- ChatService
    Peer *-- StorageService
    Peer *-- TransferService
    ReliableChannel *-- SendWindow
    ReliableChannel *-- RecvWindow
    ReliableChannel --> UdpSocket
    ReliableChannel ..> Codec
    Codec ..> Header
    MessageDispatcher --> ReliableChannel
    MembershipManager *-- "many" PeerInfo
    HeartbeatMonitor --> MembershipManager
    ChatService *-- HoldBackQueue
    StorageService *-- FileIndex
    FileIndex *-- "many" FileMeta
    FileMeta *-- "many" ChunkMeta
    TransferService *-- DownloadManager
    DownloadManager --> FileIndex
    DownloadManager ..> MembershipManager : failure events
    ChatService ..> MessageDispatcher
    StorageService ..> MessageDispatcher
    TransferService ..> MessageDispatcher
    MembershipManager ..> MessageDispatcher
    ReliableChannel ..> MetricsLogger
```

### 4.7.3 Object diagram – snapshot after P1 shares `report.pdf` (2 MB → 8 chunks) with 4 peers

```mermaid
flowchart LR
    F["report : FileMeta<br/>name = 'report.pdf'<br/>size = 2 097 152 B<br/>chunks = 8"]
    C0["c0 : ChunkMeta<br/>holders = {P2, P3}"]
    C1["c1 : ChunkMeta<br/>holders = {P3, P4}"]
    C2["c2 : ChunkMeta<br/>holders = {P1, P4}"]
    C7["c7 : ChunkMeta<br/>holders = {P2, P4}"]
    P1["P1 : PeerInfo<br/>state = ALIVE<br/>holds c2, c3, c5, c6"]
    P2["P2 : PeerInfo<br/>state = ALIVE<br/>holds c0, c3, c5, c7"]
    P3["P3 : PeerInfo<br/>state = ALIVE<br/>holds c0, c1, c4, c6"]
    P4["P4 : PeerInfo<br/>state = ALIVE<br/>holds c1, c2, c4, c7"]
    F --> C0
    F --> C1
    F --> C2
    F --> C7
    C0 -.-> P2
    C0 -.-> P3
    C1 -.-> P3
    C1 -.-> P4
    C2 -.-> P1
    C2 -.-> P4
    C7 -.-> P2
    C7 -.-> P4
```

*16 replicas spread evenly: 4 chunks per peer. Every chunk has exactly 2 holders (NFR-07), and no peer holds all 8 chunks (FR-08). Only 4 of the 8 ChunkMeta objects are drawn, to keep the diagram readable. Object diagrams like this one were used in Backlog Refinement to agree on the placement rule (Week 6).*

---

## 4.8 Process View *(To be added in EN-08 by mariam mukhtiar)*



## 4.9 Implementation View – component diagram

```mermaid
flowchart LR
    subgraph PEER["«executable» peerlink"]
        CLI["«component» CLI"]
        CHAT["«component» Chat"]
        STORE["«component» Storage"]
        XFER["«component» Transfer"]
        MEMB["«component» Membership"]
        TRANS["«component» Transport"]
        MET["«component» Metrics"]
    end
    CLI -- "IChat" --> CHAT
    CLI -- "IStorage" --> STORE
    CLI -- "ITransfer" --> XFER
    CLI -- "IMembership" --> MEMB
    CHAT -- "ISender / subscribe" --> TRANS
    STORE -- "ISender / subscribe" --> TRANS
    XFER -- "ISender / subscribe" --> TRANS
    MEMB -- "ISender / subscribe" --> TRANS
    XFER -- "IIndex" --> STORE
    XFER -- "peer-down events" --> MEMB
    TRANS -- "IMetrics" --> MET
    TRANS == "UDP datagrams (protocol v1)" ==> NETW(("other peers"))
```

**Source layout (Sprint 3):**

- `src/transport/`
- `src/membership/`
- `src/chat/`
- `src/storage/`
- `src/transfer/`
- `src/cli/`
- `src/common/` (protocol codec, metrics)
- `tests/`
- `CMakeLists.txt`

## 4.10 Deployment View

```mermaid
flowchart TB
    subgraph LAN["«network» Lab LAN 192.168.1.0/24 – UDP broadcast domain"]
        subgraph PC1["«device» Lab PC 1"]
            A1["peerlink (P1)<br/>UDP :47000<br/>chunks/"]
        end
        subgraph PC2["«device» Lab PC 2"]
            A2["peerlink (P2)<br/>UDP :47000<br/>chunks/"]
        end
        subgraph PC3["«device» Lab PC 3"]
            A3["peerlink (P3)<br/>UDP :47000<br/>chunks/"]
        end
        subgraph PC4["«device» Lab PC 4"]
            A4["peerlink (P4)<br/>UDP :47000<br/>chunks/"]
        end
    end
    A1 <--> A2
    A1 <--> A3
    A1 <--> A4
    A2 <--> A3
    A2 <--> A4
    A3 <--> A4
```

*Full mesh: every peer talks directly to every other peer. There is no server node. Each PC stores its chunks in a local `chunks/` folder. For testing on one PC, several peers can run on different ports.*

## 4.11 Key data structures

| Structure | Type | Used for | Complexity |
|---|---|---|---|
| PeerTable | `unordered_map<PeerId, PeerInfo>` | Membership, heartbeat timestamps | O(1) lookup |
| SendWindow | Circular buffer of 32 slots + timer per slot | Selective Repeat sender | O(1) send/ACK |
| RecvWindow | Bitmap/set of received sequence numbers above `expected` | Duplicate detection | O(1) |
| HoldBackQueue | `map<msgNo, ChatMessage>` per sender | FIFO chat delivery | O(log n) |
| Out queue | `priority_queue` keyed by stream class | Chat before file data (ADR-009) | O(log n) |
| FileIndex | `map<FileId, FileMeta>` → `vector<ChunkMeta>` | Chunk locations | O(1) per chunk |
| Download assignment | `map<chunkNo, PeerId>` + per-source in-flight count | Scheduling and failover | O(chunks) on reassign |

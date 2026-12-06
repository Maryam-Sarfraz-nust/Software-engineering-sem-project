# Application-Layer Wire Protocol Specification (v1) — PeerLink

**Task:** `EN-09` — Protocol Specification v1  
**Author:** Maryam Sarfraz (`@Maryam-Sarfraz-nust`)  
**Status:** Sprint 2 Design Baseline  

---

## 1. Transport & Encoding Conventions

* **Transport Protocol:** Connectionless **UDP** (IPv4). Each peer binds a configurable local UDP unicast port (default `5000 + peer_num`) and listens on LAN broadcast `255.255.255.255:<discovery_port>` (or accepts an initial `--bootstrap <ip>:<port>` endpoint).
* **Byte Order:** All multi-byte integer fields (`uint16`, `uint32`, `uint64`) are serialized in **Network Byte Order (Big-Endian)**.
* **Character Encoding:** All strings (`PeerID`, `FileName`, `ChatText`) are **UTF-8** encoded without null terminators; length is explicitly prefixed.
* **Maximum Datagram Size:** `1400 bytes` (fits safely within standard 1500-byte Ethernet MTU without IP fragmentation).

---

## 2. Common Fixed Header Format (24 Bytes)

Every PeerLink UDP datagram begins with a fixed **24-byte header** followed by a variable-length payload (`0` to `1376` bytes):

```text
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|    Version    |   Msg Type    |     Flags     |   Reserved    |  Bytes 0–3
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                        Sender Peer ID                         |  Bytes 4–7
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                        Sequence Number                        |  Bytes 8–11
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                          Ack Number                           |  Bytes 12–15
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|        Payload Length         |         Header + CRC16        |  Bytes 16–19
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                       Timestamp (ms, low 32)                  |  Bytes 20–23
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                    Variable Payload (0..1376 B)               |  Bytes 24+
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

```

| Offset | Size | Field | Type | Description |
| :--- | :--- | :--- | :--- | :--- |
| `0` | 1 B | `Version` | `uint8` | Protocol version; fixed to `0x01` for v1. Packets with unknown versions are dropped. |
| `1` | 1 B | `MsgType` | `uint8` | Operation code (`0x01`–`0x0B`, defined in Section 3). |
| `2` | 1 B | `Flags` | `uint8` | Bitmask: `0x01` = `ACK_REQ` (reliable delivery required), `0x02` = `IS_RETX` (retransmission), `0x04` = `BCAST` (group/LAN broadcast). |
| `3` | 1 B | `Reserved` | `uint8` | Must be `0x00` in v1 (reserved for future priority/encryption flags). |
| `4` | 4 B | `SenderID` | `uint32` | Unique 32-bit identifier of the originating peer (derived from `CRC32(IP:Port:Nonce)`). |
| `8` | 4 B | `SeqNum` | `uint32` | Monotonically increasing per-channel sequence number (`1, 2, 3...`) for `ACK_REQ` packets; `0` for pure `ACK`/`HEARTBEAT`. |
| `12` | 4 B | `AckNum` | `uint32` | Sequence number being acknowledged (used in `ACK` or piggybacked responses). |
| `16` | 2 B | `PayloadLen` | `uint16` | Byte length of the payload immediately following byte 23 (`0 <= PayloadLen <= 1376`). |
| `18` | 2 B | `Checksum` | `uint16` | `CRC-16/CCITT` computed over the entire packet (header with `Checksum=0` + payload). Corrupted packets are silently dropped. |
| `20` | 4 B | `Timestamp` | `uint32` | Sender monotonic clock modulo $2^{32}$ in milliseconds (used for RTT estimation and chat ordering/metrics). |


---

## 3. Message Types & Payload Formats

| Code | Message Type | Reliable (`ACK_REQ`) | Payload Layout (Big-Endian) | Purpose |
| :--- | :--- | :--- | :--- | :--- |
| `0x01` | `JOIN` | Yes (`0x01` / `0x04`) | `ListenPort (2B) \| NameLen (1B) \| PeerName (UTF-8)` | Broadcast on LAN or unicast to bootstrap peer to announce entry. |
| `0x02` | `JOIN_ACK` | Yes (`0x01`) | `PeerCount (2B) \| [PeerID (4B) \| IPv4 (4B) \| Port (2B) \| NameLen (1B) \| Name]...` | Unicast reply containing the active `PeerTable`. |
| `0x03` | `LEAVE` | Yes (`0x01`) | `ReasonCode (1B)` (`0x00` = normal `/quit`) | Sent to all active peers when leaving gracefully. |
| `0x04` | `HEARTBEAT` | No (`0x00`) | `ActivePeerCount (2B) \| SharedFileCount (2B)` | Sent every `1000 ms` to all peers in `PeerTable`. |
| `0x05` | `ACK` | No (`0x00`) | `AckedMsgType (1B) \| Status (1B)` (`0x00`=OK, `0x01`=ERR) | Explicit acknowledgment for any packet with `ACK_REQ` set. |
| `0x06` | `CHAT` | Yes (`0x01`) | `ChatSeq (4B) \| MsgLen (2B) \| Message (UTF-8)` | Group chat broadcast; `ChatSeq` enforces per-sender FIFO order. |
| `0x07` | `INDEX_SYNC` | Yes (`0x01`) | `FileCount (2B) \| [FileID (16B) \| FileSize (8B) \| ChunkSize (4B) \| TotalChunks (4B) \| FileSHA256 (32B) \| NameLen (1B) \| FileName \| ChunkMap]...` | Synchronizes `FileIndex` (file metadata, SHA-256 hashes, and replica holder `PeerID` lists). |
| `0x08` | `CHUNK_STORE` | Yes (`0x01`) | `FileID (16B) \| ChunkIdx (4B) \| ChunkSHA256 (32B) \| DataLen (2B) \| ChunkBytes` | Pushes a chunk replica to a peer during initial distribution or join rebalancing. |
| `0x09` | `CHUNK_REQUEST` | Yes (`0x01`) | `FileID (16B) \| ChunkIdx (4B)` | Requests a specific chunk from a replica holder during download. |
| `0x0A` | `CHUNK_DATA` | Yes (`0x01`) | `FileID (16B) \| ChunkIdx (4B) \| SubOffset (4B) \| DataLen (2B) \| FragmentBytes` | Transfers chunk payload (segmented into $\le 1300\text{ B}$ UDP frames to avoid IP fragmentation). |
| `0x0B` | `CHUNK_NACK` | No (`0x00`) | `FileID (16B) \| ChunkIdx (4B) \| ErrCode (1B)` (`0x01`=NOT_FOUND, `0x02`=BUSY) | Immediate negative response if peer no longer holds the requested chunk. |

---

## 4. Reliability Rules, Timers & State Constants (`ReliableChannel`)

1. **Stop-and-Wait / Selective Window per Peer:**
   * Control & Chat (`JOIN`, `LEAVE`, `CHAT`, `INDEX_SYNC`, `CHUNK_REQUEST`): Stop-and-wait per `(TargetPeerID, SeqNum)` with up to `MAX_RETRIES = 5`.
   * Bulk Chunk Transfer (`CHUNK_DATA`, `CHUNK_STORE`): Selective-repeat sliding window of `W = 8` frames per active source peer.
2. **Retransmission Timeout (`RTO`):**
   * Initial `RTO_INIT = 250 ms`.
   * Adaptive EWMA update on non-retransmitted `ACK`s (Karn's algorithm):
     $$\text{SRTT} = 0.875 \cdot \text{SRTT} + 0.125 \cdot \text{RTT}_{\text{sample}}, \quad \text{RTO} = \text{clamp}(2 \cdot \text{SRTT},\ 100\text{ ms},\ 1500\text{ ms})$$
   * Exponential backoff (`RTO = min(RTO * 2, 1500 ms)`) on consecutive timeouts.
3. **Deduplication & Ordering:**
   * **Transport Deduplication:** Each peer caches the last `256` `(SenderID, SeqNum)` pairs. If a duplicate packet arrives, it is **re-ACKed immediately** (`0x05 ACK`) and dropped before reaching upper layers.
   * **Chat Per-Sender FIFO (`HoldBackQueue`):** Each peer tracks `expected_chat_seq[SenderID]`. If `ChatSeq == expected`, deliver immediately and flush contiguous buffered messages; if `ChatSeq > expected`, buffer in `HoldBackQueue`; if `ChatSeq < expected`, discard as duplicate.
4. **Liveness & Failure Detection (`HeartbeatMonitor`):**
   * `HEARTBEAT_INTERVAL = 1000 ms`
   * `PEER_DEAD_TIMEOUT = 3000 ms` ($3 \times$ missed heartbeats/packets triggers `PEER_DEAD`, removing the node from `PeerTable` and notifying `DownloadManager`).

---

## 5. Message Sequences & Worked Byte-Level Example

### 5.1 Peer Join & Catalog Sync Sequence

```mermaid
sequenceDiagram
    participant P4 as New Peer (P4)
    participant P1 as Existing Peer (P1)
    participant P2 as Existing Peer (P2)
    P4->>P1: 0x01 JOIN (BCAST / Bootstrap, Seq=1)
    P4->>P2: 0x01 JOIN (BCAST, Seq=1)
    P1-->>P4: 0x02 JOIN_ACK (PeerTable: P1, P2, P3)
    P4-->>P1: 0x05 ACK (AckNum=1)
    P1->>P4: 0x07 INDEX_SYNC (FileIndex + ChunkMap)
    P4-->>P1: 0x05 ACK
    P1->>P4: 0x08 CHUNK_STORE (Rebalanced Replicas)
    P4-->>P1: 0x05 ACK
```

### 5.2 Group Chat with Packet Loss Recovery Sequence

```mermaid


sequenceDiagram
    participant P1 as Sender (P1)
    participant P2 as Receiver (P2)
    P1->>P2: 0x06 CHAT (ChatSeq=1, "Hi")
    P2-->>P1: 0x05 ACK (AckNum=1)
    P1-xP2: 0x06 CHAT (ChatSeq=2, "How are you?") [LOST]
    P1->>P2: 0x06 CHAT (ChatSeq=3, "Ready?") [Buffered in HoldBackQueue]
    P2-->>P1: 0x05 ACK (AckNum=3)
    Note over P1: RTO (250 ms) expires for Seq=2
    P1->>P2: 0x06 CHAT (ChatSeq=2, Flags=IS_RETX)
    P2-->>P1: 0x05 ACK (AckNum=2)
    Note over P2: Delivers ChatSeq=2 then ChatSeq=3 in order
```

### 5.3 Multi-Source Download & Failover Sequence

```mermaid

sequenceDiagram
    participant P1 as Downloader (P1)
    participant P2 as Replica Source (P2)
    participant P3 as Replica Source (P3)
    par Parallel Fetch
        P1->>P2: 0x09 CHUNK_REQUEST (FileA, Chunk 0)
        P1->>P3: 0x09 CHUNK_REQUEST (FileA, Chunk 1)
    end
    P3-->>P1: 0x0A CHUNK_DATA (Chunk 1)
    P1-->>P3: 0x05 ACK
    Note over P2: P2 crashes (3s Heartbeat timeout)
    P1->>P3: 0x09 CHUNK_REQUEST (FileA, Chunk 0 - Failover)
    P3-->>P1: 0x0A CHUNK_DATA (Chunk 0)
    P1-->>P3: 0x05 ACK



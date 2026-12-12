# EN-08 Mermaid source code

Paste any block into https://mermaid.live to view or edit it. In GitHub, these render automatically inside a .md file.

## Use case diagram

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

## Sequence diagram 1: a new peer joins

```mermaid
sequenceDiagram
    participant P5 as New peer P5
    participant LAN as LAN broadcast
    participant P1 as Peer P1
    participant P2 as Peer P2
    P5->>LAN: JOIN (id, port, version)
    LAN-->>P1: JOIN
    LAN-->>P2: JOIN
    P1->>P5: JOIN_ACK (peer list)
    P2->>P5: JOIN_ACK (peer list)
    P5->>P1: ACK
    P5->>P2: ACK
    P1->>P5: INDEX_SYNC (files, chunk hashes, holders)
    P5->>P1: ACK
    Note over P5: P5 now knows all peers and all files (US-01, US-13)
    loop every 1 s
        P5->>P1: HEARTBEAT
        P5->>P2: HEARTBEAT
    end
    P1->>P5: CHUNK_STORE (rebalanced replicas, US-14)
```

## Sequence diagram 2: group chat with a lost packet

```mermaid
sequenceDiagram
    participant A as Sender P1
    participant B as Peer P2
    participant C as Peer P3
    A->>B: CHAT msgNo=7 seq=120
    A-xC: CHAT msgNo=7 seq=88 (lost)
    B->>A: ACK 120
    A->>C: CHAT msgNo=8 seq=89
    C->>A: ACK 89
    Note over C: msgNo 8 held back:<br/>waiting for 7 (FIFO order)
    Note over A: RTO expires for seq 88
    A->>C: CHAT msgNo=7 seq=88 (retransmit)
    C->>A: ACK 88
    Note over C: deliver 7, then 8 (in order, once)
    A->>B: CHAT msgNo=8 seq=121
    B->>A: ACK 121
```

## Sequence diagram 3: multi-source download with failover

```mermaid
sequenceDiagram
    participant D as Downloader P1
    participant S2 as Source P2
    participant S3 as Source P3
    participant S4 as Source P4
    D->>D: plan: c0, c7 from P2 · c1 from P3 · c4 from P4 (c2, c3, c5, c6 are local)
    par parallel requests
        D->>S2: CHUNK_REQUEST c0
        S2-->>D: CHUNK_DATA c0 (segments)
    and
        D->>S3: CHUNK_REQUEST c1
        S3-->>D: CHUNK_DATA c1
    and
        D->>S4: CHUNK_REQUEST c4
        S4-->>D: CHUNK_DATA c4
    end
    D->>S2: CHUNK_REQUEST c7
    Note over S2: P2 is killed during the transfer
    Note over D: no data for 2 s, retried once, and P2 misses 3 heartbeats<br/>→ P2 marked DEAD
    D->>D: reassign c7 to its other holder, P4
    D->>S4: CHUNK_REQUEST c7
    S4-->>D: CHUNK_DATA c7
    D->>D: verify SHA-256 of every chunk and of the file → write report.pdf
```

## Activity diagram: download a file

```mermaid
flowchart TD
    S((Start)) --> A[User types /get file]
    A --> B{File in local index?}
    B -- No --> E1[Show 'unknown file'] --> Z((End))
    B -- Yes --> C[Build plan: spread chunks over distinct live holders]
    C --> D[Send CHUNK_REQUESTs, up to 4 per source, in parallel]
    D --> F[Receive CHUNK_DATA]
    F --> G{Chunk hash OK?}
    G -- No --> R[Mark chunk failed] --> H
    G -- Yes --> W[Store chunk; mark done]
    W --> I{All chunks done?}
    H{Another live holder for the chunk?}
    H -- Yes --> D
    H -- No --> E2[Report: chunk unavailable] --> Z
    I -- No --> J{Source failed?<br/>heartbeat lost or 2 timeouts}
    J -- Yes --> K[Reassign that source's chunks to other replicas] --> D
    J -- No --> D
    I -- Yes --> L[Assemble file; check file SHA-256]
    L --> M{File hash OK?}
    M -- Yes --> N[Save file; log time and throughput] --> Z
    M -- No --> E3[Re-fetch the failing chunks] --> D
```

## Activity diagram: share a file

```mermaid
flowchart TD
    S((Start)) --> A[User types /share path]
    A --> B{File exists and ≥ 1 byte?}
    B -- No --> E[Show error] --> Z((End))
    B -- Yes --> C[Compute file SHA-256; split into 256 KB chunks; hash each]
    C --> D[For each chunk: pick 2 holders by rendezvous hashing over live peers]
    D --> F{Would one peer hold every chunk?}
    F -- Yes --> G[Swap one holder to another peer] --> F
    F -- No --> H[Send CHUNK_STORE to each holder, reliably]
    H --> I[Wait for CHUNK_STORED acks]
    I --> J[Broadcast FILE_ANNOUNCE with the index entry]
    J --> Z
```

## State machine: a peer as seen by others

```mermaid
stateDiagram-v2
    [*] --> Unknown
    Unknown --> Alive : JOIN or HEARTBEAT received
    Alive --> Alive : HEARTBEAT (reset timer)
    Alive --> Suspected : 2 heartbeats missed
    Suspected --> Alive : HEARTBEAT received
    Suspected --> Dead : 3rd heartbeat missed (3 s)
    Alive --> Left : LEAVE received
    Dead --> [*] : removed, download failover triggered
    Left --> [*] : removed
```

## State machine: one reliable packet at the sender

```mermaid
stateDiagram-v2
    [*] --> Queued : sendReliable()
    Queued --> InFlight : window has space → send, start timer
    InFlight --> Acked : ACK(seq) received
    InFlight --> Retransmit : timer expired
    Retransmit --> InFlight : resend, RTO doubled (backoff)
    Retransmit --> Failed : more than 8 retries
    Acked --> [*] : slide window
    Failed --> [*] : report peer unreachable to Membership
```

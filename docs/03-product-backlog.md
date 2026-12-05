# 3. Product Backlog (Sprint 1)

Built with the Agile Requirements Engineering workflow from Week 5:

1. Stakeholder needs
2. Epics
3. INVEST user stories
4. Acceptance criteria (with NFRs)
5. Story points (Planning Poker)
6. MoSCoW + WSJF
7. Definition of Ready
8. Sprint Backlog

The same items are imported into ClickUp from `clickup/backlog.csv`.

## 3.1 Epics

| Epic | Name | Business goal | FRs |
|---|---|---|---|
| E1 | Membership & Discovery | Peers find each other and always know who is in the group, with no server | FR-01–03 |
| E2 | Group Chat | Everyone sees every message once, in the sender's order | FR-04, 05, 17, 19 |
| E3 | Reliable Transport | UDP behaves as reliably as TCP (without congestion control) | FR-06 |
| E4 | Distributed Storage | Files live in replicated chunks across peers, never on one peer alone | FR-07–11, 18 |
| E5 | File Transfer & Fault Tolerance | Files download fast from several peers and survive a peer crash | FR-12–14 |
| E6 | Protocol & Quality *(enabler)* | One shared protocol, measured performance, documented design | FR-15, 16, 20 |

## 3.2 Enabler items for Sprints 1–2 (no code)

| ID | Item | Owner | SP | Sprint |
|---|---|---|---|---|
| EN-01 | Set up ClickUp: Space, Sprints ClickApp, Story Points field, 4 sprint lists, import backlog | A | 2 | 1 |
| EN-02 | Set up GitHub: repo, collaborators, `main` protection, README | B | 1 | 1 |
| EN-03 | Inception: problem, vision, scope, stakeholders, process model, feasibility, risks | C | 3 | 1 |
| EN-04 | Requirements: elicitation, FR, NFR with metrics, constraints, conflicting requirements | B | 5 | 1 |
| EN-05 | Backlog: epics, user stories, acceptance criteria, Planning Poker, MoSCoW, WSJF, DoR/DoD | A | 5 | 1 |
| EN-06 | Architecture: style, ADRs, NFR strategies, 4+1 views (SAD) | C | 5 | 2 |
| EN-07 | Structural UML: package, class, object, component, deployment | C | 5 | 2 |
| EN-08 | Behavioural UML: use case, sequence ×3, activity, state machines | A | 5 | 2 |
| EN-09 | Protocol specification: message types, header, byte order, version, sequences | B | 8 | 2 |
| EN-10 | Implementation plan and test plan (strategy, test cases, measurement plan) | B | 3 | 2 |
| EN-11 | System testing, fault injection, measurements and graphs | B | 5 | 4 |
| EN-12 | Release v1.0, maintenance plan, final report and demo | C | 3 | 4 |

## 3.3 User stories

Fibonacci story points (1, 2, 3, 5, 8). The baseline is **US-04 Graceful leave = 1 point**.

| ID | Epic | User story | SP | MoSCoW | Sprint | Owner |
|---|---|---|---|---|---|---|
| US-01 | E1 | As a **user**, I want my peer to **find the group automatically on the LAN**, so that **I can join without any server**. | 5 | Must | 3 | A |
| US-02 | E1 | As a **user**, I want to **see the list of active peers**, so that **I know who is in the group**. | 2 | Must | 3 | A |
| US-03 | E1 | As a **user**, I want **crashed peers removed from the list automatically**, so that **the list stays correct**. | 3 | Must | 3 | A |
| US-04 | E1 | As a **user**, I want to **leave the group gracefully**, so that **others know immediately**. | 1 | Must | 3 | A |
| US-05 | E3 | As a **peer**, I want **every packet I send to be delivered reliably over UDP**, so that **higher features can trust the transport**. | 8 | Must | 3 | B |
| US-06 | E3 | As a **peer**, I want **corrupted and duplicate packets detected and dropped**, so that **only correct data is used**. | 3 | Must | 3 | B |
| US-07 | E2 | As a **user**, I want to **send a chat message to the whole group**, so that **everyone sees it**. | 2 | Must | 3 | A |
| US-08 | E2 | As a **user**, I want **each sender's messages shown in order and only once**, so that **conversations make sense**. | 5 | Must | 3 | A |
| US-09 | E2 | As a **user**, I want to **see the chat history**, so that **I can read what I missed**. | 3 | Should | 3 | A |
| US-11 | E4 | As a **user**, I want to **share a file (≥ 2 MB)**, so that **the group can download it**. | 5 | Must | 4 | C |
| US-12 | E4 | As a **user**, I want **each chunk stored on at least two other peers and no peer holding the whole file**, so that **a single peer leaving loses nothing**. | 5 | Must | 4 | C |
| US-13 | E4 | As a **new peer**, I want to **receive the list of shared files and chunk locations when I join**, so that **I can download immediately**. | 5 | Must | 4 | C |
| US-14 | E4 | As a **group**, we want **a new peer to take over its share of chunk storage**, so that **load is balanced**. | 5 | Should | 4 | C |
| US-16 | E5 | As a **user**, I want to **download a file from at least two peers in parallel**, so that **it downloads faster**. | 8 | Must | 4 | C |
| US-17 | E5 | As a **user**, I want **each chunk and the whole file checked by hash**, so that **I know the file is correct**. | 2 | Should | 4 | B |
| US-18 | E5 | As a **user**, I want **my download to continue from another replica if a source peer crashes**, so that **it still completes**. | 5 | Must | 4 | C |
| US-19 | E6 | As the **team**, we want **transfer times, throughput, retransmissions and chat latency logged**, so that **we can plot measured results**. | 3 | Must | 4 | B |
| US-10 | E2 | As a **user**, I want to **send a private message to one peer**. | 3 | Could | – | – |
| US-15 | E4 | As a **group**, we want **chunks re-replicated when they drop below two copies**. | 5 | Could | – | – |
| US-20 | E6 | As a **user**, I want **chat and files encrypted**. | 8 | Won't (now) | – | – |

**Planned story points per sprint**

| Sprint | Story points | Work |
|---|---|---|
| 1 | 16 | EN-01–05 (documents only) |
| 2 | 26 | EN-06–10 (documents only) |
| 3 | 32 | US-01–09 |
| 4 | 46 | US-11–19 + EN-11, EN-12 |

**Planning Poker record (5 Dec 2026, pointingpoker.com, session 798121)**

Players: Mariam, Maryam, Faryal. Scale: 1, 2, 3, 5, 8. Baseline: US-04 = 1. Votes were hidden until all three had voted.

| Story | Round 1 (Mariam / Maryam / Faryal) | Round 2 | Final |
|---|---|---|---|
| US-04 | 1 / 1 / 1 | – | 1 |
| US-01 | 5 / 2 / 5 | – | 5 |
| US-02 | 2 / 2 / 3 | – | 2 |
| US-03 | 5 / 3 / 3 | – | 3 |
| US-05 | 8 / 8 / 8 | – | 8 |
| US-06 | 3 / 3 / 3 | – | 3 |
| US-07 | 2 / 2 / 3 | – | 2 |
| US-08 | 5 / 5 / 5 | – | 5 |
| US-09 | 3 / 3 / 1 | – | 3 |
| US-11 | 5 / 20 / 5 | – | 5 |
| US-12 | 3 / 8 / 3 | 5 / 5 / 5 | 5 |
| US-13 | 5 / 5 / 2 | – | 5 |
| US-14 | 8 / 13 / 5 | 5 / 5 / 3 | 5 |
| US-16 | 5 / 8 / 13 | 8 / 13 / 8 | 8 |
| US-17 | 20 / 5 / 1 | 2 / 2 / 2 | 2 |
| US-18 | 5 / 5 / 5 | – | 5 |
| US-19 | 3 / 2 / 5 | 3 / 3 / 3 | 3 |

Changed from the initial estimates: US-02 3→2, US-07 3→2, US-09 2→3, US-13 3→5, US-14 3→5. US-16 kept one vote of 13, so it is a candidate for splitting at Sprint 4 Planning.

The Sprint 3–4 load is high because the CN team is already implementing the same subsystems (CN deadline 8 Dec). In Sprints 3–4, much of the work is integrating, testing and documenting that code against our design. Any *Should* story that does not fit moves to the backlog. The real velocity is recorded in each Sprint Review.

## 3.4 Acceptance criteria (Given – When – Then)

| Story | Given | When | Then |
|---|---|---|---|
| US-01 | Peers P1–P3 are running on the LAN | P4 starts with no address given | P4 broadcasts JOIN and has P1–P3 in its peer list within 2 s; no server process exists |
| US-01 | Broadcast is blocked | P4 starts with `--bootstrap <ip>` | P4 joins through that peer; the bootstrap peer can then leave without affecting P4 |
| US-02 | 4 peers are in the group | A user types `/peers` | All 4 peers are listed with ID, IP and port |
| US-03 | 4 peers are in the group | P2's process is killed | P2 disappears from all other lists within 3 s (NFR-05) |
| US-04 | P2 is in the group | P2 types `/quit` | P2 sends LEAVE; all others remove P2 at once |
| US-05 | 10% packet loss is simulated | 1000 packets are sent | All 1000 arrive exactly once (retransmitted after timeout) |
| US-06 | A packet's checksum is wrong, or its sequence number was already received | It arrives | It is dropped (and the duplicate is re-ACKed); it is never passed up |
| US-07 | 4 peers are in the group | P1 sends "hello" | P2, P3 and P4 display "P1: hello" within 500 ms (NFR-01) |
| US-08 | P1 sends messages 1–50 with 10% loss | Delivery completes | Every peer shows 1–50 in order, each exactly once (NFR-03) |
| US-09 | 20 messages were exchanged | A user types `/history` | All 20 are shown in order with sender and time |
| US-11 | A file of ≥ 2 MB exists | A user types `/share report.pdf` | The file is split into 256 KB chunks; the file and its hash appear in every peer's index |
| US-12 | 4 peers; one shares a 2 MB file (8 chunks) | Placement completes | Every chunk is on exactly 2 peers, and no single peer holds all 8 (NFR-07) |
| US-13 | Files are already shared | P5 joins | P5's index lists every file and the holders of each chunk |
| US-14 | P5 has joined | Rebalancing runs | P5 receives about 1/N of the chunk replicas, and every chunk still has ≥ 2 copies |
| US-16 | A file's chunks are on ≥ 2 peers | A user types `/get report.pdf` | Chunks are fetched from ≥ 2 peers at the same time; the file is rebuilt (NFR-02) |
| US-17 | The download finishes | Hashes are checked | Every chunk SHA-256 and the file SHA-256 match the index (NFR-08) |
| US-18 | A download is in progress from P2 and P3 | P2 is killed | The remaining chunks are fetched from other replicas; the file completes with ≤ 5 s extra (NFR-04) |
| US-19 | Any transfer or chat runs | The run ends | A CSV log holds time, bytes, throughput, retransmissions and latency for plotting |

## 3.5 WSJF ordering (Should and Could items)

WSJF = Business Value ÷ Job Size (story points). Business value was rated from 1 to 20 by the team.

| Item | Business value | Job size | WSJF | Order |
|---|---|---|---|---|
| US-17 Integrity check | 12 | 2 | 6.0 | 1 |
| US-09 Chat history | 8 | 3 | 2.7 | 2 |
| US-10 Private messages | 6 | 3 | 2.0 | 3 |
| US-14 Takeover of storage share | 9 | 5 | 1.8 | 4 |
| US-15 Re-replication | 9 | 5 | 1.8 | 5 |
| US-20 Encryption | 8 | 8 | 1.0 | 6 |

## 3.6 Definition of Ready (DoR)

A story may enter Sprint Planning only if:

- [ ] It is written as "As a…, I want…, so that…" and meets INVEST
- [ ] Acceptance criteria are written, including any NFR
- [ ] It is estimated by Planning Poker, and is ≤ 8 SP
- [ ] Its MoSCoW priority and dependencies are known (e.g. US-07 depends on US-05)
- [ ] The design elements it needs exist (from Sprint 2) – e.g. the message types in the protocol spec

## 3.7 Definition of Done (DoD)

**Documentation items (Sprints 1–2)**

- [ ] Written in `docs/` and committed from the owner's own account with the ClickUp task ID
- [ ] Reviewed by another member through a pull request
- [ ] Diagrams written in Mermaid and rendering on GitHub
- [ ] Accepted by the Product Owner in the Sprint Review

**Code items (Sprints 3–4)**

- [ ] Code on a `feature/*` branch; pull request reviewed and merged by the Scrum Master
- [ ] Builds with no warnings on Windows and Linux
- [ ] Unit tests written; all tests pass
- [ ] All acceptance criteria pass, including NFR metrics
- [ ] Conforms to the protocol specification
- [ ] Docs updated; ClickUp task moved to Done; PO accepts it in the Review

## 3.8 Traceability matrix

| Need | FR | Story | Design element (Sprint 2) | Test case (Sprint 4) |
|---|---|---|---|---|
| UN-1 | FR-01 | US-01 | MembershipManager, JOIN/JOIN_ACK, seq. diagram 1 | TC-01, TC-02 |
| UN-2 | FR-02 | US-02 | PeerTable | TC-03 |
| UN-2 | FR-03 | US-03, US-04 | HeartbeatMonitor, LEAVE, peer state machine | TC-04, TC-05 |
| – | FR-06 | US-05, US-06 | ReliableChannel, sender state machine | TC-06, TC-07 |
| UN-3 | FR-04, FR-05 | US-07, US-08 | ChatService, HoldBackQueue, seq. diagram 2 | TC-08, TC-09 |
| UN-3 | FR-17 | US-09 | ChatHistory | TC-10 |
| UN-4 | FR-07, FR-08, FR-09 | US-11, US-12 | Chunker, ReplicaPlacer | TC-11, TC-12 |
| UN-4 | FR-10, FR-11 | US-13, US-14 | FileIndex, INDEX_SYNC | TC-13, TC-14 |
| UN-5 | FR-12, FR-13 | US-16, US-17 | DownloadManager, SHA-256, seq. diagram 3, activity diagram | TC-15, TC-16 |
| UN-6 | FR-14 | US-18 | DownloadManager failover, activity diagram | TC-17 (demo) |
| – | FR-15 | EN-09 | Protocol specification | TC-18 |
| – | FR-16 | US-19 | MetricsLogger | TC-19 |

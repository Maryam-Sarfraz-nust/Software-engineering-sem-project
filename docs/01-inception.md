# 1. Inception – Project Charter (Sprint 1)

## 1.1 Problem statement

Group chat tools and file-sharing systems are usually built on TCP and a central server. A central server is simple, but it is a **single point of failure and a bottleneck**. If it goes down, every user loses access, and all traffic must pass through it.

**PeerLink** removes the central server. Every participant (peer) acts as both client and server, and shared files are spread across many machines. Because PeerLink runs on **UDP**, which gives no delivery guarantees, the system must engineer its own reliability.

## 1.2 Vision

> For a group of users on the same network who need to chat and share files **without depending on any server**, **PeerLink** is a peer-to-peer application that keeps working when any single peer leaves or crashes. Unlike server-based apps, it has no central point of failure, and every file is stored on more than one machine.

## 1.3 Objectives

| # | Objective | Measure of success |
|---|---|---|
| O1 | Deliver a working serverless group communication system | Live demo with ≥ 4 peers on 15 Dec |
| O2 | Survive failures | A download completes even when a source peer is terminated during it |
| O3 | Apply Scrum correctly | 4 sprints with recorded events; roles rotated each sprint; burndown per sprint |
| O4 | Design before coding | Requirements, architecture and protocol specification baselined (tags `v0.1`, `v0.2`) before the first line of code |
| O5 | Traceability | Every requirement → user story → ClickUp task → GitHub commit → test case |

## 1.4 Scope

**In scope (release 1.0)**

- Peer discovery without a server (LAN broadcast)
- Membership list, and detection of joins, leaves and crashes (heartbeats)
- Group chat with in-order, duplicate-free delivery per sender
- Reliable data transfer over UDP: sequence numbers, ACKs and retransmission. **Congestion control is excluded.**
- Distributed file storage: files of at least 2 MB, split into fixed-size chunks, each chunk on at least 2 peers
- File index given to a joining peer, and the new peer takes over a share of the chunks
- Multi-source parallel download with an integrity check
- Fault-tolerant download: switching to another replica when a source fails
- A documented application-layer protocol, so that peers written by different members interoperate

**Optional extras** (*Could have*): re-replication of lost chunks, private one-to-one messages, encryption.

**Out of scope:**

- Internet-wide (WAN/NAT) operation
- Congestion control
- A graphical user interface (release 1.0 uses a command-line interface)
- Mobile clients

## 1.5 Stakeholders

| Stakeholder | Interest |
|---|---|
| End users (group members on a LAN) | Chat and share files that never "go down" |
| SE instructor (acts as client) | Correct application of the SDLC and Scrum; ClickUp and GitHub evidence; working increments |
| CN instructor / evaluator | Protocol specification, measured results with graphs, live demo with ≥ 4 peers and a peer killed mid-download |
| Development team (A, B, C) | Clear division of work; reuse of the work across CN and SE |
| Future maintainers | Readable design, a protocol specification, tests |

## 1.6 Process model selection

| Criterion | Classical Waterfall | Prototyping | **Scrum** |
|---|---|---|---|
| Requirements stable? | Needs stable requirements | Clear requirements, unclear design | **Handles evolving understanding** (P2P design choices are open: WP3) |
| Risk of late surprises (packet loss, churn) | Found only in final testing | Partly found | **Found every sprint** |
| Deliverable every few days? | No | Throw-away prototype | **Potentially shippable increment each sprint** |
| Fits a 26-day window and CEP rules? | Not required | Not required | **Required by CEP (4 sprints, role rotation)** |

**Decision: Scrum.** Sprint 1 and Sprint 2 take the role of the *architectural runway* (a "Sprint 0" style foundation, from Week 9), because the cost of changing a distributed protocol after coding is very high. Coding starts in Sprint 3.

## 1.7 Feasibility study

| Type | Assessment | Result |
|---|---|---|
| Technical | The team knows C++, sockets (CN course), threads (OS course) and data structures. UDP broadcast and multithreading are available on Windows (Winsock) and Linux (BSD sockets). TCP-style reliability (selective repeat) is well documented in the literature. | Feasible |
| Economic | Free tools only: ClickUp Free, GitHub Free, VS Code / Visual Studio Community, Mermaid. It runs on lab PCs, with no hosting cost. Effort ≈ 3 members × 30 h. | Feasible |
| Operational | A command-line interface with simple commands (`/send`, `/share`, `/get`, `/peers`). The demo runs on 4 lab PCs on one LAN. | Feasible |
| Schedule | 26 days. Requirements and design take 2 sprints, and coding 2 sprints. The CN deadline (8 Dec) falls inside Sprint 3, so CN code can be reused. | Feasible if scope is controlled with MoSCoW |

## 1.8 Risk register

| ID | Risk | Prob. | Impact | Mitigation |
|---|---|---|---|---|
| R1 | Reliable UDP layer harder than expected (bugs in retransmission) | High | High | Design it fully in Sprint 2 (state diagram + protocol spec); unit-test with simulated packet loss |
| R2 | Peer churn causes inconsistent chunk tables | Medium | High | Every peer holds the full file index; replication factor 2; failover tested in Sprint 4 |
| R3 | LAN broadcast blocked in the lab network | Medium | High | Fallback: bootstrap peer IP given on the command line (allowed by the CN statement) |
| R4 | Overlap with CN, IoT and exam deadlines | High | Medium | MoSCoW: *Could* items dropped first; velocity tracked |
| R5 | Members' implementations do not interoperate | Medium | High | Protocol spec frozen at the end of Sprint 2 (`v0.2-design`); changes only through the PO |
| R6 | Merge conflicts on GitHub | Medium | Low | Feature branches, small commits, pull requests reviewed by the SM |

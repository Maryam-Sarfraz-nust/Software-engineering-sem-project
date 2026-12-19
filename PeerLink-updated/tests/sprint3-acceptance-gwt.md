\# PeerLink — Sprint 3 Acceptance Tests (Given–When–Then)



\- \*\*Sprint:\*\* Sprint 3 (14–20 Dec 2026) — Core features

\- \*\*PO / Tester:\*\* Faryal Malik (Roll #578207, GitHub: `fari2com`)

\- \*\*SM / Merger:\*\* Mariam Mukhtiar

\- \*\*Source Bundle:\*\* `PeerLink-Sprint3-Completed.zip` (`PeerLink-updated/tests/acceptance-checklist.md`, `PeerLink-updated/docs/05-protocol-specification.md`, `PeerLink-updated/tests/header\_test.cpp`, `PeerLink-updated/peer.cpp`, `PeerLink-updated/src/protocol/header.{hpp,cpp}`)

\- \*\*ClickUp Note:\*\* Sprint 3 tasks were not uploaded to ClickUp; story IDs (`US-01`–`US-09`) are used for traceability.



\## Summary Status



| Story | Feature | Current Status | Blocking Gap / Notes |

| :--- | :--- | :--- | :--- |

| US-02 | Peer list (`/peers`) | READY FOR REVIEW | Verified on 1 PC with 4 peers; awaiting PR merge |

| US-04 | Graceful leave (`/quit`) | READY FOR REVIEW | Verified immediate drop; awaiting PR merge |

| US-01 | LAN discovery | PENDING / BLOCKED | Missing `< 2 s` timing confirmation \& 2-machine LAN test |

| US-03 | Crash removal | BLOCKED / FAIL | Missing `< 3 s` timing \& `P1` removal confirmation |

| US-07 | Group chat | BLOCKED / FAIL | `P3` gets nothing; `P2`/`P4` miss repeats; debug output needed |

| US-08 | Ordering | BLOCKED | Blocked by US-07 delivery/loss issues |

| US-09 | History (`/history`) | DEFER TO SPRINT 4 | Works locally on sender; cross-peer test not done |

| US-05 | Reliable UDP | NOT RUN | `header\_test.cpp` pending; 10% packet-loss test not run |

| US-06 | CRC32 + duplicates | NOT RUN | `header\_test.cpp` pending; 10% packet-loss test not run |



\---



\## US-02 — Peer List (`/peers`)

\- \*\*Given:\*\* 4 PeerLink peers are running and connected in the test group.

\- \*\*When:\*\* A user runs `/peers` on any active peer.

\- \*\*Then:\*\* The command lists all 4 peers with each peer's ID, IP address, and port.

\- \*\*Status:\*\* READY FOR REVIEW (tested on 1 computer with 4 peers; pending PR merge).



\## US-04 — Graceful Leave (`/quit`)

\- \*\*Given:\*\* Multiple PeerLink peers are active and aware of each other in the membership list.

\- \*\*When:\*\* One peer executes `/quit` to disconnect gracefully.

\- \*\*Then:\*\* All remaining peers immediately drop the leaving peer from their active peer lists.

\- \*\*Status:\*\* READY FOR REVIEW (tested; pending PR merge).



\## US-01 — LAN Discovery

\- \*\*Given:\*\* PeerLink nodes are started after a clean restart on the network.

\- \*\*When:\*\* Peers broadcast `JOIN` and exchange `JOIN\_ACK` messages (both on one machine and across two machines on the LAN).

\- \*\*Then:\*\* Peers discover each other within `< 2 s` and populate their membership tables on both single-PC and 2-machine LAN runs.

\- \*\*Status:\*\* PENDING / BLOCKED (functional on one computer after clean restart; `< 2 s` timing and 2-machine LAN test still required).



\## US-03 — Crash Removal

\- \*\*Given:\*\* Multiple PeerLink peers (including `P1`) are running with heartbeats active.

\- \*\*When:\*\* One peer process is forcefully killed (simulated crash without `/quit`).

\- \*\*Then:\*\* All remaining peers—explicitly including `P1`—remove the killed peer in `< 3 s`.

\- \*\*Status:\*\* BLOCKED / FAIL (timeout removal observed, but `< 3 s` timing and `P1` removal of the killed peer are not confirmed).



\## US-07 — Group Chat

\- \*\*Given:\*\* Peers `P1`–`P4` are joined to the group chat with debug logging enabled.

\- \*\*When:\*\* A peer sends an initial broadcast message followed by repeat broadcast messages.

\- \*\*Then:\*\* Every peer—including `P3` on the first message and `P2`/`P4` on subsequent messages—receives all messages with debug output captured.

\- \*\*Status:\*\* BLOCKED / FAIL (`P3` receives nothing; `P2` and `P4` miss messages after the first; debug output needed before latency testing).



\## US-08 — Message Ordering

\- \*\*Given:\*\* Multiple peers send concurrent or sequential group chat messages with ordering metadata.

\- \*\*When:\*\* All active peers render the received chat stream.

\- \*\*Then:\*\* Messages appear in deterministic order across all peers with no out-of-order divergence.

\- \*\*Status:\*\* BLOCKED (blocked by US-07 partial/missing delivery).



\## US-09 — History (`/history`)

\- \*\*Given:\*\* Peers have exchanged messages during an active session.

\- \*\*When:\*\* A peer runs `/history` and results are compared across peers.

\- \*\*Then:\*\* History output is consistent/retrievable across peers as specified.

\- \*\*Status:\*\* DEFER TO SPRINT 4 (works on the sending peer only; cross-peer verification not completed).



\## US-05 \& US-06 — Reliable UDP, CRC32 \& Duplicates

\- \*\*Given:\*\* The protocol codec/header unit tests (`PeerLink-updated/tests/header\_test.cpp`) and UDP transport are built, and a 10% packet-loss condition is applied.

\- \*\*When:\*\* `header\_test.cpp` runs and peers exchange frames under 10% packet loss (including corrupted CRC32 and duplicate packets).

\- \*\*Then:\*\* Unit tests pass, corrupted frames are rejected by CRC32, duplicates are deduplicated, and required frames recover reliably.

\- \*\*Status:\*\* NOT RUN (`header\_test.cpp` execution and 10% packet-loss results not yet recorded).



\## Execution Log (Paste Actual Output Below)

\- \*\*Build / `header\_test.cpp` command:\*\* `<paste command>`

\- \*\*Result / exit code:\*\* `<paste output>`

\- \*\*Observed timings / anomalies:\*\* `<paste notes>`


## Execution Log (Actual Output)
- **`header_test.cpp` (Windows UCRT64 `g++`):**
  - Command: `g++ -std=c++17 -Wall -Wextra -IPeerLink-updated -IPeerLink-updated\src PeerLink-updated\tests\header_test.cpp PeerLink-updated\src\protocol\header.cpp -o PeerLink-updated\tests\header_test.exe`
  - Run: `PeerLink-updated\tests\header_test.exe`
  - Output: `header tests passed` (exit code 0)
- **`peer.cpp` (Windows UCRT64 `g++`):**
  - Command: `g++ -std=c++17 -Wall -Wextra -IPeerLink-updated -IPeerLink-updated\src PeerLink-updated\peer.cpp PeerLink-updated\src\protocol\header.cpp -o PeerLink-updated\peer.exe -lws2_32`
  - Output: `fatal error: arpa/inet.h: No such file or directory` (POSIX/Linux-only sockets)
- **`peer.cpp` (WSL2 Ubuntu `g++`):**
  - Command: `g++ -std=c++17 -Wall -Wextra -IPeerLink-updated -IPeerLink-updated/src PeerLink-updated/peer.cpp PeerLink-updated/src/protocol/header.cpp -o PeerLink-updated/peer -pthread`
  - Smoke check: `timeout 3 ./PeerLink-updated/peer --help` -> `Usage: ./PeerLink-updated/peer <listen_port> <peer_id> <name> [--bootstrap <ip> <port>] [--no-broadcast]`
- **Remaining gaps:** Multi-peer LAN discovery (<2s), crash removal (<3s on P1), group chat/ordering (US-07/08), cross-peer `/history` (US-09), and 10% packet-loss tests (US-05/06) remain unverified.

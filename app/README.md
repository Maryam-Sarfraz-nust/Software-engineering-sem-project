# PeerLink updated candidate (C++17 / POSIX UDP)

## What is included
- 26-byte header candidate with `stream_id`, 2-byte payload length, and CRC-32.
- JOIN/JOIN_ACK peer-list exchange (no separate PEER_LIST type), bootstrap by actual IP **and port**, heartbeat timeout removal, LEAVE, group chat, `/peers`, `/history [count]`, `/quit`.
- Per-sender chat sequence numbers, receiver-side out-of-order buffering, duplicate suppression, ACK/retry, and append-only per-peer chat history (`chat_history_P<ID>.txt`).
- Local four-peer demo and LAN discovery listener on UDP port 5000.

## Protocol compatibility note
The header now uses the reported layout: 16-bit flags at offset 4, 16-bit stream ID at offset 10, 32-bit seq at offset 12, 32-bit ack at offset 16, and 16-bit payload length at offset 20. Message types are JOIN=0x01, JOIN_ACK=0x02, LEAVE=0x03, HEARTBEAT=0x04, ACK=0x10, CHAT=0x20. Confirm any unspecified fields and the CRC variant against `v0.2-design` before merging.

## Build (Linux / WSL Ubuntu)
```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic peer.cpp src/protocol/header.cpp -o peer
```

Do not use a prebuilt executable from another ZIP; build from source.

## Four-peer local test
Open four terminals in the extracted directory. Build once, then run one process per terminal:

Terminal 1:
```bash
./peer 5001 1 P1
```
Terminal 2:
```bash
./peer 5002 2 P2
```
Terminal 3:
```bash
./peer 5003 3 P3
```
Terminal 4:
```bash
./peer 5004 4 P4
```

Wait 2 seconds, then type `/peers` in each terminal. You should see the other peers. Type `hello from P1` in P1; other peers should print `P1: hello from P1`. Type `/quit` in P2; other peers should print that P2 left and remove it from `/peers`.

## Bootstrap test (local)
Stop P4, then start it with broadcast disabled and bootstrap directly to P1's actual listen port:
```bash
./peer 5004 4 P4 --bootstrap 127.0.0.1 5001 --no-broadcast
```
P4 should learn P1's peer list from P1. Since broadcast is disabled, this test specifically exercises bootstrap.

## LAN test
On each computer, allow UDP inbound/outbound on the peer's chosen port and UDP 5000 (discovery). Start peers on unique ports, for example `./peer 5001 1 P1`. If broadcast is blocked, use `./peer 5004 4 P4 --bootstrap <peer-LAN-IP> 5001 --no-broadcast`. All machines must be on a reachable network; guest Wi-Fi/client isolation can block peer traffic.

## Recent fixes
- Duplicate JOIN / peer-list messages no longer overwrite the first endpoint learned for a peer's current membership lifetime.
- Heartbeats refresh liveness only; they do not replace a stored IP.
- A join log is printed only when a peer is first inserted. LEAVE or timeout removes the entry, allowing a genuine rejoin to establish a new endpoint.

## Reliability and history status
- CHAT packets are ACKed using the header `ack` field and retransmitted every 300 ms, up to 8 retries. ACK matching includes peer ID, stream ID, and sequence.
- CHAT sequence numbers are separate from control-packet sequence numbers. Receivers buffer out-of-order CHAT packets and print contiguous messages in sequence order; duplicates below the next expected sequence are not displayed again.
- Sent and ordered-received messages are appended to `chat_history_P<ID>.txt`. Use `/history` or `/history 10` to show recent entries. The history file is stored in the current working directory.
- Basic local bootstrap/chat smoke testing was reported earlier, but packet-loss reliability, full 50-message ordering, measured latency, and LAN behavior still require acceptance tests. See `tests/acceptance-checklist.md`.

## What this does not yet prove
- US-08 and US-05 have implementation work present, but acceptance under confirmed 10% packet loss has not been performed; do not claim them passed until the checklist is run.
- Automatic unique peer-ID assignment.
- Compatibility of the CRC variant with the frozen v0.2 spec until confirmed.

## Header smoke test
```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic tests/header_test.cpp src/protocol/header.cpp -o header_test
./header_test
```
The test checks the required message type codes, flags, stream_id, seq, ack, payload_len offsets, packet round-trip, and corruption detection. See `tests/acceptance-checklist.md` for runtime acceptance procedures.

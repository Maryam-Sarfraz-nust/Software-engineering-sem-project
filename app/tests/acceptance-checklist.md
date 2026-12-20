# PeerLink Sprint 3 acceptance checklist

Run from the project root on Ubuntu/WSL. Record measured values and do not mark a requirement passed based only on compilation.

## Build and header

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic peer.cpp src/protocol/header.cpp -o peer
g++ -std=c++17 -Wall -Wextra -Wpedantic tests/header_test.cpp src/protocol/header.cpp -o header_test
./header_test
```

Expected header-test output: `header tests passed`.

## Four-peer local functional test

Start four separate terminal sessions in this directory:

```bash
./peer 5001 1 P1
./peer 5002 2 P2
./peer 5003 3 P3
./peer 5004 4 P4
```

After startup, run `/peers` in every terminal. Check peer list consistency, send messages from each peer, and ensure each active peer prints each message once. Type `/history` on each peer and confirm incoming/outgoing messages are present. Stop one peer with `/quit` and confirm the others remove it. For crash detection, kill a peer without `/quit` and measure removal time.

## US-01 discovery timing

Keep P1-P3 running. Start a fresh P4 with a stopwatch running immediately before Enter:

```bash
./peer 5004 4 P4 --bootstrap 127.0.0.1 5001 --no-broadcast
```

Stop timing when `/peers` shows all three existing peers. Repeat at least five times and record each result. Acceptance target: every required run discovers all peers within 2 seconds. Also test LAN discovery on separate computers; loopback testing is not a LAN test.

## US-07 chat latency

With all peers already discovered, send a short message and measure send-to-display latency on a receiving peer. Repeat at least 20 times. Record the maximum and median. Acceptance target: delivery within 500 ms under the team's specified normal-network conditions.

## US-05 / US-08 packet-loss test

On Linux/WSL, packet-loss injection may require `sudo` and a supported `tc` qdisc. Only apply this to a dedicated test interface; do not alter a production network. First inspect interfaces with `ip link`. On a dedicated test interface, a loss profile can be configured with `tc qdisc add dev <interface> root netem loss 10%`; remove it afterwards with `sudo tc qdisc del dev <interface> root`. WSL virtual networking may not expose a suitable interface or affect localhost traffic, so verify that loss is actually applied before treating the test as valid.

Send 50 numbered messages from one peer while all recipients are connected. Save sender/receiver output and verify each receiver sees all 50 in ascending order, with no duplicate displayed messages. Repeat multiple times under confirmed 10% packet loss. Also test ACK loss and verify retransmissions eventually stop after ACK or retry exhaustion. Record failures; do not infer success from a single clean-network run.

## Protocol freeze check

Compare `src/protocol/header.hpp`, `src/protocol/header.cpp`, packet type values, JOIN/JOIN_ACK payload encoding, and CRC parameters against the actual frozen `v0.2-design` file from the repository. `docs/05-protocol-specification.md` in this ZIP is explicitly a candidate and is not proof that all unspecified wire-format details match the frozen file.

# PeerLink wire format — integration candidate using frozen-layout facts

This candidate uses the field offsets and packet type codes reported by the team. The full frozen file was not available in this workspace, so verify any unspecified field widths and the CRC variant against `v0.2-design` before merge.

All multibyte integers are big-endian.

| Offset | Bytes | Field |
|---:|---:|---|
| 0 | 2 | magic `0x504C` |
| 2 | 1 | version (`1`) |
| 3 | 1 | packet type |
| 4 | 2 | flags |
| 6 | 4 | sender peer ID |
| 10 | 2 | stream ID |
| 12 | 4 | sequence number (`seq`) |
| 16 | 4 | acknowledgement (`ack`) |
| 20 | 2 | payload length |
| 22 | 4 | CRC-32 field |

The implementation currently computes CRC-32/ISO-HDLC (reflected polynomial `0xEDB88320`, init/xorout `0xFFFFFFFF`) over header plus payload with bytes 22–25 zeroed. **Confirm this CRC variant against the frozen specification.**

## Packet types in this candidate

- `0x01 JOIN`: listen port u16, name length u16, UTF-8 name.
- `0x02 JOIN_ACK`: peer count u16 followed by entries: peer ID u32, port u16, IPv4 u32, name length u16, UTF-8 name.
- `0x03 LEAVE`: empty.
- `0x04 HEARTBEAT`: empty.
- `0x10 ACK`: empty payload; `ack` field carries the acknowledged packet sequence.
- `0x20 CHAT`: UTF-8 message; the sender retransmits until ACK or retry exhaustion.
- The peer list is carried in `JOIN_ACK`; there is no separate `PEER_LIST` packet type.

Membership fixes: peer-list entries for the sender are reconciled with that packet's observed UDP source endpoint, so a stale advertised IP does not persist for that sender. Other peers retain their first learned endpoint until they are removed and rejoin. Join logs are emitted only for a newly inserted peer.

Basic CHAT ACKs, retransmission, and duplicate-display suppression are implemented. They have only been smoke-tested without packet loss; acceptance testing under packet loss and ordered exactly-once delivery (US-08) remain unverified.
- `0x30 CHUNK_STORE`: file_id (u16 len + UTF-8), chunk_index u32, chunk_id (u16 len + UTF-8), data_len u32, raw bytes.
- `0x31 CHUNK_STORED`: chunk_id (u16 len + UTF-8), status u8 (`0` = OK).
- `0x32 INDEX_SYNC`: file_count u16 followed by entries (`file_id`, `file_name`, `total_size` u64, `chunk_count` u16, and each chunk's `chunk_id`, `chunk_index` u32, `holder_peer_ids`).
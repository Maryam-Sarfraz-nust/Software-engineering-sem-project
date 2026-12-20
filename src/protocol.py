"""
PeerLink Wire Protocol v1 — Framing, Codec & CRC32 Checksum
Implements docs/05-protocol-specification.md
"""

import struct
import time
import zlib
from dataclasses import dataclass

# Protocol Constants
PROTOCOL_VERSION = 0x01
HEADER_SIZE = 24
MAX_DATAGRAM_SIZE = 1400
MAX_PAYLOAD_SIZE = MAX_DATAGRAM_SIZE - HEADER_SIZE  # 1376 bytes

# Message Types (Section 3)
MSG_JOIN = 0x01
MSG_JOIN_ACK = 0x02
MSG_LEAVE = 0x03
MSG_HEARTBEAT = 0x04
MSG_ACK = 0x05
MSG_CHAT = 0x06
MSG_INDEX_SYNC = 0x07
MSG_CHUNK_STORE = 0x08
MSG_CHUNK_REQUEST = 0x09
MSG_CHUNK_DATA = 0x0A
MSG_CHUNK_NACK = 0x0B

# Header Flags (Bitmask)
FLAG_NONE = 0x00
FLAG_ACK_REQ = 0x01
FLAG_IS_RETX = 0x02
FLAG_BCAST = 0x04

# Reliability Constants (Section 4)
RTO_INIT_MS = 250.0
RTO_MIN_MS = 100.0
RTO_MAX_MS = 1500.0
MAX_RETRIES = 5
WINDOW_SIZE = 8
DEDUP_CACHE_SIZE = 256
HEARTBEAT_INTERVAL_MS = 1000
PEER_DEAD_TIMEOUT_MS = 3000

# Network Byte Order (Big-Endian) 24-byte header:
# Version(B), MsgType(B), Flags(B), Reserved(B),
# SenderID(I), SeqNum(I), AckNum(I),
# PayloadLen(H), Checksum(H), Timestamp(I)
HEADER_FORMAT = "!BBBBIIIHHI"


def now_ms() -> int:
    """Return sender monotonic clock modulo 2^32 in milliseconds."""
    return int(time.monotonic() * 1000) & 0xFFFFFFFF


def compute_checksum(data: bytes) -> int:
    """Compute CRC32 and return the 16-bit masked checksum for the wire header."""
    return zlib.crc32(data) & 0xFFFF


@dataclass
class Packet:
    msg_type: int
    sender_id: int
    seq_num: int = 0
    ack_num: int = 0
    flags: int = FLAG_NONE
    payload: bytes = b""
    version: int = PROTOCOL_VERSION
    reserved: int = 0x00
    checksum: int = 0
    timestamp: int = 0

    def pack(self) -> bytes:
        """Serialize Packet into Big-Endian wire bytes with computed checksum."""
        if len(self.payload) > MAX_PAYLOAD_SIZE:
            raise ValueError(
                f"Payload size {len(self.payload)} exceeds MAX_PAYLOAD_SIZE ({MAX_PAYLOAD_SIZE})"
            )

        ts = self.timestamp if self.timestamp != 0 else now_ms()
        header_zero_crc = struct.pack(
            HEADER_FORMAT,
            self.version,
            self.msg_type,
            self.flags,
            self.reserved,
            self.sender_id & 0xFFFFFFFF,
            self.seq_num & 0xFFFFFFFF,
            self.ack_num & 0xFFFFFFFF,
            len(self.payload),
            0,  # Checksum zeroed during calculation
            ts,
        )
        crc = compute_checksum(header_zero_crc + self.payload)
        header = struct.pack(
            HEADER_FORMAT,
            self.version,
            self.msg_type,
            self.flags,
            self.reserved,
            self.sender_id & 0xFFFFFFFF,
            self.seq_num & 0xFFFFFFFF,
            self.ack_num & 0xFFFFFFFF,
            len(self.payload),
            crc,
            ts,
        )
        self.checksum = crc
        self.timestamp = ts
        return header + self.payload

    @classmethod
    def unpack(cls, raw: bytes) -> "Packet":
        """
        Deserialize raw bytes into a Packet.
        Raises ValueError on truncated frames, unknown version, or bad checksum.
        """
        if len(raw) < HEADER_SIZE:
            raise ValueError(f"Packet too short: {len(raw)} < {HEADER_SIZE}")

        (
            version,
            msg_type,
            flags,
            reserved,
            sender_id,
            seq_num,
            ack_num,
            payload_len,
            checksum,
            timestamp,
        ) = struct.unpack(HEADER_FORMAT, raw[:HEADER_SIZE])

        if version != PROTOCOL_VERSION:
            raise ValueError(f"Unsupported protocol version: {version:#x}")

        if len(raw) != HEADER_SIZE + payload_len:
            raise ValueError(
                f"Length mismatch: expected {HEADER_SIZE + payload_len}, got {len(raw)}"
            )

        payload = raw[HEADER_SIZE:]

        # Verify checksum with checksum field zeroed
        header_zero_crc = struct.pack(
            HEADER_FORMAT,
            version,
            msg_type,
            flags,
            reserved,
            sender_id,
            seq_num,
            ack_num,
            payload_len,
            0,
            timestamp,
        )
        expected_crc = compute_checksum(header_zero_crc + payload)
        if checksum != expected_crc:
            raise ValueError(
                f"Checksum mismatch: expected {expected_crc:#06x}, got {checksum:#06x}"
            )

        return cls(
            msg_type=msg_type,
            sender_id=sender_id,
            seq_num=seq_num,
            ack_num=ack_num,
            flags=flags,
            payload=payload,
            version=version,
            reserved=reserved,
            checksum=checksum,
            timestamp=timestamp,
        )


def make_ack(sender_id: int, ack_num: int, acked_msg_type: int, status: int = 0x00) -> Packet:
    """Helper to build a 0x05 ACK packet."""
    payload = struct.pack("!BB", acked_msg_type, status)
    return Packet(
        msg_type=MSG_ACK,
        sender_id=sender_id,
        seq_num=0,
        ack_num=ack_num,
        flags=FLAG_NONE,
        payload=payload,
    )

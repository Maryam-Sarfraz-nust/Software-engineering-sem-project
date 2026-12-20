"""
Unit & Simulation Tests for US-05 (TC-06) and US-06 (TC-07)
Tests ReliableChannel over a fake lossy/corrupting/duplicating network.
"""

import os
import random
import sys
import time
import unittest

# Allow importing from src/
sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "src")))

from protocol import FLAG_ACK_REQ, MSG_CHAT, Packet
from reliable_channel import ReliableChannel


class FakeLossyNetwork:
    """In-memory UDP proxy with configurable drop, duplication, and corruption rates."""

    def __init__(
        self,
        drop_rate: float = 0.0,
        dup_rate: float = 0.0,
        corrupt_rate: float = 0.0,
        seed: int = 42,
    ) -> None:
        self.drop_rate = drop_rate
        self.dup_rate = dup_rate
        self.corrupt_rate = corrupt_rate
        self.rng = random.Random(seed)
        self.endpoints = {}

    def register(self, addr, channel: ReliableChannel) -> None:
        self.endpoints[addr] = channel

    def make_sender(self, src_addr):
        def send_raw(raw: bytes, dst_addr) -> None:
            dst = self.endpoints.get(dst_addr)
            if dst is None:
                return

            # Simulated packet loss
            if self.rng.random() < self.drop_rate:
                return

            # Simulated bit-flip corruption
            if self.rng.random() < self.corrupt_rate:
                ba = bytearray(raw)
                ba[-1] ^= 0xFF
                dst.handle_raw_datagram(bytes(ba), src_addr)
                return

            # Normal delivery
            dst.handle_raw_datagram(raw, src_addr)

            # Simulated packet duplication
            if self.rng.random() < self.dup_rate:
                dst.handle_raw_datagram(raw, src_addr)

        return send_raw


class TestReliableTransport(unittest.TestCase):
    def test_tc06_reliable_delivery_under_10_percent_loss(self) -> None:
        """TC-06: Deliver 1,000 packets reliably under 10% simulated UDP packet loss."""
        net = FakeLossyNetwork(drop_rate=0.10, seed=101)
        addr_a = ("127.0.0.1", 5001)
        addr_b = ("127.0.0.1", 5002)

        received_payloads = []

        ch_a = ReliableChannel(
            local_peer_id=1,
            send_raw=net.make_sender(addr_a),
            on_deliver=lambda pkt, addr: None,
        )
        ch_b = ReliableChannel(
            local_peer_id=2,
            send_raw=net.make_sender(addr_b),
            on_deliver=lambda pkt, addr: received_payloads.append(pkt.payload.decode()),
        )

        net.register(addr_a, ch_a)
        net.register(addr_b, ch_b)

        total_msgs = 1000
        sent_idx = 0
        deadline = time.monotonic() + 30.0

        while len(received_payloads) < total_msgs and time.monotonic() < deadline:
            while sent_idx < total_msgs:
                pkt = Packet(
                    msg_type=MSG_CHAT,
                    sender_id=1,
                    flags=FLAG_ACK_REQ,
                    payload=f"msg-{sent_idx}".encode(),
                )
                if ch_a.send_reliable(pkt, addr_b) is None:
                    break  # SendWindow full, wait for ACKs or timeouts
                sent_idx += 1

            ch_a.tick()
            time.sleep(0.005)

        expected = [f"msg-{i}" for i in range(total_msgs)]
        self.assertEqual(received_payloads, expected)
        self.assertGreater(ch_a.stats["retransmissions"], 0)

    def test_tc07_crc_corruption_and_duplicate_filtering(self) -> None:
        """TC-07: Corrupted packets are silently dropped; duplicates are re-ACKed and ignored."""
        net = FakeLossyNetwork(drop_rate=0.0, dup_rate=0.0, corrupt_rate=0.0, seed=7)
        addr_a = ("127.0.0.1", 6001)
        addr_b = ("127.0.0.1", 6002)

        delivered = []
        acks_seen = []

        def capture_send_b(raw: bytes, dst_addr):
            acks_seen.append(raw)
            net.make_sender(addr_b)(raw, dst_addr)

        ch_a = ReliableChannel(
            local_peer_id=1,
            send_raw=net.make_sender(addr_a),
            on_deliver=lambda pkt, addr: None,
        )
        ch_b = ReliableChannel(
            local_peer_id=2,
            send_raw=capture_send_b,
            on_deliver=lambda pkt, addr: delivered.append(pkt.payload.decode()),
        )

        net.register(addr_a, ch_a)
        net.register(addr_b, ch_b)

        # 1. Valid packet
        pkt = Packet(msg_type=MSG_CHAT, sender_id=1, seq_num=1, flags=FLAG_ACK_REQ, payload=b"hello")
        raw_valid = pkt.pack()
        ch_b.handle_raw_datagram(raw_valid, addr_a)
        self.assertEqual(delivered, ["hello"])
        self.assertEqual(len(acks_seen), 1)

        # 2. Duplicate of the exact same packet -> re-ACKed, NOT delivered again
        ch_b.handle_raw_datagram(raw_valid, addr_a)
        self.assertEqual(delivered, ["hello"])
        self.assertEqual(ch_b.stats["duplicates_dropped"], 1)
        self.assertEqual(len(acks_seen), 2)

        # 3. Corrupted packet (bit flip in payload) -> silently dropped, NOT ACKed
        bad = bytearray(raw_valid)
        bad[-1] ^= 0xFF
        ch_b.handle_raw_datagram(bytes(bad), addr_a)
        self.assertEqual(delivered, ["hello"])
        self.assertEqual(ch_b.stats["corrupted_dropped"], 1)
        self.assertEqual(len(acks_seen), 2)


if __name__ == "__main__":
    unittest.main()

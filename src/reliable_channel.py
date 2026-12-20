"""
PeerLink Reliable UDP Channel (US-05 & US-06)
Implements Selective Repeat (SendWindow / RecvWindow), Adaptive RTO (Karn's algorithm),
retry limits, CRC-validated unpacking, and duplicate detection.
"""

from collections import OrderedDict
from dataclasses import dataclass, field
import threading
import time
from typing import Callable, Dict, List, Optional, Tuple

from protocol import (
    DEDUP_CACHE_SIZE,
    FLAG_ACK_REQ,
    FLAG_IS_RETX,
    MAX_RETRIES,
    MSG_ACK,
    RTO_INIT_MS,
    RTO_MAX_MS,
    RTO_MIN_MS,
    WINDOW_SIZE,
    Packet,
    make_ack,
)


@dataclass
class InFlightEntry:
    packet: Packet
    addr: Tuple[str, int]
    first_sent_ms: float
    last_sent_ms: float
    retries: int = 0
    rto_ms: float = RTO_INIT_MS


class AdaptiveRTO:
    """EWMA RTT estimator with Karn's algorithm and exponential backoff."""

    def __init__(
        self,
        init_ms: float = RTO_INIT_MS,
        min_ms: float = RTO_MIN_MS,
        max_ms: float = RTO_MAX_MS,
    ) -> None:
        self.srtt_ms: Optional[float] = None
        self.rto_ms: float = init_ms
        self.min_ms = min_ms
        self.max_ms = max_ms

    def update(self, rtt_sample_ms: float) -> float:
        """Update SRTT and RTO on a non-retransmitted ACK (Karn's algorithm)."""
        if self.srtt_ms is None:
            self.srtt_ms = rtt_sample_ms
        else:
            self.srtt_ms = 0.875 * self.srtt_ms + 0.125 * rtt_sample_ms
        self.rto_ms = max(self.min_ms, min(self.max_ms, 2.0 * self.srtt_ms))
        return self.rto_ms

    def backoff(self) -> float:
        """Exponential backoff on timeout."""
        self.rto_ms = min(self.rto_ms * 2.0, self.max_ms)
        return self.rto_ms


class SendWindow:
    """Selective-Repeat sliding send window per peer."""

    def __init__(self, window_size: int = WINDOW_SIZE, max_retries: int = MAX_RETRIES) -> None:
        self.window_size = window_size
        self.max_retries = max_retries
        self.base_seq = 1
        self.next_seq = 1
        self.in_flight: Dict[int, InFlightEntry] = {}
        self.rto_calc = AdaptiveRTO()

    def can_send(self) -> bool:
        return len(self.in_flight) < self.window_size

    def allocate_seq(self) -> int:
        seq = self.next_seq
        self.next_seq += 1
        return seq

    def add(self, packet: Packet, addr: Tuple[str, int], now_ms: float) -> None:
        self.in_flight[packet.seq_num] = InFlightEntry(
            packet=packet,
            addr=addr,
            first_sent_ms=now_ms,
            last_sent_ms=now_ms,
            retries=0,
            rto_ms=self.rto_calc.rto_ms,
        )

    def ack(self, ack_num: int, now_ms: float) -> bool:
        """Mark seq acknowledged; returns True if it was currently in-flight."""
        entry = self.in_flight.pop(ack_num, None)
        if entry is None:
            return False
        # Karn's algorithm: only update SRTT for non-retransmitted packets
        if entry.retries == 0:
            rtt_sample = max(0.0, now_ms - entry.first_sent_ms)
            self.rto_calc.update(rtt_sample)
        while self.base_seq < self.next_seq and self.base_seq not in self.in_flight:
            self.base_seq += 1
        return True

    def poll_timeouts(self, now_ms: float) -> Tuple[List[InFlightEntry], List[InFlightEntry]]:
        """
        Return (to_retransmit, permanently_failed).
        """
        to_retx: List[InFlightEntry] = []
        failed: List[InFlightEntry] = []

        for seq, entry in list(self.in_flight.items()):
            if now_ms - entry.last_sent_ms >= entry.rto_ms:
                if entry.retries >= self.max_retries:
                    failed.append(self.in_flight.pop(seq))
                else:
                    entry.retries += 1
                    entry.last_sent_ms = now_ms
                    entry.rto_ms = self.rto_calc.backoff()
                    entry.packet.flags |= FLAG_IS_RETX
                    to_retx.append(entry)

        return to_retx, failed


class RecvWindow:
    """Selective-Repeat receive buffer with bounded duplicate cache (US-06)."""

    def __init__(self, cache_size: int = DEDUP_CACHE_SIZE) -> None:
        self.expected_seq = 1
        self.buffer: Dict[int, Packet] = {}
        self.cache_size = cache_size
        self.seen: OrderedDict[int, bool] = OrderedDict()

    def is_duplicate(self, seq_num: int) -> bool:
        return seq_num in self.seen

    def record_seen(self, seq_num: int) -> None:
        self.seen[seq_num] = True
        self.seen.move_to_end(seq_num)
        while len(self.seen) > self.cache_size:
            self.seen.popitem(last=False)

    def receive(self, packet: Packet) -> Tuple[bool, List[Packet]]:
        """
        Process an incoming reliable packet.
        Returns (is_duplicate, newly_deliverable_in_order_packets).
        """
        seq = packet.seq_num
        if seq == 0:
            return False, [packet]

        if self.is_duplicate(seq) or seq < self.expected_seq:
            return True, []

        self.record_seen(seq)
        if seq == self.expected_seq:
            delivered = [packet]
            self.expected_seq += 1
            while self.expected_seq in self.buffer:
                delivered.append(self.buffer.pop(self.expected_seq))
                self.expected_seq += 1
            return False, delivered

        # Out-of-order future packet: buffer for Selective Repeat
        if seq not in self.buffer:
            self.buffer[seq] = packet
        return False, []


class ReliableChannel:
    """
    Per-peer reliable transport layer over raw UDP send/recv callbacks.
    Handles US-05 (Selective Repeat, Adaptive RTO, Retries) and
    US-06 (CRC check on unpack, duplicate filtering + re-ACK).
    """

    def __init__(
        self,
        local_peer_id: int,
        send_raw: Callable[[bytes, Tuple[str, int]], None],
        on_deliver: Callable[[Packet, Tuple[str, int]], None],
        window_size: int = WINDOW_SIZE,
        max_retries: int = MAX_RETRIES,
    ) -> None:
        self.local_peer_id = local_peer_id
        self.send_raw = send_raw
        self.on_deliver = on_deliver
        self.window_size = window_size
        self.max_retries = max_retries

        self._lock = threading.RLock()
        self.send_windows: Dict[Tuple[str, int], SendWindow] = {}
        self.recv_windows: Dict[int, RecvWindow] = {}

        # Metrics for TC-06 / TC-07 verification
        self.stats = {
            "sent": 0,
            "retransmissions": 0,
            "acks_received": 0,
            "corrupted_dropped": 0,
            "duplicates_dropped": 0,
            "delivered": 0,
            "failed": 0,
        }

    def _get_send_window(self, addr: Tuple[str, int]) -> SendWindow:
        if addr not in self.send_windows:
            self.send_windows[addr] = SendWindow(self.window_size, self.max_retries)
        return self.send_windows[addr]

    def _get_recv_window(self, sender_id: int) -> RecvWindow:
        if sender_id not in self.recv_windows:
            self.recv_windows[sender_id] = RecvWindow()
        return self.recv_windows[sender_id]

    def send_reliable(self, packet: Packet, addr: Tuple[str, int]) -> Optional[int]:
        """Assign SeqNum, buffer in SendWindow, and transmit. Returns SeqNum or None if window full."""
        with self._lock:
            win = self._get_send_window(addr)
            if not win.can_send():
                return None
            packet.flags |= FLAG_ACK_REQ
            packet.seq_num = win.allocate_seq()
            raw = packet.pack()
            now_ms = time.monotonic() * 1000.0
            win.add(packet, addr, now_ms)
            self.stats["sent"] += 1
            self.send_raw(raw, addr)
            return packet.seq_num

    def handle_raw_datagram(self, raw: bytes, addr: Tuple[str, int]) -> None:
        """
        Validate CRC/framing (US-06), process ACKs, filter duplicates,
        re-ACK duplicates, and deliver ordered payloads.
        """
        try:
            pkt = Packet.unpack(raw)
        except ValueError:
            # Corrupted CRC, truncated frame, or unknown version -> silently drop (US-06)
            with self._lock:
                self.stats["corrupted_dropped"] += 1
            return

        now_ms = time.monotonic() * 1000.0

        # Handle incoming ACK
        if pkt.msg_type == MSG_ACK:
            with self._lock:
                win = self._get_send_window(addr)
                if win.ack(pkt.ack_num, now_ms):
                    self.stats["acks_received"] += 1
            return

        # Re-ACK any packet with ACK_REQ set (even if duplicate)
        if pkt.flags & FLAG_ACK_REQ:
            ack_pkt = make_ack(self.local_peer_id, pkt.seq_num, pkt.msg_type)
            self.send_raw(ack_pkt.pack(), addr)

            with self._lock:
                rwin = self._get_recv_window(pkt.sender_id)
                is_dup, to_deliver = rwin.receive(pkt)
                if is_dup:
                    self.stats["duplicates_dropped"] += 1
                    return
                self.stats["delivered"] += len(to_deliver)

            for delivered_pkt in to_deliver:
                self.on_deliver(delivered_pkt, addr)
        else:
            # Unreliable control packet (e.g., HEARTBEAT)
            with self._lock:
                self.stats["delivered"] += 1
            self.on_deliver(pkt, addr)

    def tick(self) -> List[InFlightEntry]:
        """Check RTO timers across all SendWindows and retransmit expired packets."""
        now_ms = time.monotonic() * 1000.0
        all_failed: List[InFlightEntry] = []

        with self._lock:
            for win in self.send_windows.values():
                to_retx, failed = win.poll_timeouts(now_ms)
                for entry in to_retx:
                    self.stats["retransmissions"] += 1
                    self.send_raw(entry.packet.pack(), entry.addr)
                if failed:
                    self.stats["failed"] += len(failed)
                    all_failed.extend(failed)

        return all_failed

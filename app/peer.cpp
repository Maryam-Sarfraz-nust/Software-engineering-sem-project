#include "src/protocol/header.hpp"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <random>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

using namespace peerlink;
using Clock = std::chrono::steady_clock;
constexpr std::uint16_t DISCOVERY_PORT = 5000;
constexpr auto HEARTBEAT_INTERVAL = std::chrono::milliseconds(500);
constexpr auto PEER_TIMEOUT = std::chrono::milliseconds(2200);
struct Peer { std::uint32_t id{}; std::string ip; std::uint16_t port{}; std::string name; Clock::time_point last_seen{Clock::now()}; };
static std::map<std::uint32_t, Peer> peers;
static int peer_sock = -1, discovery_sock = -1;
static std::uint32_t self_id = 0, sequence_no = 1, chat_sequence_no = 1;
struct PendingPacket {
    std::uint32_t peer_id{};
    sockaddr_in target{};
    std::vector<std::uint8_t> bytes;
    Clock::time_point last_sent{Clock::now()};
    unsigned retries{};
};
using PendingKey = std::tuple<std::uint32_t, std::uint16_t, std::uint32_t>;
static std::map<PendingKey, PendingPacket> pending_packets;
static std::map<std::pair<std::uint32_t, std::uint16_t>, std::uint32_t> next_expected_chat;
static std::map<std::pair<std::uint32_t, std::uint16_t>, std::map<std::uint32_t, std::string>> buffered_chats;
static std::string history_file;
static void append_history(const std::string& direction, std::uint32_t peer_id, const std::string& message) {
    std::ofstream out(history_file, std::ios::app);
    if (!out) { std::cerr << "Warning: could not write chat history to " << history_file << "\n"; return; }
    const auto now = std::chrono::system_clock::now();
    const auto stamp = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &stamp);
#else
    localtime_r(&stamp, &tm);
#endif
    out << std::put_time(&tm, "%Y-%m-%d %H:%M:%S") << " [" << direction << "] P" << peer_id << ": " << message << '\n';
}
static void show_history(std::size_t limit = 50) {
    std::ifstream in(history_file);
    if (!in) { std::cout << "No chat history yet.\n"; return; }
    std::vector<std::string> lines; std::string line;
    while (std::getline(in, line)) lines.push_back(line);
    const auto start = lines.size() > limit ? lines.size() - limit : 0;
    if (start == lines.size()) { std::cout << "No chat history yet.\n"; return; }
    std::cout << "Recent chat history (" << lines.size() - start << " messages):\n";
    for (std::size_t i = start; i < lines.size(); ++i) std::cout << lines[i] << '\n';
}
static constexpr auto RETRANSMIT_INTERVAL = std::chrono::milliseconds(300);
static constexpr unsigned MAX_RETRIES = 8;
static std::uint16_t stream_id = 0;
static std::uint16_t self_port = 0;
static std::string self_name;
static bool running = true;
static sockaddr_in make_addr(const std::string& ip, std::uint16_t port) {
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(port);
    if (inet_pton(AF_INET, ip.c_str(), &a.sin_addr) != 1) throw std::runtime_error("Invalid IPv4 address: " + ip);
    return a;
}
static std::string ip_string(const sockaddr_in& a) { char s[INET_ADDRSTRLEN]{}; inet_ntop(AF_INET, &a.sin_addr, s, sizeof(s)); return s; }
static std::uint32_t send_to(int sock, const sockaddr_in& to, Type type, const std::vector<std::uint8_t>& payload = {}) {
    Packet p; p.type = type; p.peer_id = self_id; p.stream_id = stream_id; p.sequence = sequence_no++; p.payload = payload;
    auto bytes = encode_packet(p);
    (void)sendto(sock, bytes.data(), bytes.size(), 0, reinterpret_cast<const sockaddr*>(&to), sizeof(to));
    return p.sequence;
}
static void send_ack(const sockaddr_in& to, const Packet& received) {
    Packet ack; ack.type = Type::ACK; ack.peer_id = self_id; ack.stream_id = received.stream_id;
    ack.sequence = sequence_no++; ack.ack = received.sequence;
    const auto bytes = encode_packet(ack);
    (void)sendto(peer_sock, bytes.data(), bytes.size(), 0, reinterpret_cast<const sockaddr*>(&to), sizeof(to));
}
static void send_reliable_chat(std::uint32_t peer_id, const sockaddr_in& to, const std::vector<std::uint8_t>& payload) {
    Packet p; p.type = Type::CHAT; p.peer_id = self_id; p.stream_id = stream_id; p.sequence = chat_sequence_no++; p.payload = payload;
    auto bytes = encode_packet(p);
    (void)sendto(peer_sock, bytes.data(), bytes.size(), 0, reinterpret_cast<const sockaddr*>(&to), sizeof(to));
    const PendingKey key{peer_id, p.stream_id, p.sequence};
    pending_packets[key] = PendingPacket{peer_id, to, std::move(bytes), Clock::now(), 0};
}
static bool learn(std::uint32_t id, const std::string& ip, std::uint16_t port, const std::string& name = "peer") {
    if (id == self_id || port == 0) return false;
    auto it = peers.find(id);
    if (it == peers.end()) {
        Peer p; p.id = id; p.ip = ip; p.port = port; p.name = name.empty() ? "peer" : name;
        p.last_seen = Clock::now();
        peers.emplace(id, std::move(p));
        return true;
    }
    // A duplicate JOIN or a peer-list advertisement must not replace the
    // endpoint already selected for this membership lifetime. If the peer
    // leaves/times out and rejoins, its new entry will learn the new endpoint.
    it->second.last_seen = Clock::now();
    if (!name.empty() && (it->second.name.empty() || it->second.name == "peer")) it->second.name = name;
    return false;
}
static std::vector<std::uint8_t> join_payload() {
    std::vector<std::uint8_t> p; put_u16(p, self_port); put_u16(p, static_cast<std::uint16_t>(self_name.size()));
    p.insert(p.end(), self_name.begin(), self_name.end()); return p;
}
static std::vector<std::uint8_t> peer_list_payload() {
    std::vector<std::uint8_t> p; put_u16(p, static_cast<std::uint16_t>(peers.size()));
    for (const auto& [id, peer] : peers) {
        put_u32(p, id); put_u16(p, peer.port); in_addr a{};
        if (inet_pton(AF_INET, peer.ip.c_str(), &a) != 1) a.s_addr = 0;
        put_u32(p, ntohl(a.s_addr)); put_u16(p, static_cast<std::uint16_t>(peer.name.size()));
        p.insert(p.end(), peer.name.begin(), peer.name.end());
    }
    return p;
}
static void send_join_to(const std::string& ip, std::uint16_t port) { send_to(peer_sock, make_addr(ip, port), Type::JOIN, join_payload()); }
static void broadcast_join() {
    sockaddr_in broadcast{}; broadcast.sin_family = AF_INET; broadcast.sin_port = htons(DISCOVERY_PORT);
    broadcast.sin_addr.s_addr = INADDR_BROADCAST;
    send_to(peer_sock, broadcast, Type::JOIN, join_payload());
    // Local multi-process helper: also probes the common demo range.
    for (std::uint16_t p = 5001; p <= 5010; ++p) if (p != self_port) send_join_to("127.0.0.1", p);
}
static void show_peers() {
    std::cout << "Peers (including self):\nP" << self_id << " " << "127.0.0.1:" << self_port << " (self, " << self_name << ")\n";
    for (const auto& [id, p] : peers) std::cout << "P" << id << " " << p.ip << ":" << p.port << " (" << p.name << ")\n";
}
static void handle_packet(int reply_sock, const Packet& p, const sockaddr_in& from) {
    std::size_t pos = 0; const auto ip = ip_string(from);
    if (p.peer_id == self_id) return;
    if (p.type == Type::JOIN) {
        std::uint16_t port = 0, name_len = 0;
        if (!get_u16(p.payload, pos, port) || !get_u16(p.payload, pos, name_len) || pos + name_len != p.payload.size()) return;
        std::string name(p.payload.begin() + static_cast<long>(pos), p.payload.end());
        const bool newly_joined = learn(p.peer_id, ip, port, name);
        if (newly_joined) {
            std::cout << "Peer P" << p.peer_id << " (" << name << ") joined from " << ip << ":" << port << "\n";
        }
        auto target = make_addr(ip, port);
        send_to(peer_sock, target, Type::JOIN_ACK, peer_list_payload());
    } else if (p.type == Type::JOIN_ACK) {
        std::uint16_t count = 0; if (!get_u16(p.payload, pos, count)) return;
        for (unsigned n = 0; n < count; ++n) {
            std::uint32_t id = 0, ip_num = 0; std::uint16_t port = 0, name_len = 0;
            if (!get_u32(p.payload, pos, id) || !get_u16(p.payload, pos, port) || !get_u32(p.payload, pos, ip_num) || !get_u16(p.payload, pos, name_len) || pos + name_len > p.payload.size()) return;
            in_addr a{}; a.s_addr = htonl(ip_num); char text[INET_ADDRSTRLEN]{}; inet_ntop(AF_INET, &a, text, sizeof(text));
            std::string name(p.payload.begin() + static_cast<long>(pos), p.payload.begin() + static_cast<long>(pos + name_len)); pos += name_len;
            if (id == p.peer_id) {
                // The packet source is authoritative for the sender on this membership exchange.
                const auto observed_port = ntohs(from.sin_port);
                if (learn(id, ip, observed_port, name)) {
                    // First sighting already used the observed endpoint.
                } else if (auto direct = peers.find(id); direct != peers.end()) {
                    // For the sender of this packet, prefer the actual UDP source
                    // endpoint over an inconsistent address carried in a peer list.
                    direct->second.ip = ip;
                    direct->second.port = observed_port;
                    direct->second.last_seen = Clock::now();
                }
            } else {
                learn(id, ip_num == 0 ? ip : text, port, name);
            }
        }
        learn(p.peer_id, ip, ntohs(from.sin_port));
    } else if (p.type == Type::ACK) {
        const PendingKey key{p.peer_id, p.stream_id, p.ack};
        auto it = pending_packets.find(key);
        if (it != pending_packets.end()) pending_packets.erase(it);
    } else if (p.type == Type::HEARTBEAT) {
        auto it = peers.find(p.peer_id);
        if (it != peers.end()) { it->second.last_seen = Clock::now(); }
    } else if (p.type == Type::LEAVE) {
        if (peers.erase(p.peer_id)) std::cout << "Peer P" << p.peer_id << " left\n";
    } else if (p.type == Type::CHAT) {
        // ACK every CHAT, including duplicates and out-of-order packets. Buffer
        // out-of-order packets and display only contiguous sequence numbers.
        send_ack(from, p);
        const auto stream_key = std::make_pair(p.peer_id, p.stream_id);
        auto& expected = next_expected_chat[stream_key];
        if (expected == 0) expected = 1;
        if (p.sequence >= expected) {
            std::string msg(p.payload.begin(), p.payload.end());
            buffered_chats[stream_key].emplace(p.sequence, std::move(msg));
            auto& buffer = buffered_chats[stream_key];
            while (true) {
                auto ready = buffer.find(expected);
                if (ready == buffer.end()) break;
                std::cout << "P" << p.peer_id << ": " << ready->second << "\n";
                append_history("IN", p.peer_id, ready->second);
                buffer.erase(ready);
                ++expected;
            }
        }
    }
    (void)reply_sock;
}
static void receive_from(int sock) {
    std::uint8_t buf[65535]; sockaddr_in from{}; socklen_t len = sizeof(from);
    auto n = recvfrom(sock, buf, sizeof(buf), 0, reinterpret_cast<sockaddr*>(&from), &len);
    if (n <= 0) return;
    Packet p; std::string error;
    if (!decode_packet(buf, static_cast<std::size_t>(n), p, error)) { std::cerr << "Dropped packet: " << error << "\n"; return; }
    handle_packet(sock, p, from);
}
int main(int argc, char** argv) {
    std::cout << std::unitbuf;
    if (argc < 4) {
        std::cerr << "Usage: " << argv[0] << " <listen_port> <peer_id> <name> [--bootstrap <ip> <port>] [--no-broadcast]\n"; return 2;
    }
    try {
        self_port = static_cast<std::uint16_t>(std::stoul(argv[1])); self_id = static_cast<std::uint32_t>(std::stoul(argv[2])); self_name = argv[3];
        if (self_port == 0 || self_id == 0 || self_name.size() > 200) throw std::runtime_error("port/id must be nonzero; name max 200 bytes");
        std::string bootstrap_ip; std::uint16_t bootstrap_port = 0; bool no_broadcast = false;
        for (int i = 4; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--bootstrap" && i + 2 < argc) { bootstrap_ip = argv[++i]; bootstrap_port = static_cast<std::uint16_t>(std::stoul(argv[++i])); }
            else if (arg == "--no-broadcast") no_broadcast = true;
            else throw std::runtime_error("invalid command-line arguments");
        }
        std::random_device rd; stream_id = static_cast<std::uint16_t>(rd() ^ static_cast<unsigned>(Clock::now().time_since_epoch().count()));
        peer_sock = socket(AF_INET, SOCK_DGRAM, 0); if (peer_sock < 0) throw std::runtime_error("could not create peer socket");
        int yes = 1; setsockopt(peer_sock, SOL_SOCKET, SO_BROADCAST, &yes, sizeof(yes));
        timeval timeout{0, 100000}; setsockopt(peer_sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        auto bind_addr = make_addr("0.0.0.0", self_port);
        if (bind(peer_sock, reinterpret_cast<sockaddr*>(&bind_addr), sizeof(bind_addr)) < 0) throw std::runtime_error("could not bind peer port (is it already in use?)");
        discovery_sock = socket(AF_INET, SOCK_DGRAM, 0); if (discovery_sock < 0) throw std::runtime_error("could not create discovery socket");
        setsockopt(discovery_sock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
#ifdef SO_REUSEPORT
        setsockopt(discovery_sock, SOL_SOCKET, SO_REUSEPORT, &yes, sizeof(yes));
#endif
        auto daddr = make_addr("0.0.0.0", DISCOVERY_PORT);
        if (bind(discovery_sock, reinterpret_cast<sockaddr*>(&daddr), sizeof(daddr)) < 0) {
            std::cerr << "Warning: could not bind discovery port 5000; bootstrap/local probe still works.\n"; close(discovery_sock); discovery_sock = -1;
        } else setsockopt(discovery_sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        std::cout << "PeerLink started: P" << self_id << " " << self_name << " listening on UDP " << self_port << "\n";
        history_file = "chat_history_P" + std::to_string(self_id) + ".txt";
        std::cout << "Chat history file: " << history_file << "\n";
        std::cout << "Commands: /peers, /history [count], /quit; anything else is group chat.\n";
        if (!bootstrap_ip.empty()) send_join_to(bootstrap_ip, bootstrap_port);
        if (!no_broadcast) broadcast_join();
        auto last_heartbeat = Clock::now(); auto last_join = Clock::now();
        while (running) {
            auto now = Clock::now();
            for (auto it = pending_packets.begin(); it != pending_packets.end();) {
                auto& pending = it->second;
                if (now - pending.last_sent >= RETRANSMIT_INTERVAL) {
                    if (pending.retries >= MAX_RETRIES) {
                        std::cerr << "Reliable CHAT to P" << pending.peer_id << " failed after retries\n";
                        it = pending_packets.erase(it);
                        continue;
                    }
                    (void)sendto(peer_sock, pending.bytes.data(), pending.bytes.size(), 0,
                                 reinterpret_cast<const sockaddr*>(&pending.target), sizeof(pending.target));
                    pending.last_sent = now;
                    ++pending.retries;
                }
                ++it;
            }
            if (now - last_heartbeat >= HEARTBEAT_INTERVAL) {
                for (const auto& [id, p] : peers) { (void)id; send_to(peer_sock, make_addr(p.ip, p.port), Type::HEARTBEAT); }
                last_heartbeat = now;
            }
            if (!no_broadcast && now - last_join >= std::chrono::seconds(1)) { broadcast_join(); last_join = now; }
            for (auto it = peers.begin(); it != peers.end();) {
                if (now - it->second.last_seen > PEER_TIMEOUT) { std::cout << "Peer P" << it->first << " timed out and was removed\n"; it = peers.erase(it); }
                else ++it;
            }
            fd_set fds; FD_ZERO(&fds); FD_SET(peer_sock, &fds); int maxfd = peer_sock;
            if (discovery_sock >= 0) { FD_SET(discovery_sock, &fds); if (discovery_sock > maxfd) maxfd = discovery_sock; }
            FD_SET(STDIN_FILENO, &fds); if (STDIN_FILENO > maxfd) maxfd = STDIN_FILENO;
            timeval tv{0, 100000}; int ready = select(maxfd + 1, &fds, nullptr, nullptr, &tv);
            if (ready > 0) {
                if (FD_ISSET(peer_sock, &fds)) receive_from(peer_sock);
                if (discovery_sock >= 0 && FD_ISSET(discovery_sock, &fds)) receive_from(discovery_sock);
                if (FD_ISSET(STDIN_FILENO, &fds)) {
                    std::string line; if (!std::getline(std::cin, line)) { running = false; }
                    else if (line == "/peers") show_peers();
                    else if (line == "/history") show_history();
                    else if (line.rfind("/history ", 0) == 0) {
                        try { show_history(static_cast<std::size_t>(std::stoul(line.substr(9)))); }
                        catch (...) { std::cout << "Usage: /history [count]\n"; }
                    }
                    else if (line == "/quit") {
                        for (const auto& [id, p] : peers) { (void)id; send_to(peer_sock, make_addr(p.ip, p.port), Type::LEAVE); }
                        std::this_thread::sleep_for(std::chrono::milliseconds(100)); running = false;
                    } else if (!line.empty() && line[0] == '/') std::cout << "Commands: /peers, /history [count], /quit\n";
                    else if (!line.empty()) {
                        std::vector<std::uint8_t> payload(line.begin(), line.end());
                        for (const auto& [id, p] : peers) send_reliable_chat(id, make_addr(p.ip, p.port), payload);
                        std::cout << "P" << self_id << ": " << line << "\n";
                        append_history("OUT", self_id, line);
                    }
                }
            }
        }
        if (discovery_sock >= 0) close(discovery_sock);
        close(peer_sock);
        return 0;
    } catch (const std::exception& e) { std::cerr << "Error: " << e.what() << "\n"; if (discovery_sock >= 0) close(discovery_sock); if (peer_sock >= 0) close(peer_sock); return 1; }
}

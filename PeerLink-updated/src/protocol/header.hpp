#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace peerlink {
constexpr std::uint16_t MAGIC = 0x504C;
constexpr std::uint8_t VERSION = 1;
constexpr std::size_t HEADER_SIZE = 26;

enum class Type : std::uint8_t {
    JOIN = 0x01,
    JOIN_ACK = 0x02,
    LEAVE = 0x03,
    HEARTBEAT = 0x04,
    ACK = 0x10,
    CHAT = 0x20,
    CHUNK_STORE = 0x30,
    CHUNK_STORED = 0x31,
    INDEX_SYNC = 0x32
};

struct Packet {
    Type type{};
    std::uint16_t flags{};
    std::uint32_t peer_id{};
    std::uint16_t stream_id{};
    std::uint32_t sequence{};
    std::uint32_t ack{};
    std::vector<std::uint8_t> payload;
};

std::vector<std::uint8_t> encode_packet(const Packet& packet);
bool decode_packet(const std::uint8_t* data, std::size_t size, Packet& out, std::string& error);
void put_u16(std::vector<std::uint8_t>& out, std::uint16_t value);
void put_u32(std::vector<std::uint8_t>& out, std::uint32_t value);
bool get_u16(const std::vector<std::uint8_t>& in, std::size_t& pos, std::uint16_t& value);
bool get_u32(const std::vector<std::uint8_t>& in, std::size_t& pos, std::uint32_t& value);
}

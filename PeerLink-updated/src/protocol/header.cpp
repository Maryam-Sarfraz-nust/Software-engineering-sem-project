#include "protocol/header.hpp"
#include <cstdint>
#include <vector>

namespace peerlink {

void put_u16(std::vector<std::uint8_t>& out, std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<std::uint8_t>(v & 0xFF));
}

bool get_u16(const std::vector<std::uint8_t>& in, std::size_t& off, std::uint16_t& v) {
    if (off + 2 > in.size()) return false;
    v = (static_cast<std::uint16_t>(in[off]) << 8) |
         static_cast<std::uint16_t>(in[off + 1]);
    off += 2;
    return true;
}

void put_u32(std::vector<std::uint8_t>& out, std::uint32_t v) {
    out.push_back(static_cast<std::uint8_t>((v >> 24) & 0xFF));
    out.push_back(static_cast<std::uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<std::uint8_t>(v & 0xFF));
}

bool get_u32(const std::vector<std::uint8_t>& in, std::size_t& off, std::uint32_t& v) {
    if (off + 4 > in.size()) return false;
    v = (static_cast<std::uint32_t>(in[off]) << 24) |
        (static_cast<std::uint32_t>(in[off + 1]) << 16) |
        (static_cast<std::uint32_t>(in[off + 2]) << 8) |
         static_cast<std::uint32_t>(in[off + 3]);
    off += 4;
    return true;
}

} // namespace peerlink

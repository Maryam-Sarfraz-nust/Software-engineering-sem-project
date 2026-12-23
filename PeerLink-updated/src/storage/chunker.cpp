#include "storage/chunker.hpp"
#include "protocol/header.hpp"

#include <algorithm>
#include <array>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace peerlink::storage {

namespace {

constexpr std::array<std::uint32_t, 64> K = {
    0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U,
    0x3956c25bU, 0x59f111f1U, 0x923f82a4U, 0xab1c5ed5U,
    0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U,
    0x72be5d74U, 0x80deb1feU, 0x9bdc06a7U, 0xc19bf174U,
    0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU,
    0x2de92c6fU, 0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU,
    0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U,
    0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U,
    0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU, 0x53380d13U,
    0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U,
    0xa2bfe8a1U, 0xa81a664bU, 0xc24b8b70U, 0xc76c51a3U,
    0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U,
    0x19a4c116U, 0x1e376c08U, 0x2748774cU, 0x34b0bcb5U,
    0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
    0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U,
    0x90befffaU, 0xa4506cebU, 0xbef9a3f7U, 0xc67178f2U
};

std::uint32_t rotr(std::uint32_t x, unsigned n) {
    return (x >> n) | (x << (32U - n));
}

std::string hash_bytes(const std::uint8_t* data, std::size_t len) {
    if (len != 0 && data == nullptr) {
        throw std::invalid_argument("Null data pointer");
    }

    std::array<std::uint32_t, 8> h = {
        0x6a09e667U, 0xbb67ae85U, 0x3c6ef372U, 0xa54ff53aU,
        0x510e527fU, 0x9b05688cU, 0x1f83d9abU, 0x5be0cd19U
    };

    if (len > (std::numeric_limits<std::uint64_t>::max() / 8U)) {
        throw std::length_error("Input too large for SHA-256");
    }

    std::vector<std::uint8_t> msg;
    msg.reserve(len + 72U);

    if (len != 0) {
        msg.insert(msg.end(), data, data + len);
    }

    msg.push_back(0x80U);

    while ((msg.size() % 64U) != 56U) {
        msg.push_back(0);
    }

    std::uint64_t bit_len = static_cast<std::uint64_t>(len) * 8U;

    for (int i = 7; i >= 0; --i) {
        msg.push_back(
            static_cast<std::uint8_t>(bit_len >> (i * 8))
        );
    }

    for (std::size_t offset = 0; offset < msg.size(); offset += 64U) {
        std::array<std::uint32_t, 64> w{};

        for (std::size_t i = 0; i < 16; ++i) {
            std::size_t j = offset + i * 4U;

            w[i] =
                (static_cast<std::uint32_t>(msg[j]) << 24) |
                (static_cast<std::uint32_t>(msg[j + 1]) << 16) |
                (static_cast<std::uint32_t>(msg[j + 2]) << 8) |
                static_cast<std::uint32_t>(msg[j + 3]);
        }

        for (std::size_t i = 16; i < 64; ++i) {
            std::uint32_t s0 =
                rotr(w[i - 15], 7) ^
                rotr(w[i - 15], 18) ^
                (w[i - 15] >> 3);

            std::uint32_t s1 =
                rotr(w[i - 2], 17) ^
                rotr(w[i - 2], 19) ^
                (w[i - 2] >> 10);

            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }

        std::uint32_t a = h[0];
        std::uint32_t b = h[1];
        std::uint32_t c = h[2];
        std::uint32_t d = h[3];
        std::uint32_t e = h[4];
        std::uint32_t f = h[5];
        std::uint32_t g = h[6];
        std::uint32_t hh = h[7];

        for (std::size_t i = 0; i < 64; ++i) {
            std::uint32_t s1 =
                rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);

            std::uint32_t ch =
                (e & f) ^ ((~e) & g);

            std::uint32_t temp1 =
                hh + s1 + ch + K[i] + w[i];

            std::uint32_t s0 =
                rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);

            std::uint32_t maj =
                (a & b) ^ (a & c) ^ (b & c);

            std::uint32_t temp2 = s0 + maj;

            hh = g;
            g = f;
            f = e;
            e = d + temp1;
            d = c;
            c = b;
            b = a;
            a = temp1 + temp2;
        }

        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
        h[5] += f;
        h[6] += g;
        h[7] += hh;
    }

    std::ostringstream result;

    result << std::hex << std::setfill('0');

    for (std::uint32_t value : h) {
        result << std::setw(8) << value;
    }

    return result.str();
}

void write_string(
    std::vector<std::uint8_t>& out,
    const std::string& value
) {
    if (value.size() > 65535U) {
        throw std::length_error("String too long");
    }

    peerlink::put_u16(
        out,
        static_cast<std::uint16_t>(value.size())
    );

    out.insert(out.end(), value.begin(), value.end());
}

bool read_string(
    const std::vector<std::uint8_t>& data,
    std::size_t& pos,
    std::string& value
) {
    std::uint16_t length = 0;

    if (!peerlink::get_u16(data, pos, length)) {
        return false;
    }

    if (pos > data.size() || length > data.size() - pos) {
        return false;
    }

    value.assign(
        data.begin() + pos,
        data.begin() + pos + length
    );

    pos += length;

    return true;
}

void write_u64(
    std::vector<std::uint8_t>& out,
    std::uint64_t value
) {
    peerlink::put_u32(
        out,
        static_cast<std::uint32_t>(value >> 32)
    );

    peerlink::put_u32(
        out,
        static_cast<std::uint32_t>(value)
    );
}

bool read_u64(
    const std::vector<std::uint8_t>& data,
    std::size_t& pos,
    std::uint64_t& value
) {
    std::uint32_t high = 0;
    std::uint32_t low = 0;

    if (!peerlink::get_u32(data, pos, high)) {
        return false;
    }

    if (!peerlink::get_u32(data, pos, low)) {
        return false;
    }

    value =
        (static_cast<std::uint64_t>(high) << 32) |
        low;

    return true;
}

} // anonymous namespace

std::string sha256_hex(
    const std::uint8_t* data,
    std::size_t len
) {
    return hash_bytes(data, len);
}

std::string sha256_hex(
    const std::vector<std::uint8_t>& data
) {
    return hash_bytes(data.data(), data.size());
}

FileManifest split_into_chunks(
    const std::string& file_name,
    const std::vector<std::uint8_t>& file_bytes,
    std::size_t chunk_size
) {
    if (chunk_size == 0) {
        throw std::invalid_argument("Chunk size cannot be zero");
    }

    FileManifest manifest;

    manifest.file_name = file_name;
    manifest.total_size = file_bytes.size();
    manifest.file_id = sha256_hex(file_bytes);

    for (std::size_t offset = 0;
         offset < file_bytes.size();
         offset += chunk_size) {

        if (manifest.chunks.size() >=
            std::numeric_limits<std::uint32_t>::max()) {
            throw std::length_error("Too many chunks");
        }

        Chunk chunk;

        chunk.index =
            static_cast<std::uint32_t>(manifest.chunks.size());

        std::size_t length =
            std::min(chunk_size, file_bytes.size() - offset);

        chunk.data.assign(
            file_bytes.begin() + offset,
            file_bytes.begin() + offset + length
        );

        chunk.chunk_id = sha256_hex(chunk.data);

        manifest.chunks.push_back(std::move(chunk));
    }

    return manifest;
}

std::vector<std::uint8_t> encode_file_announce(
    const FileManifest& manifest
) {
    if (manifest.chunks.size() > 65535U) {
        throw std::length_error("Too many chunks to announce");
    }

    std::vector<std::uint8_t> out;

    write_string(out, manifest.file_id);
    write_string(out, manifest.file_name);

    write_u64(out, manifest.total_size);

    peerlink::put_u16(
        out,
        static_cast<std::uint16_t>(manifest.chunks.size())
    );

    for (const auto& chunk : manifest.chunks) {
        peerlink::put_u32(out, chunk.index);
        write_string(out, chunk.chunk_id);
    }

    return out;
}

bool decode_file_announce(
    const std::vector<std::uint8_t>& payload,
    FileManifest& out
) {
    FileManifest parsed;

    std::size_t pos = 0;

    if (!read_string(payload, pos, parsed.file_id)) {
        return false;
    }

    if (!read_string(payload, pos, parsed.file_name)) {
        return false;
    }

    if (!read_u64(payload, pos, parsed.total_size)) {
        return false;
    }

    std::uint16_t chunk_count = 0;

    if (!peerlink::get_u16(payload, pos, chunk_count)) {
        return false;
    }

    for (std::uint16_t i = 0; i < chunk_count; ++i) {
        Chunk chunk;

        if (!peerlink::get_u32(payload, pos, chunk.index)) {
            return false;
        }

        if (!read_string(payload, pos, chunk.chunk_id)) {
            return false;
        }

        parsed.chunks.push_back(std::move(chunk));
    }

    if (pos != payload.size()) {
        return false;
    }

    out = std::move(parsed);

    return true;
}

} // namespace peerlink::storage

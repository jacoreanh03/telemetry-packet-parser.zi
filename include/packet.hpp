#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace tlm {

// Wire format: [0xA5 sync][id][len][payload: len bytes][crc16 hi][crc16 lo]
// The CRC covers id, len, and payload.
constexpr uint8_t kSync = 0xA5;
constexpr std::size_t kMaxPayload = 32;

struct Packet {
    uint8_t id = 0;
    uint8_t len = 0;
    std::array<uint8_t, kMaxPayload> payload{};
};

struct Stats {
    unsigned ok = 0;
    unsigned crc_errors = 0;
    unsigned length_errors = 0;
    unsigned bytes_skipped = 0;  // bytes discarded while hunting for sync
};

// Builds a packet into `out`. Returns bytes written, or 0 if the payload is too
// large or the output buffer is too small.
std::size_t encode(uint8_t id, const uint8_t* data, uint8_t len,
                   uint8_t* out, std::size_t out_cap);

// Byte-at-a-time state machine, so it works no matter how the bytes arrive.
class PacketParser {
public:
    // Returns true when this byte completed a valid packet (read it with packet()).
    bool feed(uint8_t byte);
    const Packet& packet() const { return pkt_; }
    const Stats& stats() const { return stats_; }

private:
    enum class State { Sync, Id, Len, Payload, CrcHi, CrcLo };
    State state_ = State::Sync;
    Packet pkt_{};
    Stats stats_{};
    uint8_t idx_ = 0;
    uint16_t crc_rx_ = 0;
};

}  // namespace tlm

#include "packet.hpp"

#include "crc16.hpp"

namespace tlm {

std::size_t encode(uint8_t id, const uint8_t* data, uint8_t len,
                   uint8_t* out, std::size_t out_cap) {
    if (len > kMaxPayload || out_cap < static_cast<std::size_t>(len) + 5) return 0;
    out[0] = kSync;
    out[1] = id;
    out[2] = len;
    for (uint8_t i = 0; i < len; ++i) out[3 + i] = data[i];
    const uint16_t crc = crc16(out + 1, 2u + len);
    out[3 + len] = static_cast<uint8_t>(crc >> 8);
    out[4 + len] = static_cast<uint8_t>(crc & 0xFF);
    return static_cast<std::size_t>(len) + 5;
}

bool PacketParser::feed(uint8_t b) {
    switch (state_) {
        case State::Sync:
            if (b == kSync) state_ = State::Id;
            else ++stats_.bytes_skipped;
            break;
        case State::Id:
            pkt_.id = b;
            state_ = State::Len;
            break;
        case State::Len:
            if (b > kMaxPayload) {  // impossible length: drop and hunt for next sync
                ++stats_.length_errors;
                state_ = State::Sync;
            } else {
                pkt_.len = b;
                idx_ = 0;
                state_ = (b == 0) ? State::CrcHi : State::Payload;
            }
            break;
        case State::Payload:
            pkt_.payload[idx_++] = b;
            if (idx_ == pkt_.len) state_ = State::CrcHi;
            break;
        case State::CrcHi:
            crc_rx_ = static_cast<uint16_t>(b) << 8;
            state_ = State::CrcLo;
            break;
        case State::CrcLo: {
            crc_rx_ |= b;
            state_ = State::Sync;
            uint8_t tmp[2 + kMaxPayload];
            tmp[0] = pkt_.id;
            tmp[1] = pkt_.len;
            for (uint8_t i = 0; i < pkt_.len; ++i) tmp[2 + i] = pkt_.payload[i];
            if (crc16(tmp, 2u + pkt_.len) == crc_rx_) {
                ++stats_.ok;
                return true;
            }
            ++stats_.crc_errors;  // corrupted packet: discard, keep running
            break;
        }
    }
    return false;
}

}  // namespace tlm

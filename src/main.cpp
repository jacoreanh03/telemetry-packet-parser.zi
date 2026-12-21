// Demo: a noisy byte stream arrives (as if from a UART), gets buffered in a
// fixed-size ring buffer, and is decoded into validated packets.
#include <cstdio>

#include "packet.hpp"
#include "ring_buffer.hpp"

int main() {
    tlm::RingBuffer<uint8_t, 256> rx;
    uint8_t frame[tlm::kMaxPayload + 5];

    auto send = [&](const uint8_t* bytes, std::size_t n) {
        for (std::size_t i = 0; i < n; ++i) rx.push(bytes[i]);
    };

    const uint8_t noise[] = {0x00, 0x13, 0x7F};   // line noise before the first packet
    send(noise, sizeof noise);

    const uint8_t temp[] = {0x01, 0x2C};          // sensor id 1, reading 300
    send(frame, tlm::encode(1, temp, sizeof temp, frame, sizeof frame));

    const uint8_t volt[] = {0x0C, 0x80};          // sensor id 2, reading 3200
    std::size_t n = tlm::encode(2, volt, sizeof volt, frame, sizeof frame);
    frame[3] ^= 0x01;                             // flip one bit: simulate corruption
    send(frame, n);

    const uint8_t gyro[] = {0x00, 0x0A, 0x00, 0x14};
    send(frame, tlm::encode(3, gyro, sizeof gyro, frame, sizeof frame));

    tlm::PacketParser parser;
    uint8_t b;
    while (rx.pop(b)) {
        if (parser.feed(b)) {
            const tlm::Packet& p = parser.packet();
            std::printf("packet id=%u len=%u payload=", p.id, p.len);
            for (uint8_t i = 0; i < p.len; ++i) std::printf("%02X", p.payload[i]);
            std::printf("\n");
        }
    }
    const tlm::Stats& s = parser.stats();
    std::printf("ok=%u crc_errors=%u length_errors=%u bytes_skipped=%u\n",
                s.ok, s.crc_errors, s.length_errors, s.bytes_skipped);
    return 0;
}

#include <cstdio>
#include <cstring>

#include "crc16.hpp"
#include "packet.hpp"
#include "ring_buffer.hpp"

static int g_failed = 0;
#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);      \
            ++g_failed;                                                      \
        }                                                                    \
    } while (0)

static unsigned feed_all(tlm::PacketParser& p, const uint8_t* d, std::size_t n) {
    unsigned got = 0;
    for (std::size_t i = 0; i < n; ++i) got += p.feed(d[i]) ? 1u : 0u;
    return got;
}

static void test_crc_known_vector() {
    const uint8_t s[] = {'1','2','3','4','5','6','7','8','9'};
    CHECK(tlm::crc16(s, sizeof s) == 0x29B1);
}

static void test_ring_buffer_fifo_and_wrap() {
    tlm::RingBuffer<int, 3> rb;
    CHECK(rb.empty());
    CHECK(rb.push(1)); CHECK(rb.push(2)); CHECK(rb.push(3));
    CHECK(rb.full());
    CHECK(!rb.push(4));              // full: rejected, nothing overwritten
    int v = 0;
    CHECK(rb.pop(v) && v == 1);
    CHECK(rb.push(4));               // forces wrap-around
    CHECK(rb.pop(v) && v == 2);
    CHECK(rb.pop(v) && v == 3);
    CHECK(rb.pop(v) && v == 4);
    CHECK(!rb.pop(v));               // empty
}

static void test_roundtrip() {
    const uint8_t data[] = {1, 2, 3, 4};
    uint8_t buf[40];
    std::size_t n = tlm::encode(7, data, 4, buf, sizeof buf);
    CHECK(n == 9);
    tlm::PacketParser p;
    CHECK(feed_all(p, buf, n) == 1);
    CHECK(p.packet().id == 7 && p.packet().len == 4);
    CHECK(std::memcmp(p.packet().payload.data(), data, 4) == 0);
    CHECK(p.stats().ok == 1 && p.stats().crc_errors == 0);
}

static void test_zero_length_payload() {
    uint8_t buf[8];
    std::size_t n = tlm::encode(9, nullptr, 0, buf, sizeof buf);
    tlm::PacketParser p;
    CHECK(n == 5 && feed_all(p, buf, n) == 1 && p.packet().len == 0);
}

static void test_garbage_then_two_packets() {
    const uint8_t garbage[] = {0x00, 0x11, 0x22};
    uint8_t a[16], b[16];
    const uint8_t d1[] = {0xAA}, d2[] = {0xBB, 0xCC};
    std::size_t na = tlm::encode(1, d1, 1, a, sizeof a);
    std::size_t nb = tlm::encode(2, d2, 2, b, sizeof b);
    tlm::PacketParser p;
    unsigned got = feed_all(p, garbage, sizeof garbage);
    got += feed_all(p, a, na);
    got += feed_all(p, b, nb);
    CHECK(got == 2);
    CHECK(p.stats().bytes_skipped == 3);
}

static void test_corrupted_packet_rejected_then_recovers() {
    const uint8_t d[] = {1, 2, 3};
    uint8_t bad[16], good[16];
    std::size_t nb = tlm::encode(1, d, 3, bad, sizeof bad);
    std::size_t ng = tlm::encode(2, d, 3, good, sizeof good);
    bad[4] ^= 0x40;                  // flip a payload bit
    tlm::PacketParser p;
    CHECK(feed_all(p, bad, nb) == 0);
    CHECK(p.stats().crc_errors == 1);
    CHECK(feed_all(p, good, ng) == 1);   // parser recovered
    CHECK(p.packet().id == 2);
}

static void test_bad_length_and_encode_limits() {
    tlm::PacketParser p;
    const uint8_t evil[] = {tlm::kSync, 1, 200};   // length above the maximum
    feed_all(p, evil, sizeof evil);
    CHECK(p.stats().length_errors == 1);
    uint8_t buf[64];
    const uint8_t big[40] = {};
    CHECK(tlm::encode(1, big, 40, buf, sizeof buf) == 0);   // payload too large
    CHECK(tlm::encode(1, big, 4, buf, 5) == 0);             // output too small
}

int main() {
    test_crc_known_vector();
    test_ring_buffer_fifo_and_wrap();
    test_roundtrip();
    test_zero_length_payload();
    test_garbage_then_two_packets();
    test_corrupted_packet_rejected_then_recovers();
    test_bad_length_and_encode_limits();
    if (g_failed) { std::printf("%d check(s) failed\n", g_failed); return 1; }
    std::printf("all tests passed\n");
    return 0;
}

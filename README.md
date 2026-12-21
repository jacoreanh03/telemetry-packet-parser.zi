# Telemetry Packet Parser (C++17)

A small, embedded-style C++ library that decodes a noisy byte stream (think UART from a sensor
board) into validated packets. No heap allocation, no external dependencies.

## Build, test, run
    make test     # builds and runs the unit tests
    make run      # runs the demo (noise + one corrupted packet + valid packets)

## Packet format
    [0xA5 sync][id][len <= 32][payload][CRC-16 hi][CRC-16 lo]
CRC-16/CCITT-FALSE covers id, len, and payload.

## Design
- **RingBuffer<T, N>**: fixed-capacity FIFO. Full pushes are rejected, never overwritten.
- **PacketParser**: byte-at-a-time state machine (Sync, Id, Len, Payload, CRC). It works the
  same whether bytes arrive one at a time or in chunks, and it recovers after bad data.
- **Error handling**: bad CRC, impossible length, and garbage bytes are counted in `Stats`, and
  the parser keeps running.
- **Tests**: CRC known-answer vector, FIFO wrap-around, round trip, zero-length payload,
  garbage before sync, corrupted packet then recovery, and bad-length / encode limits.
- **CI**: GitHub Actions builds and tests with both g++ and clang++.

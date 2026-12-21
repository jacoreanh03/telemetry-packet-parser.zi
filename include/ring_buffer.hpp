#pragma once
#include <cstddef>

namespace tlm {

// Fixed-capacity FIFO. No heap allocation, so behavior is predictable on
// embedded targets. In a real system, an interrupt handler would push() bytes
// and the main loop would pop() them.
template <typename T, std::size_t N>
class RingBuffer {
    static_assert(N > 0, "capacity must be positive");

public:
    bool push(const T& value) {
        if (count_ == N) return false;  // full: caller decides what to do
        buf_[head_] = value;
        head_ = (head_ + 1) % N;
        ++count_;
        return true;
    }

    bool pop(T& out) {
        if (count_ == 0) return false;  // empty
        out = buf_[tail_];
        tail_ = (tail_ + 1) % N;
        --count_;
        return true;
    }

    std::size_t size() const { return count_; }
    bool empty() const { return count_ == 0; }
    bool full() const { return count_ == N; }
    static constexpr std::size_t capacity() { return N; }

private:
    T buf_[N]{};
    std::size_t head_ = 0;
    std::size_t tail_ = 0;
    std::size_t count_ = 0;
};

}  // namespace tlm

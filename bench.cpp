#include "orderbook.hpp"

#include <chrono>

using Clock = std::chrono::steady_clock;

double msSince(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

void run(int count) {
    OrderBook book;

    auto start = Clock::now();
    for (int i = 0; i < count; ++i) {
        if (i % 2 == 0) {
            book.add({OrderId(i), 'B', 9000 + i % 500, 100});
        } else {
            book.add({OrderId(i), 'S', 10000 + i % 500, 100});
        }
    }
    double addMs = msSince(start);

    start = Clock::now();
    int cancelled = 0;
    for (int i = count - 1; i >= 0; --i) {    // newest first
        if (book.cancel(i)) {
            ++cancelled;
        }
    }
    double cancelMs = msSince(start);

    std::cout << count << " orders: add " << addMs << " ms, cancel "
              << cancelMs << " ms (" << cancelled << " cancelled)\n";
}

int main() {
    for (int count : {4000, 8000, 16000, 32000}) {
        run(count);
    }
    return 0;
}

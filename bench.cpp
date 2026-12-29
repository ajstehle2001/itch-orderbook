#include "orderbook.hpp"

#include <chrono>

// Adds `count` orders that never trade, and returns the time in milliseconds.
double timeOrders(int count) {
    std::vector<Order> orders;
    auto start = std::chrono::steady_clock::now();

    for (int i = 0; i < count; ++i) {
        if (i % 2 == 0) {
            addOrder(orders, {i, 'B', 9000 + i % 500, 100});
        } else {
            addOrder(orders, {i, 'S', 10000 + i % 500, 100});
        }
    }

    auto end = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(end - start).count();
}

int main() {
    for (int count : {2000, 4000, 8000, 16000, 32000}) {
        std::cout << count << " orders: " << timeOrders(count) << " ms\n";
    }
    return 0;
}

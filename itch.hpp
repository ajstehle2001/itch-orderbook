#pragma once

#include "orderbook.hpp"

#include <cstdint>
#include <optional>

// Joins `size` bytes into one number, most important byte first.
inline std::uint64_t readNumber(const unsigned char* bytes, int size) {
    std::uint64_t value = 0;
    for (int i = 0; i < size; ++i) {
        value = value * 256 + bytes[i];
    }
    return value;
}

// Turns an Add Order message into an Order, or nothing if it isn't one.
inline std::optional<Order> decodeAddOrder(const unsigned char* bytes,
                                           std::size_t length) {
    if (length != 36 || bytes[0] != 'A') {
        return std::nullopt;
    }

    Order order;
    order.id = readNumber(bytes + 11, 8);
    order.side = static_cast<char>(bytes[19]);
    order.priceCents = static_cast<int>(readNumber(bytes + 32, 4) / 100);
    order.quantity = static_cast<int>(readNumber(bytes + 20, 4));
    return order;
}

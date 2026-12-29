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

inline int readShares(const unsigned char* bytes) {
    return static_cast<int>(readNumber(bytes, 4));
}

inline int readCents(const unsigned char* bytes) {
    return static_cast<int>(readNumber(bytes, 4) / 100);
}

// Turns an Add Order message into an Order, or nothing if it isn't one.
// 'F' is the same as 'A' plus 4 bytes naming the firm.
inline std::optional<Order> decodeAddOrder(const unsigned char* bytes,
                                           std::size_t length) {
    bool valid = (length == 36 && bytes[0] == 'A')
              || (length == 40 && bytes[0] == 'F');
    if (!valid) {
        return std::nullopt;
    }
    return Order{readNumber(bytes + 11, 8), static_cast<char>(bytes[19]),
                 readCents(bytes + 32), readShares(bytes + 20)};
}

enum class Result { applied, ignored, failed };

// Updates the book from one message.
inline Result applyMessage(OrderBook& book, const unsigned char* bytes,
                           std::size_t length) {
    if (length == 0) {
        return Result::failed;
    }

    bool ok = false;
    switch (bytes[0]) {
        case 'A':    // new order
        case 'F': {
            auto order = decodeAddOrder(bytes, length);
            ok = order && book.insert(*order);
            break;
        }
        case 'E':    // traded
            ok = length == 31
              && book.reduce(readNumber(bytes + 11, 8), readShares(bytes + 19));
            break;
        case 'C':    // traded at a different price
            ok = length == 36
              && book.reduce(readNumber(bytes + 11, 8), readShares(bytes + 19));
            break;
        case 'X':    // partly cancelled
            ok = length == 23
              && book.reduce(readNumber(bytes + 11, 8), readShares(bytes + 19));
            break;
        case 'D':    // deleted
            ok = length == 19 && book.cancel(readNumber(bytes + 11, 8));
            break;
        case 'U':    // replaced
            ok = length == 35
              && book.replace(readNumber(bytes + 11, 8),
                              readNumber(bytes + 19, 8),
                              readShares(bytes + 27), readCents(bytes + 31));
            break;
        default:
            return Result::ignored;    // doesn't change the book
    }
    return ok ? Result::applied : Result::failed;
}

#include "itch.hpp"

#include <array>
#include <vector>

// Writes one row each time a stock's best buy or sell changes in price
// or size: message number, stock, then price/shares/orders for each side.
int main() {
    std::ios::sync_with_stdio(false);

    std::vector<OrderBook> books(65536);
    std::vector<std::array<std::uint32_t, 6>> last(65536);
    std::vector<unsigned char> bytes(65536);
    auto readBytes = [&bytes](std::size_t count) {
        std::cin.read(reinterpret_cast<char*>(bytes.data()), count);
        return static_cast<std::size_t>(std::cin.gcount()) == count;
    };

    std::uint32_t message = 0;
    while (readBytes(2)) {
        std::size_t length = readNumber(bytes.data(), 2);
        if (length < 11 || !readBytes(length)) {
            std::cerr << "Bad or cut-off message after " << message << "\n";
            return 1;
        }
        ++message;
        auto stock = static_cast<std::uint32_t>(readNumber(bytes.data() + 1, 2));
        OrderBook& book = books[stock];
        Result result = applyMessage(book, bytes.data(), length);
        if (result == Result::failed) {
            std::cerr << "Failed on message " << message << "\n";
            return 1;
        }
        if (result == Result::ignored) {
            continue;
        }

        std::array<std::uint32_t, 6> now{};
        int column = 0;
        for (char side : {'B', 'S'}) {
            for (const auto& level : book.topLevels(side, 1)) {
                now[column] = static_cast<std::uint32_t>(level.price);
                now[column + 1] = static_cast<std::uint32_t>(level.shares);
                now[column + 2] = static_cast<std::uint32_t>(level.orders);
            }
            column += 3;
        }

        auto& old = last[stock];
        bool changed = now[0] != old[0] || now[1] != old[1]
                    || now[3] != old[3] || now[4] != old[4];
        old = now;
        if (changed) {
            std::array<std::uint32_t, 8> row{message, stock, now[0], now[1],
                                             now[2], now[3], now[4], now[5]};
            std::cout.write(reinterpret_cast<const char*>(row.data()),
                            sizeof(row));
        }
    }
    return 0;
}

#include "itch.hpp"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

void printLevel(const OrderBook::Level& level) {
    std::printf("  $%9.2f  %7lld shares  %3zu orders\n",
                level.price / 10000.0, level.shares, level.orders);
}

// Usage: snapshot SYMBOL HH:MM < messages
int main(int argc, char* argv[]) {
    int hour = 0;
    int minute = 0;
    if (argc != 3 || std::sscanf(argv[2], "%d:%d", &hour, &minute) != 2) {
        std::cerr << "Usage: snapshot SYMBOL HH:MM < messages\n";
        return 1;
    }
    std::string symbol = argv[1];
    symbol.resize(8, ' ');    // Nasdaq pads symbols to 8 characters
    const std::uint64_t stopAt = (hour * 60ULL + minute) * 60'000'000'000ULL;

    std::ios::sync_with_stdio(false);
    std::vector<unsigned char> bytes(65536);
    auto readBytes = [&bytes](std::size_t count) {
        std::cin.read(reinterpret_cast<char*>(bytes.data()), count);
        return static_cast<std::size_t>(std::cin.gcount()) == count;
    };

    OrderBook book;
    std::uint64_t stock = 0;
    bool found = false;
    long long updates = 0;
    long long failed = 0;
    std::uint64_t lastTime = 0;    // nanoseconds since midnight
    while (readBytes(2)) {
        std::size_t length = readNumber(bytes.data(), 2);
        if (length < 11 || !readBytes(length)
            || readNumber(bytes.data() + 5, 6) >= stopAt) {
            break;
        }
        std::uint64_t number = readNumber(bytes.data() + 1, 2);
        if (bytes[0] == 'R' && length >= 19
            && std::equal(symbol.begin(), symbol.end(), bytes.begin() + 11)) {
            stock = number;    // the directory gives each symbol its number
            found = true;
        } else if (found && number == stock) {
            Result result = applyMessage(book, bytes.data(), length);
            updates += result == Result::applied;
            failed += result == Result::failed;
            if (result == Result::applied) {
                lastTime = readNumber(bytes.data() + 5, 6);
            }
        }
    }
    if (!found) {
        std::cerr << "Symbol not found: " << argv[1] << "\n";
        return 1;
    }

    const int seconds = static_cast<int>(lastTime / 1'000'000'000);
    std::printf("%s at %s (%lld updates, %lld failed, last at %02d:%02d:%02d)\nSells:\n",
                argv[1], argv[2], updates, failed,
                seconds / 3600, seconds / 60 % 60, seconds % 60);
    auto sells = book.topLevels('S', 5);
    std::for_each(sells.rbegin(), sells.rend(), printLevel);
    std::printf("  ---- spread $%.2f ----\n", book.spread() / 10000.0);
    for (const auto& level : book.topLevels('B', 5)) {
        printLevel(level);
    }
    std::printf("Buys\n");
    return 0;
}

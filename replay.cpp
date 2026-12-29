#include "itch.hpp"

#include <array>
#include <chrono>
#include <vector>

// Reads a day of messages from standard input and rebuilds every book.
int main() {
    std::ios::sync_with_stdio(false);    // faster reading

    std::vector<OrderBook> books(65536);    // one per 2-byte stock number
    std::array<long long, 256> typeCounts{};
    std::array<long long, 3> resultCounts{};
    long long messages = 0;
    long long crossed = 0;    // best buy above best sell
    long long locked = 0;     // best buy equal to best sell

    std::vector<unsigned char> bytes(65536);
    auto readBytes = [&bytes](std::size_t count) {
        std::cin.read(reinterpret_cast<char*>(bytes.data()), count);
        return static_cast<std::size_t>(std::cin.gcount()) == count;
    };

    auto start = std::chrono::steady_clock::now();
    while (readBytes(2)) {
        std::size_t length = readNumber(bytes.data(), 2);
        if (length < 11 || !readBytes(length)) {
            std::cout << "Bad or cut-off message after " << messages << "\n";
            break;
        }

        ++messages;
        ++typeCounts[bytes[0]];

        OrderBook& book = books[readNumber(bytes.data() + 1, 2)];
        Result result = applyMessage(book, bytes.data(), length);
        ++resultCounts[static_cast<int>(result)];

        if (result == Result::applied) {
            int buy = book.bestBuy();
            int sell = book.bestSell();
            if (buy > 0 && sell > 0 && buy >= sell) {
                ++(buy > sell ? crossed : locked);
                if (crossed + locked <= 5) {
                    std::cout << "Overlap: message " << messages << ", stock "
                              << readNumber(bytes.data() + 1, 2) << ", buy "
                              << buy << ", sell " << sell << "\n";
                }
            }
        }

        if (result == Result::failed
            && resultCounts[static_cast<int>(Result::failed)] <= 5) {
            std::cout << "Failed: message " << messages << ", type "
                      << bytes[0] << "\n";
        }
    }
    std::chrono::duration<double> seconds =
        std::chrono::steady_clock::now() - start;

    std::cout << "Messages: " << messages << "\n"
              << "Applied:  " << resultCounts[0] << "\n"
              << "Ignored:  " << resultCounts[1] << "\n"
              << "Failed:   " << resultCounts[2] << "\n"
              << "Crossed:  " << crossed << "\n"
              << "Locked:   " << locked << "\n"
              << "Seconds:  " << seconds.count() << "\n"
              << "By type:\n";
    for (int type = 0; type < 256; ++type) {
        if (typeCounts[type] > 0) {
            std::cout << "  " << static_cast<char>(type) << " "
                      << typeCounts[type] << "\n";
        }
    }
    return 0;
}

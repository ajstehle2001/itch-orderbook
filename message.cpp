#include <cstdint>
#include <iostream>
#include <string>

// Joins `size` bytes into one number, most important byte first.
std::uint64_t readNumber(const unsigned char* bytes, int size) {
    std::uint64_t value = 0;
    for (int i = 0; i < size; ++i) {
        value = value * 256 + bytes[i];
    }
    return value;
}

int main() {
    // One "Add Order" message: 36 bytes, no labels.
    const unsigned char message[36] = {
        'A',                                       //  0: message type
        0, 1,                                      //  1: stock number
        0, 0,                                      //  3: tracking number
        0, 0, 0, 0, 0, 0,                          //  5: time
        0, 0, 0, 0, 0, 0, 0, 42,                   // 11: order id
        'B',                                       // 19: side
        0, 0, 0, 200,                              // 20: shares
        'A', 'A', 'P', 'L', ' ', ' ', ' ', ' ',    // 24: symbol
        0, 15, 85, 200,                            // 32: price
    };

    std::string symbol(message + 24, message + 32);

    std::cout << "Type:   " << message[0] << "\n";
    std::cout << "Order:  " << readNumber(message + 11, 8) << "\n";
    std::cout << "Side:   " << message[19] << "\n";
    std::cout << "Shares: " << readNumber(message + 20, 4) << "\n";
    std::cout << "Symbol: " << symbol << "\n";
    std::cout << "Price:  " << readNumber(message + 32, 4) << "\n";

    return 0;
}

#include <iostream>
#include <map>

int main() {
    std::map<int, int> sells;    // price -> total shares at that price

    sells[10100] += 150;
    sells[10090] += 300;
    sells[10120] += 50;
    sells[10090] += 100;    // same price, so it adds to that level

    for (const auto& [price, shares] : sells) {
        std::cout << price << ": " << shares << " shares\n";
    }

    std::cout << "Lowest price: " << sells.begin()->first << "\n";
    std::cout << "Highest price: " << sells.rbegin()->first << "\n";

    return 0;
}

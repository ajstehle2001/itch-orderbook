#include "orderbook.hpp"

int main() {
    OrderBook book;

    book.add({1, 'B', 1005000, 200});
    book.add({2, 'B', 1007500, 100});
    book.add({3, 'S', 1010000, 150});
    book.add({4, 'S', 1009000, 300});
    book.add({5, 'B', 1006000, 50});
    book.add({6, 'B', 1010000, 400});
    book.add({7, 'S', 1007000, 150});
    book.cancel(3);

    book.print();
    return 0;
}

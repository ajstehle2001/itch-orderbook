#include "orderbook.hpp"

int main() {
    OrderBook book;

    book.add({1, 'B', 10050, 200});
    book.add({2, 'B', 10075, 100});
    book.add({3, 'S', 10100, 150});
    book.add({4, 'S', 10090, 300});
    book.add({5, 'B', 10060, 50});
    book.add({6, 'B', 10100, 400});
    book.add({7, 'S', 10070, 150});
    book.cancel(3);

    book.print();
    return 0;
}

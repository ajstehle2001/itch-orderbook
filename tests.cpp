#include "orderbook.hpp"

#include <string>

int failures = 0;

void check(bool passed, const std::string& name) {
    std::cout << (passed ? "PASS  " : "FAIL  ") << name << "\n";
    if (!passed) {
        ++failures;
    }
}

void testPartialFill() {
    OrderBook book;
    book.add({1, 'S', 10090, 300});
    book.add({2, 'B', 10095, 100});
    check(book.quantityOf(1) == 200 && book.quantityOf(2) == 0,
          "partial fill");
}

void testNoTrade() {
    OrderBook book;
    book.add({1, 'S', 10090, 100});
    book.add({2, 'B', 10080, 100});
    check(book.quantityOf(1) == 100 && book.quantityOf(2) == 100,
          "no trade when prices don't meet");
}

void testTimePriority() {
    OrderBook book;
    book.add({1, 'B', 10075, 100});
    book.add({2, 'B', 10075, 100});
    book.add({3, 'S', 10075, 100});
    check(book.quantityOf(1) == 0 && book.quantityOf(2) == 100,
          "earlier buyer trades first");
}

void testSellPriority() {
    OrderBook book;
    book.add({1, 'S', 10075, 100});
    book.add({2, 'S', 10075, 100});
    book.add({3, 'B', 10075, 100});
    check(book.quantityOf(1) == 0 && book.quantityOf(2) == 100,
          "earlier seller trades first");
}

void testCancel() {
    OrderBook book;
    book.add({1, 'S', 10090, 100});
    bool cancelled = book.cancel(1);
    book.add({2, 'B', 10090, 100});
    check(cancelled && book.quantityOf(2) == 100,
          "cancelled order can't trade");
    check(!book.cancel(99), "cancelling an unknown order fails");
}

int main() {
    testPartialFill();
    testNoTrade();
    testTimePriority();
    testSellPriority();
    testCancel();

    std::cout << failures << " failed\n";
    return failures == 0 ? 0 : 1;
}

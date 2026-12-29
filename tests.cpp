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
    std::vector<Order> orders;
    addOrder(orders, {1, 'S', 10090, 300});
    addOrder(orders, {2, 'B', 10095, 100});
    check(orders[0].quantity == 200 && orders[1].quantity == 0,
          "partial fill");
}

void testNoTrade() {
    std::vector<Order> orders;
    addOrder(orders, {1, 'S', 10090, 100});
    addOrder(orders, {2, 'B', 10080, 100});
    check(orders[0].quantity == 100 && orders[1].quantity == 100,
          "no trade when prices don't meet");
}

void testTimePriority() {
    std::vector<Order> orders;
    addOrder(orders, {1, 'B', 10075, 100});
    addOrder(orders, {2, 'B', 10075, 100});
    addOrder(orders, {3, 'S', 10075, 100});
    check(orders[0].quantity == 0 && orders[1].quantity == 100,
          "earlier buyer trades first");
}

void testSellPriority() {
    std::vector<Order> orders;
    addOrder(orders, {1, 'S', 10075, 100});
    addOrder(orders, {2, 'S', 10075, 100});
    addOrder(orders, {3, 'B', 10075, 100});
    check(orders[0].quantity == 0 && orders[1].quantity == 100,
          "earlier seller trades first");
}

void testCancel() {
    std::vector<Order> orders;
    addOrder(orders, {1, 'S', 10090, 100});
    bool cancelled = cancelOrder(orders, 1);
    addOrder(orders, {2, 'B', 10090, 100});
    check(cancelled && orders[1].quantity == 100,
          "cancelled order can't trade");
    check(!cancelOrder(orders, 99), "cancelling an unknown order fails");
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

#include "orderbook.hpp"

int main() {
    std::vector<Order> orders;

    addOrder(orders, {1, 'B', 10050, 200});
    addOrder(orders, {2, 'B', 10075, 100});
    cancelOrder(orders, 3);	
    addOrder(orders, {3, 'S', 10100, 150});
    addOrder(orders, {4, 'S', 10090, 300});
    addOrder(orders, {5, 'B', 10060, 50});
    addOrder(orders, {6, 'B', 10100, 400});
    addOrder(orders, {7, 'S', 10070, 150});
    cancelOrder(orders, 3);

    std::cout << "Still open:\n";
    for (const Order& order : orders) {
        if (order.quantity > 0) {
            std::cout << "  Order " << order.id << ": " << order.side
                      << " " << order.quantity << " at "
                      << order.priceCents << "\n";
        }
    }

    return 0;
}

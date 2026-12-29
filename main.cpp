#include <algorithm>
#include <iostream>
#include <vector>

struct Order {
    int id;          // lower id = arrived earlier
    char side;       // 'B' = buy, 'S' = sell
    int priceCents;
    int quantity;
};

// Returns the best order on one side, or nullptr if there is none.
Order* findBest(std::vector<Order>& orders, char side) {
    Order* best = nullptr;
    for (Order& order : orders) {
        if (order.side != side || order.quantity == 0) {
            continue;    // wrong side or already filled
        }
        if (best == nullptr
            || (side == 'B' && order.priceCents > best->priceCents)
            || (side == 'S' && order.priceCents < best->priceCents)) {
            best = &order;
        }
    }
    return best;
}

void matchOrders(std::vector<Order>& orders) {
    while (true) {
        Order* buy = findBest(orders, 'B');
        Order* sell = findBest(orders, 'S');

        if (!buy || !sell || buy->priceCents < sell->priceCents) {
            break;    // no more trades possible
        }

        // The order that was waiting first sets the price.
        int price = buy->id < sell->id ? buy->priceCents : sell->priceCents;
        int shares = std::min(buy->quantity, sell->quantity);
        buy->quantity -= shares;
        sell->quantity -= shares;

        std::cout << "Trade: " << shares << " shares at " << price
                  << " cents (buy " << buy->id
                  << ", sell " << sell->id << ")\n";
    }
}

void addOrder(std::vector<Order>& orders, const Order& order) {
    orders.push_back(order);
    matchOrders(orders);
}


bool cancelOrder(std::vector<Order>& orders, int id) {
    for (Order& order : orders) {
        if (order.id == id && order.quantity > 0) {
        order.quantity = 0;            return true;
        }
    }
    return false;    // not found, or already filled
}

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

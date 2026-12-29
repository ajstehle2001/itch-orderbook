#pragma once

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
inline Order* findBest(std::vector<Order>& orders, char side) {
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

inline void matchOrders(std::vector<Order>& orders) {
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

inline void addOrder(std::vector<Order>& orders, const Order& order) {
    orders.push_back(order);
    matchOrders(orders);
}


inline bool cancelOrder(std::vector<Order>& orders, int id) {
    for (Order& order : orders) {
        if (order.id == id && order.quantity > 0) {
        order.quantity = 0;            return true;
        }
    }
    return false;    // not found, or already filled
}


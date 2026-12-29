#pragma once

#include <algorithm>
#include <deque>
#include <iostream>
#include <iterator>
#include <map>

struct Order {
    int id;          // lower id = arrived earlier
    char side;       // 'B' = buy, 'S' = sell
    int priceCents;
    int quantity;
};

class OrderBook {
public:
    void add(const Order& order) {
        Levels& side = order.side == 'B' ? buys : sells;
        side[order.priceCents].push_back(order);    // back of the line
        match();
    }

    bool cancel(int id) {
        return cancelFrom(buys, id) || cancelFrom(sells, id);
    }

    // Shares still open for an order, or 0 if it's filled or cancelled.
    int quantityOf(int id) const {
        for (const Levels* side : {&buys, &sells}) {
            for (const auto& [price, line] : *side) {
                for (const Order& order : line) {
                    if (order.id == id) {
                        return order.quantity;
                    }
                }
            }
        }
        return 0;
    }

    // Prints open orders, highest price first.
    void print() const {
        for (const Levels* side : {&sells, &buys}) {
            std::cout << (side == &sells ? "Sells:\n" : "Buys:\n");
            for (auto level = side->rbegin(); level != side->rend(); ++level) {
                for (const Order& order : level->second) {
                    std::cout << "  " << level->first << ": "
                              << order.quantity << " shares (order "
                              << order.id << ")\n";
                }
            }
        }
    }

private:
    using Levels = std::map<int, std::deque<Order>>;    // price -> line
    Levels buys;
    Levels sells;

    void match() {
        while (!buys.empty() && !sells.empty()) {
            auto buyLevel = std::prev(buys.end());    // highest buy price
            auto sellLevel = sells.begin();           // lowest sell price
            if (buyLevel->first < sellLevel->first) {
                break;    // no more trades possible
            }

            Order& buy = buyLevel->second.front();    // first in line
            Order& sell = sellLevel->second.front();

            // The order that was waiting first sets the price.
            int price = buy.id < sell.id ? buy.priceCents : sell.priceCents;
            int shares = std::min(buy.quantity, sell.quantity);
            buy.quantity -= shares;
            sell.quantity -= shares;

            std::cout << "Trade: " << shares << " shares at " << price
                      << " cents (buy " << buy.id
                      << ", sell " << sell.id << ")\n";

            removeIfFilled(buys, buyLevel);
            removeIfFilled(sells, sellLevel);
        }
    }

    static void removeIfFilled(Levels& side, Levels::iterator level) {
        if (level->second.front().quantity == 0) {
            level->second.pop_front();
            if (level->second.empty()) {
                side.erase(level);    // nobody left at this price
            }
        }
    }

    static bool cancelFrom(Levels& side, int id) {
        for (auto level = side.begin(); level != side.end(); ++level) {
            auto sameId = [id](const Order& order) { return order.id == id; };
            if (std::erase_if(level->second, sameId) > 0) {
                if (level->second.empty()) {
                    side.erase(level);
                }
                return true;
            }
        }
        return false;
    }
};

#pragma once

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <list>
#include <map>
#include <unordered_map>
#include <vector>

using OrderId = std::uint64_t;    // Nasdaq ids are 8 bytes

struct Order {
    OrderId id;      // lower id = arrived earlier
    char side;       // 'B' = buy, 'S' = sell
    int price;       // in 1/10,000ths of a dollar
    int quantity;
};

class OrderBook {
public:
    // Exchange mode: places an order, then makes any trades it allows.
    void add(const Order& order) {
        if (insert(order)) {
            match();
        }
    }

    // Feed mode: places an order without matching. False if rejected.
    bool insert(const Order& order) {
        if (order.quantity <= 0) {
            return false;    // nothing to buy or sell
        }
        if (index.contains(order.id)) {
            return false;    // this id is already in the book
        }
        Line& line = sideOf(order)[order.price];
        line.push_back(order);    // back of the line
        index[order.id] = std::prev(line.end());
        return true;
    }

    // Feed mode: takes shares off an order after a trade or part-cancel.
    bool reduce(OrderId id, int shares) {
        auto found = index.find(id);
        if (found == index.end() || shares <= 0
            || shares > found->second->quantity) {
            return false;
        }
        found->second->quantity -= shares;
        if (found->second->quantity == 0) {
            remove(found->second);
        }
        return true;
    }

    // Feed mode: swaps an order for a new one on the same side.
    bool replace(OrderId oldId, OrderId newId, int shares, int price) {
        auto found = index.find(oldId);
        if (found == index.end() || shares <= 0 || index.contains(newId)) {
            return false;
        }
        char side = found->second->side;
        remove(found->second);
        return insert({newId, side, price, shares});
    }

    bool cancel(OrderId id) {
        auto found = index.find(id);
        if (found == index.end()) {
            return false;    // unknown, filled, or already cancelled
        }
        remove(found->second);
        return true;
    }

    // Shares still open for an order, or 0 if it's filled or cancelled.
    int quantityOf(OrderId id) const {
        auto found = index.find(id);
        return found == index.end() ? 0 : found->second->quantity;
    }

    // Highest buy price, or 0 if there are no buyers.
    int bestBuy() const {
        return buys.empty() ? 0 : buys.rbegin()->first;
    }

    // Lowest sell price, or 0 if there are no sellers.
    int bestSell() const {
        return sells.empty() ? 0 : sells.begin()->first;
    }

    // Gap between best sell and best buy, or 0 if either side is empty.
    int spread() const {
        if (buys.empty() || sells.empty()) {
            return 0;
        }
        return bestSell() - bestBuy();
    }

    struct Level {
        int price;
        long long shares;
        std::size_t orders;
    };

    // The best `count` price levels on one side, best price first.
    std::vector<Level> topLevels(char side, std::size_t count) const {
        std::vector<Level> result;
        auto collect = [&](auto level, auto end) {
            for (; level != end && result.size() < count; ++level) {
                long long shares = 0;
                for (const Order& order : level->second) {
                    shares += order.quantity;
                }
                result.push_back({level->first, shares, level->second.size()});
            }
        };
        if (side == 'B') {
            collect(buys.rbegin(), buys.rend());
        } else {
            collect(sells.begin(), sells.end());
        }
        return result;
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
    using Line = std::list<Order>;         // orders at one price
    using Levels = std::map<int, Line>;    // price -> line
    Levels buys;
    Levels sells;
    std::unordered_map<OrderId, Line::iterator> index;    // id -> where it is

    Levels& sideOf(const Order& order) {
        return order.side == 'B' ? buys : sells;
    }

    void match() {
        while (!buys.empty() && !sells.empty()) {
            auto buy = std::prev(buys.end())->second.begin();
            auto sell = sells.begin()->second.begin();
            if (buy->price < sell->price) {
                break;    // no more trades possible
            }

            // The order that was waiting first sets the price.
            int price = buy->id < sell->id ? buy->price : sell->price;
            int shares = std::min(buy->quantity, sell->quantity);
            buy->quantity -= shares;
            sell->quantity -= shares;

            std::cout << "Trade: " << shares << " shares at " << price
                      << " (buy " << buy->id
                      << ", sell " << sell->id << ")\n";

            if (buy->quantity == 0) {
                remove(buy);
            }
            if (sell->quantity == 0) {
                remove(sell);
            }
        }
    }

    // Takes an order out of the index, its line, and an empty price level.
    void remove(Line::iterator order) {
        Levels& side = sideOf(*order);
        auto level = side.find(order->price);
        index.erase(order->id);
        level->second.erase(order);
        if (level->second.empty()) {
            side.erase(level);
        }
    }
};

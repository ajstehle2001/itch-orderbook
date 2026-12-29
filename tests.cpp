#include "itch.hpp"
#include "orderbook.hpp"

#include <string>
#include <vector>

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

void testCancelFilled() {
    OrderBook book;
    book.add({1, 'S', 10090, 100});
    book.add({2, 'B', 10090, 100});
    check(!book.cancel(1), "cancelling a filled order fails");
}

void testCancelMiddle() {
    OrderBook book;
    book.add({1, 'S', 10090, 100});
    book.add({2, 'S', 10090, 100});
    book.add({3, 'S', 10090, 100});
    book.cancel(2);
    book.add({4, 'B', 10090, 200});
    check(book.quantityOf(1) == 0 && book.quantityOf(3) == 0
              && book.quantityOf(4) == 0,
          "cancelling mid-line keeps the others");
}

void testNegativeQuantity() {
    OrderBook book;
    book.add({1, 'S', 10090, 300});
    book.add({2, 'B', 10090, -100});
    check(book.quantityOf(1) == 300, "negative quantity is rejected");
}

void testDuplicateId() {
    OrderBook book;
    book.add({1, 'S', 10090, 300});
    book.add({1, 'S', 10095, 50});
    check(book.quantityOf(1) == 300, "duplicate id is rejected");
}

void testLargeId() {
    OrderBook book;
    book.add({5000000000, 'B', 10050, 200});
    check(book.quantityOf(5000000000) == 200, "ids over 2.1 billion work");
}

std::vector<unsigned char> sampleAddOrder() {
    return {'A', 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,          // header
            0, 0, 0, 0, 0, 0, 0, 42, 'B', 0, 0, 0, 200, // id, side, shares
            'A', 'A', 'P', 'L', ' ', ' ', ' ', ' ',     // symbol
            0, 15, 85, 200};                            // price
}

void testDecodeAddOrder() {
    auto bytes = sampleAddOrder();
    auto order = decodeAddOrder(bytes.data(), bytes.size());
    check(order && order->id == 42 && order->side == 'B'
              && order->price == 1005000 && order->quantity == 200,
          "decodes an add order message");

    OrderBook book;
    if (order) {
        book.add(*order);
    }
    check(book.quantityOf(42) == 200, "decoded order goes into the book");
}

void testDecodeBadMessages() {
    auto bytes = sampleAddOrder();
    check(!decodeAddOrder(bytes.data(), 20), "cut-off message is rejected");
    check(!decodeAddOrder(bytes.data(), 0), "empty message is rejected");
    bytes[0] = 'X';
    check(!decodeAddOrder(bytes.data(), bytes.size()),
          "wrong message type is rejected");
}

void testFeedMode() {
    OrderBook book;
    book.insert({1, 'S', 10090, 300});
    book.insert({2, 'B', 10095, 100});
    check(book.quantityOf(1) == 300 && book.quantityOf(2) == 100,
          "insert does not match orders");

    book.reduce(1, 100);
    check(book.quantityOf(1) == 200, "reduce takes shares off");
    check(!book.reduce(1, 500), "can't reduce by more than is left");

    book.reduce(1, 200);
    check(!book.cancel(1), "order is gone once reduced to zero");
}

struct Field {
    std::uint64_t value;
    int size;
};

// Builds a message: type, 10 empty header bytes, then each field.
std::vector<unsigned char> makeMessage(char type,
                                       const std::vector<Field>& fields) {
    std::vector<unsigned char> bytes(11, 0);
    bytes[0] = static_cast<unsigned char>(type);
    for (const Field& field : fields) {
        for (int i = field.size - 1; i >= 0; --i) {
            bytes.push_back((field.value >> (8 * i)) & 255);
        }
    }
    return bytes;
}

void testApplyMessages() {
    OrderBook book;
    auto apply = [&book](const std::vector<unsigned char>& bytes) {
        return applyMessage(book, bytes.data(), bytes.size());
    };

    apply(sampleAddOrder());    // order 42: buy 200 at 10050
    apply(makeMessage('E', {{42, 8}, {50, 4}, {0, 8}}));
    check(book.quantityOf(42) == 150, "trade message removes shares");

    apply(makeMessage('X', {{42, 8}, {30, 4}}));
    check(book.quantityOf(42) == 120, "cancel message removes shares");

    apply(makeMessage('U', {{42, 8}, {43, 8}, {500, 4}, {1006000, 4}}));
    check(book.quantityOf(42) == 0 && book.quantityOf(43) == 500,
          "replace message swaps the order");
    book.add({50, 'S', 1006000, 100});
    check(book.quantityOf(43) == 400, "replaced order keeps its side");

    apply(makeMessage('D', {{43, 8}}));
    check(book.quantityOf(43) == 0, "delete message removes the order");

    check(apply(makeMessage('D', {{99, 8}})) == Result::failed,
          "unknown order is reported");
    check(apply(makeMessage('E', {{42, 8}})) == Result::failed,
          "cut-off trade message is reported");
    check(apply(makeMessage('S', {{1, 1}})) == Result::ignored,
          "other message types are ignored");
}

void testBestPrices() {
    OrderBook book;
    check(book.bestBuy() == 0 && book.bestSell() == 0,
          "empty book has no best prices");
    book.insert({1, 'B', 10050, 100});
    book.insert({2, 'B', 10075, 100});
    book.insert({3, 'S', 10100, 100});
    book.insert({4, 'S', 10090, 100});
    check(book.bestBuy() == 10075 && book.bestSell() == 10090,
          "finds the best buy and sell");
}

void testSubPennyPrices() {
    OrderBook book;
    auto buy = makeMessage('A', {{1, 8}, {'B', 1}, {100, 4}, {0, 8}, {5612, 4}});
    auto sell = makeMessage('A', {{2, 8}, {'S', 1}, {100, 4}, {0, 8}, {5618, 4}});
    applyMessage(book, buy.data(), buy.size());
    applyMessage(book, sell.data(), sell.size());
    check(book.bestBuy() == 5612 && book.bestSell() == 5618,
          "keeps fractions of a cent");
}

void testSpread() {
    OrderBook book;
    check(book.spread() == 0, "spread is 0 for an empty book");
    book.insert({1, 'B', 1007500, 100});
    check(book.spread() == 0, "spread is 0 with only buyers");
    book.insert({2, 'S', 1009000, 100});
    check(book.spread() == 1500, "spread is best sell minus best buy");
}

void testTopLevels() {
    OrderBook book;
    book.insert({1, 'B', 100, 10});
    book.insert({2, 'B', 300, 20});
    book.insert({3, 'B', 300, 5});
    book.insert({4, 'B', 200, 40});
    auto top = book.topLevels('B', 2);
    check(top.size() == 2 && top[0].price == 300 && top[0].shares == 25
              && top[0].orders == 2 && top[1].price == 200,
          "top levels are best first and add up shares");
}

int main() {
    testPartialFill();
    testNoTrade();
    testTimePriority();
    testSellPriority();
    testCancel();
    testCancelFilled();
    testCancelMiddle();
    testNegativeQuantity();
    testDuplicateId();
    testLargeId();
    testDecodeAddOrder();
    testDecodeBadMessages();
    testFeedMode();
    testApplyMessages();
    testBestPrices();
    testSubPennyPrices();
    testSpread();
    testTopLevels();

    std::cout << failures << " failed\n";
    return failures == 0 ? 0 : 1;
}

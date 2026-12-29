# ITCH Order Book

[![Tests](https://github.com/ajstehle2001/itch-orderbook/actions/workflows/tests.yml/badge.svg)](https://github.com/ajstehle2001/itch-orderbook/actions/workflows/tests.yml)

A C++20 limit order book that rebuilds a full trading day from Nasdaq's
raw ITCH 5.0 message feed. It also works as a small matching engine with
price-time priority.

## Result

One full day of Nasdaq BX data (July 30, 2019):

| Check | Result |
|---|---|
| Messages read | 28,734,686 |
| Order updates applied | 23,821,586 |
| Failed updates | 0 |
| Crossed books (best buy above best sell) | 0 |
| Locked books (best buy equals best sell) | 0 |
| Time, including unzipping | about 8 seconds |

A failed update means a message pointed to an order the book did not hold,
or removed more shares than the order had. Crossed and locked books are
checked after every applied update.

## Bugs found along the way

- **Rounded prices.** Prices were first stored in whole cents. Replaying
  real data showed 1,841 locked books. Storing Nasdaq's full four decimal
  places brought that to 0.
- **Negative quantities.** An order for -100 shares added shares to the
  other side. Bad quantities and duplicate ids are now rejected.

## Independent check

The best buy and sell were compared with
[itch-book](https://github.com/groovg/itch-book), a separate project by
another developer, over the same full day:

| | This project | itch-book |
|---|---|---|
| Messages | 28,734,686 | 28,734,686 |
| Best-price changes | 19,147,879 | 19,147,879 |
| Rows that differ | 0 | 0 |

Each row holds the price, shares and order count on both sides, across
7,497 stocks. To repeat it, with the day file in the current folder:

```
g++ -std=c++20 -O2 bbo.cpp -o bbo
gunzip -c 20190730.BX_ITCH_50.gz | ./bbo > ours.bin
docker build -t itch-compare verify
docker run --rm --network none -v "$PWD:/in:ro" itch-compare \
  python /in/verify/compare.py /in/20190730.BX_ITCH_50.gz /in/ours.bin
```

## Design

- Each side is a sorted `std::map` of price levels.
- Each level is a `std::list` of orders, oldest first.
- An `std::unordered_map` finds any order by id, so cancels are fast.

Time for 32,000 orders on the same machine:

| Operation | First version | Now |
|---|---|---|
| Add | 1,506 ms (scanned every order) | about 4 ms |
| Cancel | 314 ms (searched every level) | about 3 ms |

## Build and run

Needs g++ with C++20 support.

```
g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined tests.cpp -o tests
./tests

g++ -std=c++20 -O2 replay.cpp -o replay
gunzip -c 20190730.BX_ITCH_50.gz | ./replay

g++ -std=c++20 -O2 snapshot.cpp -o snapshot
gunzip -c 20190730.BX_ITCH_50.gz | ./snapshot AAPL 12:00
```

Sample data is published by Nasdaq at https://emi.nasdaq.com/ITCH/ and is
not included here.

## Limits

- Checked on one day from one exchange.
- The independent check covers the best buy and sell, not deeper prices.
- Reads saved files, not a live feed.
- Single-threaded, and not tuned for low latency.

## How it was made

The code was written with AI assistance (Claude). I ran it, tested it
against real data, and directed the project.

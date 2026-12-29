"""Compares our best buy/sell history with itch-book's, row by row."""
import sys

import itch_book
import numpy as np

COLUMNS = ("seq", "locate", "bid_px", "bid_sz", "bid_ct",
           "ask_px", "ask_sz", "ask_ct")


def main(day_file, our_file):
    ours = np.memmap(our_file, dtype="<u4", mode="r").reshape(-1, len(COLUMNS))
    feed = itch_book.open(day_file, price_type="fixed")
    position = 0
    different = 0
    stocks = set()

    for batch in feed.batches(tables=("bbo",)):
        table = batch.bbo
        theirs = np.column_stack([table[c].astype(np.int64) for c in COLUMNS])
        mine = ours[position:position + len(theirs)].astype(np.int64)
        shared = min(len(mine), len(theirs))
        bad = np.flatnonzero((mine[:shared] != theirs[:shared]).any(axis=1))
        for i in bad[:max(0, 5 - different)]:
            print("Different at row", position + i)
            print("  ours:  ", dict(zip(COLUMNS, mine[i].tolist())))
            print("  theirs:", dict(zip(COLUMNS, theirs[i].tolist())))
        different += len(bad)
        stocks.update(np.unique(theirs[:, 1]).tolist())
        position += len(theirs)

    print(f"Messages (theirs): {feed.stats['messages']:,}")
    print(f"Stocks compared:   {len(stocks):,}")
    print(f"Rows, ours:        {len(ours):,}")
    print(f"Rows, theirs:      {position:,}")
    print(f"Rows different:    {different:,}")
    same = position > 0 and different == 0 and len(ours) == position
    print("RESULT:", "MATCH" if same else "MISMATCH")
    return 0 if same else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1], sys.argv[2]))

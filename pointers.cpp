#include <iostream>

int main() {
    int shares = 300;

    int copy = shares;        // a separate number that starts at 300
    int* pointer = &shares;   // the location of shares

    copy -= 100;
    std::cout << "After changing the copy:\n";
    std::cout << "  copy = " << copy << ", shares = " << shares << "\n";

    *pointer -= 100;
    std::cout << "After changing through the pointer:\n";
    std::cout << "  copy = " << copy << ", shares = " << shares << "\n";

    return 0;
}

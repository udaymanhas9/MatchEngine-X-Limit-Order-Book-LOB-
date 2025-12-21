#include <iostream>
#include <cassert>
#include "OrderBook.hpp"


int main() {
    OrderBook book;

    // 1. Seed the book with liquidity
    std::cout << "[Setup] Seeding Book..." << std::endl;
    book.add_order(1, 100, 10, true);  // Bid @ 100
    book.add_order(2, 100, 20, true);  // Bid @ 100 (Behind #1)
    book.add_order(3, 99, 50, true);   // Bid @ 99

    book.add_order(4, 101, 10, false); // Ask @ 101
    book.add_order(5, 102, 30, false); // Ask @ 102
    
    book.print_book();

    // 2. Execute a Market Sell (Aggress against Bids)
    // We want to sell 15 units.
    // Expectation:
    // - Fill 10 units from Order #1 (Full fill)
    // - Fill 5 units from Order #2 (Partial fill)
    // - Order #1 should disappear.
    // - Order #2 should have 15 remaining.
    
    std::cout << "[Action] Market Sell 15..." << std::endl;
    Quantity remaining = book.match_order(15, false); // false = Sell
    
    std::cout << "Remaining Unfilled: " << remaining << std::endl;
    
    book.print_book();
    book.print_statement();

    // 3. Verify Logic
    // Visually check the console output.
    // Bid @ 100 should now have volume 15.
    
    return 0;
}
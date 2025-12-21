#include <iostream>
#include <cassert>
#include "../OrderBook.cpp"

// Helper function to inspect private state (friendship would be cleaner, but this works for testing)
// We will assume for this test file that members are public or we add getters.
// Suggestion: Add simple getters to your classes for volume/count checks.

void run_tests() {
    std::cout << "Initializing OrderBook..." << std::endl;
    OrderBook book;

    // ----------------------------------------------------------------
    // Test 1: Add Order (Bid)
    // ----------------------------------------------------------------
    std::cout << "[Test 1] Adding Bid Order 101 @ 100 for 10 qty..." << std::endl;
    book.add_order(101, 100, 10, true);
    
    // Verification
    // We expect 1 order in the map, and the limit level to have 10 volume.
    // (Note: To run this strictly, you might need to make members public temporarily or use a debugger)
    std::cout << "  -> Order added. (Manual verification: Check pointers)" << std::endl;

    // ----------------------------------------------------------------
    // Test 2: Add Second Order to SAME Level (Queue logic)
    // ----------------------------------------------------------------
    std::cout << "[Test 2] Adding Bid Order 102 @ 100 for 20 qty..." << std::endl;
    book.add_order(102, 100, 20, true);
    
    // Theoretical State:
    // LimitLevel(100): Head(101) <-> Tail(102)
    // Total Volume: 30
    std::cout << "  -> Order 102 added to tail." << std::endl;

    // ----------------------------------------------------------------
    // Test 3: Cancel HEAD Order (Pointer rewiring)
    // ----------------------------------------------------------------
    std::cout << "[Test 3] Cancelling Order 101 (Head)..." << std::endl;
    book.cancel_order(101);

    // Theoretical State:
    // LimitLevel(100): Head(102) <-> Tail(102) (Single element list)
    // Total Volume: 20
    std::cout << "  -> Order 101 cancelled." << std::endl;

    // ----------------------------------------------------------------
    // Test 4: Cancel TAIL Order (Emptying the list)
    // ----------------------------------------------------------------
    std::cout << "[Test 4] Cancelling Order 102 (Tail)..." << std::endl;
    book.cancel_order(102);

    // Theoretical State:
    // LimitLevel(100): Head(nullptr), Tail(nullptr)
    // Total Volume: 0
    std::cout << "  -> Order 102 cancelled. Level should be empty." << std::endl;

    // ----------------------------------------------------------------
    // Test 5: Add Ask Order
    // ----------------------------------------------------------------
    std::cout << "[Test 5] Adding Ask Order 201 @ 105 for 100 qty..." << std::endl;
    book.add_order(201, 105, 100, false);
    std::cout << "  -> Ask added." << std::endl;

    std::cout << "ALL BASIC OPERATIONS COMPLETED WITHOUT CRASH." << std::endl;
}

int main() {
    run_tests();
    return 0;
}
#include <iostream>
#include <vector>
#include <chrono>
#include <random>
#include "OrderBook.hpp"

// A simple Linear Congruential Generator for speed (faster than std::mt19937)
// We want to profile the OrderBook, not the random number generator!
inline uint64_t fast_rand() {
    static uint64_t x = 123456789;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    return x;
}

int main() {
    OrderBook book;
    
    // Configuration
    const int NUM_ORDERS = 100000000;
    
    std::cout << "Benchmarking with " << NUM_ORDERS << " orders..." << std::endl;
    
    // Start Clock
    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < NUM_ORDERS; ++i) {
        // 1. Generate random parameters
        // Price between 100 and 1000
        // Qty between 1 and 100
        Price p = 100 + (fast_rand() % 900);
        Quantity q = 1 + (fast_rand() % 100);
        bool is_bid = (fast_rand() % 2) == 0;
        
        // 2. Add Order
        book.add_order(i, p, q, is_bid);
        
        // 3. Every 100th order, execute a trade to churn memory
        if (i % 100 == 0) {
             book.match_order(q, !is_bid); // Aggress against the side we didn't just add to
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff = end - start;
    
    std::cout << "Done." << std::endl;
    std::cout << "Time: " << diff.count() << " s" << std::endl;
    std::cout << "Throughput: " << (NUM_ORDERS / diff.count()) << " ops/sec" << std::endl;

    return 0;
}
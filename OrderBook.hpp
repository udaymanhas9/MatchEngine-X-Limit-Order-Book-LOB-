#include <cstdint>

// Use a fixed-point representation for price
using Price = int64_t;
using OrderId = uint64_t;
using Quantity = uint64_t;

// We are avoiding the use of "std:: ", this is because in HFT, we manage ownership manually or use object pools to avoid reference counting overhead




/**
 * @brief Represents a single order in the order book.
 *
 * An Order is a node in a doubly-linked list within a LimitLevel.
 * It stores price, quantity, side (bid/ask), and pointers that allow
 * O(1) insertion and removal from the order book.
 *
 * Ownership:
 * - Orders are owned by the OrderBook
 * - next/prev form an intrusive linked list per LimitLevel
 * - parent_limit provides back-reference for fast volume updates
 */
struct Order {
    OrderId id;        ///< Unique order identifier
    Price price;       ///< Limit price (fixed-point representation)
    Quantity quantity; ///< Remaining quantity
    bool is_bid;       ///< true = Buy (bid), false = Sell (ask)

    // Intrusive doubly-linked list pointers within a LimitLevel
    Order* next;       ///< Next order at the same price level
    Order* prev;       ///< Previous order at the same price level
    
    struct LimitLevel* parent_limit; ///< Parent price level (non-owning pointer)

    /**
     * @brief Constructs a new Order.
     *
     * @param id   Unique order identifier
     * @param p    Limit price
     * @param q    Order quantity
     * @param bid true for buy orders, false for sell orders
     */
    Order() 
        : id(0), price(0), quantity(0), is_bid(false), 
          next(nullptr), prev(nullptr), parent_limit(nullptr) {}

    Order(OrderId id, Price p, Quantity q, bool bid)
        : id(id), price(p), quantity(q), is_bid(bid),
          next(nullptr), prev(nullptr), parent_limit(nullptr) {}
};



/**
 * @brief Represents a price level in the order book.
 *
 * A LimitLevel is a queue of orders at a single price. Orders are linked
 * together using a doubly-linked list for fast insertion and removal.
 * This is an intrusive list: each Order contains pointers to its neighbors.
 *
 * The LimitLevel tracks:
 * - total volume at this price
 * - number of orders
 * - head and tail pointers for the DLL (Doubly-linked list)
 *
 * Append and remove operations are O(1), which is critical for high-performance
 * trading systems.
 */
struct LimitLevel {
    
    Price price;            ///< The price of this limit level
    Quantity total_volume;  ///< Sum of quantities of all orders at this level
    uint32_t order_count;   ///< Number of active orders at this level

    // Doubly-linked list pointers
    Order* head;            ///< First order in the queue (oldest order)
    Order* tail;            ///< Last order in the queue (newest order)

    /**
     * @brief Construct a new LimitLevel.
     *
     * Initializes an empty queue at the specified price.
     *
     * @param p The price of this level
     */
    LimitLevel(Price p) 
        : price(p), total_volume(0), order_count(0), head(nullptr), tail(nullptr) {}

    // /**
    //  * @brief Append an order to the end of this price level's queue.
    //  *
    //  * This is standard doubly-linked list append logic. Complexity: O(1).
    //  *
    //  * @param order Pointer to the order to append
    //  */
    // void append(Order* order) {
    //     // Standard DLL append logic
    //     // O(1) complexity
    // }
    
    // /**
    //  * @brief Remove an order from this price level's queue.
    //  *
    //  * This updates the doubly-linked list pointers and the
    //  * total volume/order count. Complexity: O(1).
    //  *
    //  * @param order Pointer to the order to remove
    //  */
    // void remove(Order* order) {
    //     // Standard DLL remove logic
    //     // O(1) complexity
    // }

    void append(Order* order);  // declaration only
    void remove(Order* order);  // declaration only
};


#include <map>
#include <unordered_map>
#include <iostream>
#include <vector>

class OrderBook {
private:
    // 1. The "Bids" and "Asks" trees
    // std::map is usually a Red-Black Tree. 
    // Complexity: O(log M) where M is number of active price levels.
    // Greater<Price> for Bids (Highest best), Less<Price> for Asks (Lowest best)
    std::map<Price, LimitLevel*, std::greater<Price>> bids;
    std::map<Price, LimitLevel*, std::less<Price>> asks;

    // 2. The Lookup Map
    // Maps OrderID -> Order Pointer.
    // Complexity: O(1) average case.
    // CRITICAL: This allows us to find an order to cancel without searching the tree.
    std::unordered_map<OrderId, Order*> order_lookup;

    // === MEMORY OPTIMIZATION START ===
    // We store orders in a contiguous block of memory.
    // This improves Cache Locality (CPU pre-fetching).
    std::vector<Order> order_pool;
    size_t pool_cursor;
    // === MEMORY OPTIMIZATION END ===

public:
    // Initialize the pool in the constructor
    OrderBook() : pool_cursor(0) {
        // Reserve 1 million orders. 
        // CRITICAL: We use resize() not reserve() because we access by index immediately.
        order_pool.resize(1000000); 
    }

    void add_order(OrderId id, Price price, Quantity qty, bool is_bid);
    void cancel_order(OrderId id);
    Quantity match_order(Quantity qty, bool is_bid); // Market Order logic
    void print_book();

    void print_statement();

    // Returns pair <Price, Quantity>. Returns {0,0} if empty.
    std::pair<Price, Quantity> get_best_bid() const {
        if (bids.empty()) return {0, 0};
        return {bids.begin()->second->price, bids.begin()->second->total_volume};
    }

    std::pair<Price, Quantity> get_best_ask() const {
        if (asks.empty()) return {0, 0};
        return {asks.begin()->second->price, asks.begin()->second->total_volume};
    }
};

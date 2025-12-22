#include "OrderBook.hpp"
#include <iostream>

// =========================================================================
// LimitLevel Implementation
// =========================================================================

void LimitLevel::append(Order *order) {
    if (!order) return;

    order->parent_limit = this;
    order->next = nullptr;
    order->prev = tail;

    if (tail) {
        tail->next = order;
    } else {
        // List was empty, so this order is now both head and tail
        head = order;
    }
    tail = order;

    // Update Metadata
    order_count++;
    total_volume += order->quantity;
}

void LimitLevel::remove(Order *order) {
    if (!order) return;

    // 1. Unlink from Previous
    if (order->prev) {
        order->prev->next = order->next;
    } else {
        // If no prev, this was the head
        head = order->next;
    }

    // 2. Unlink from Next
    if (order->next) {
        order->next->prev = order->prev;
    } else {
        // If no next, this was the tail
        tail = order->prev;
    }

    // 3. Update Metadata
    order_count--;
    total_volume -= order->quantity;

    // 4. Safety cleanup (good practice to avoid dangling pointer bugs later)
    order->next = nullptr;
    order->prev = nullptr;
    order->parent_limit = nullptr;
}


// =========================================================================
// OrderBook Implementation
// =========================================================================

void OrderBook::add_order(OrderId id, Price price, Quantity qty, bool is_bid) {
    // 1. Check for duplicate ID (Basic integrity check)
    if (order_lookup.find(id) != order_lookup.end()) {
        std::cerr << "[Error] Order ID " << id << " already exists." << std::endl;
        return;
    }

    // 2. Create the Order Object
    // Note: In a real HFT system, we would grab this from a memory pool, not 'new'
    // Order *new_order = new Order(id, price, qty, is_bid);
    // === OPTIMIZATION START ===
    
    // OLD SLOW WAY:
    // Order *new_order = new Order(id, price, qty, is_bid);

    // NEW FAST WAY (Naive Pool):
    // 1. Check if we ran out of space (Buffer Overflow Protection)
    if (pool_cursor >= order_pool.size()) {
        // In a real system, we would have a more complex fallback.
        // For benchmarking, we just stop or resizing here would CRASH the book 
        // (because resizing invalidates all existing pointers).
        return; 
    }

    // 2. Grab the pointer to the next slot in memory
    Order* new_order = &order_pool[pool_cursor++];

    // 3. Re-initialize the object (overwrite the default garbage data)
    new_order->id = id;
    new_order->price = price;
    new_order->quantity = qty;
    new_order->is_bid = is_bid;
    new_order->next = nullptr;
    new_order->prev = nullptr;
    new_order->parent_limit = nullptr;

    // 3. Update the Hash Map
    order_lookup[id] = new_order;

    // 4. Find or Create the LimitLevel
    if (is_bid) {
        if (bids.find(price) == bids.end()) {
            bids[price] = new LimitLevel(price);
        }
        bids[price]->append(new_order);
    } else {
        if (asks.find(price) == asks.end()) {
            asks[price] = new LimitLevel(price);
        }
        asks[price]->append(new_order);
    }
}

void OrderBook::cancel_order(OrderId id) {
    // 1. Lookup the Order (O(1))
    auto it = order_lookup.find(id);
    if (it == order_lookup.end()) {
        // Order not found (already filled or cancelled)
        return;
    }

    Order *order = it->second;

    // 2. Remove from LimitLevel (O(1))
    if (order->parent_limit) {
        order->parent_limit->remove(order);
        
        // Optimization: If LimitLevel is empty, remove it from the map to free memory?
        // In HFT, we often keep empty levels to avoid allocation churn if price returns there quickly.
        // For now, we will leave the empty LimitLevel in the map.
    }

    // 3. Remove from Hash Map (O(1))
    order_lookup.erase(it);

    // 4. Free Memory
    // delete order;
}


// Returns the remaining quantity of the market order that could not be filled
Quantity OrderBook::match_order(Quantity qty, bool is_bid) {
    Quantity remaining = qty;

    // If incoming is Buy (is_bid=true), we look at Asks.
    // If incoming is Sell (is_bid=false), we look at Bids.
    
    while (remaining > 0) {
        // 1. Check if there is liquidity
        if (is_bid && asks.empty()) break;
        if (!is_bid && bids.empty()) break;

        // 2. Get the best Price Level
        // Maps are sorted. 
        // Bids (std::greater): begin() is Highest Price (Best Bid)
        // Asks (std::less): begin() is Lowest Price (Best Ask)
        LimitLevel *best_level = is_bid ? asks.begin()->second : bids.begin()->second;

        // 3. Match against orders in the FIFO queue
        // We use a while loop because a single aggressive order might wipe out 
        // multiple resting orders at this price level.
        while (remaining > 0 && best_level->head) {
            Order *current_order = best_level->head;
            
            // Calculate fill quantity
            Quantity fill_qty = std::min(remaining, current_order->quantity);

            // Update state
            remaining -= fill_qty;
            current_order->quantity -= fill_qty;
            best_level->total_volume -= fill_qty;

            // Log trade (In production, we would push this to a lock-free queue)
            std::cout << "[Trade] Price: " << best_level->price 
                      << " Qty: " << fill_qty << std::endl;

            // 4. Handle Full Fills
            if (current_order->quantity == 0) {
                // Remove the order fully
                // We reuse our O(1) remove logic, but we also need to clean up the map
                
                // IMPORTANT: Save next pointer if we were iterating manually, 
                // but here we just grab head again in next loop iteration.
                best_level->remove(current_order);
                
                // Remove from lookup map and free memory
                order_lookup.erase(current_order->id);
                // delete current_order;
            }
        }

        // 5. Cleanup Empty Levels
        // If the level is drained, remove it from the map
        // if (best_level->order_count == 0) {
        //     // Remove from the map
        //     if (is_bid) bids.erase(best_level->price);
        //     else asks.erase(best_level->price);
            
        //     delete best_level; // Free the LimitLevel memory
        // }

        if (best_level->order_count == 0) {
            Price level_price = best_level->price;
            
            // If the incoming order was a BUY, we were matching against ASKS
            if (is_bid) {
                asks.erase(level_price);
            } else {
                bids.erase(level_price);
            }
            
            delete best_level; 
        }
    }

    return remaining;
}


#include <iomanip> // For std::setw

void OrderBook::print_book() {
    std::cout << "\n=== ORDER BOOK ===" << std::endl;
    
    // 1. Print ASKS (Sell Orders)
    // We want to print them High -> Low, so the "Best Ask" is at the bottom of this section.
    // Our map is sorted Low -> High (std::less).
    // So we iterate in reverse (rbegin to rend).
    for (auto it = asks.rbegin(); it != asks.rend(); ++it) {
        LimitLevel *level = it->second;
        std::cout << "ASK " << std::setw(10) << level->price 
                  << " | " << std::setw(10) << level->total_volume << std::endl;
    }

    std::cout << "----------------------" << std::endl;

    // 2. Print BIDS (Buy Orders)
    // We want to print them High -> Low, so "Best Bid" is at the top of this section.
    // Our map is sorted High -> Low (std::greater).
    // So we iterate normally.
    for (auto it = bids.begin(); it != bids.end(); ++it) {
        LimitLevel *level = it->second;
        std::cout << "BID " << std::setw(10) << level->price 
                  << " | " << std::setw(10) << level->total_volume << std::endl;
    }
    std::cout << "==================\n" << std::endl;
}

void OrderBook::print_statement() {
    std::cout << "\n=== Uday is the GOAT ===" << std::endl;
}
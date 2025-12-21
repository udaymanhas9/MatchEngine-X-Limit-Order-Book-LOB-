import lob_engine

# 1. Initialize the C++ Engine
book = lob_engine.OrderBook()
print("Initialized C++ OrderBook from Python.")

# 2. Add Orders
book.add_order(1, 100, 10, True)   # Bid @ 100
book.add_order(2, 102, 10, False)  # Ask @ 102

# 3. Check State
best_bid = book.get_best_bid() # Returns tuple (price, qty)
best_ask = book.get_best_ask()

print(f"Best Bid: {best_bid}") # Should be (100, 10)
print(f"Best Ask: {best_ask}") # Should be (102, 10)

# 4. Execute Trade
print("Executing Market Buy...")
book.match_order(5, True) # Buy 5 units (eats into Ask)

# 5. Verify Visuals
book.print_book()
book.print_statement()
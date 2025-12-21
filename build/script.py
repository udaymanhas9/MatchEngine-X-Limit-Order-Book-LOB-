import numpy as np
import lob_engine  # Your C++ module
import time

class AvellanedaStoikovAgent:
    def __init__(self, risk_aversion=0.1, volatility=2.0, k=1.5, terminal_time=1.0):
        self.gamma = risk_aversion
        self.sigma = volatility
        self.k = k
        self.T = terminal_time
        
        # State
        self.inventory_q = 0
        self.current_orders = {"bid": None, "ask": None}
        
    def calculate_quotes(self, mid_price, time_left=1.0):
        """
        Calculates the optimal Bid and Ask prices based on A-S formulas.
        """
        # 1. Reservation Price (r)
        # r = s - q * gamma * sigma^2 * (T-t)
        reservation_price = mid_price - (self.inventory_q * self.gamma * (self.sigma**2) * time_left)
        
        # 2. Optimal Spread (delta)
        # delta = gamma * sigma^2 * (T-t) + (2/gamma) * ln(1 + gamma/k)
        spread = (self.gamma * (self.sigma**2) * time_left) + \
                 (2 / self.gamma) * np.log(1 + (self.gamma / self.k))
        
        # 3. Calculate Raw Quotes
        bid_price = reservation_price - (spread / 2)
        ask_price = reservation_price + (spread / 2)
        
        return bid_price, ask_price

def run_simulation():
    # 1. Setup Environment
    book = lob_engine.OrderBook()
    agent = AvellanedaStoikovAgent(risk_aversion=0.5, volatility=2.0)
    
    # Simulation Parameters
    start_price = 10000.0  # Float, representing $100.00
    current_mid_price = start_price
    n_steps = 1000
    dt = 1/1000  # Time step
    
    print(f"{'Step':<5} | {'Mid':<8} | {'Inv':<4} | {'Res Price':<9} | {'Bid':<8} | {'Ask':<8} | {'Spread'}")
    print("-" * 75)

    for t in range(n_steps):
        # --- A. Market Dynamics (Simulate External Price Move) ---
        # Geometric Brownian Motion step: dS = sigma * dW
        shock = np.random.normal(0, agent.sigma)
        current_mid_price += shock
        
        # --- B. Agent Logic ---
        # Calculate theoretical quotes
        bid_f, ask_f = agent.calculate_quotes(current_mid_price)
        
        # QUANTIZATION: Convert Float -> Int64 for the engine
        bid_int = int(round(bid_f))
        ask_int = int(round(ask_f))
        
        # --- C. Execution (The "Bridge") ---
        # 1. Cancel previous orders (in a real system, we'd modify, not cancel/replace)
        if agent.current_orders["bid"]:
            book.cancel_order(agent.current_orders["bid"])
        if agent.current_orders["ask"]:
            book.cancel_order(agent.current_orders["ask"])
            
        # 2. Place new orders
        # IDs: We generate unique IDs using the step count (naive but works for demo)
        bid_id = t * 2 + 1
        ask_id = t * 2 + 2
        
        book.add_order(bid_id, bid_int, 1, True)   # Bid, Size 1
        book.add_order(ask_id, ask_int, 1, False)  # Ask, Size 1
        
        agent.current_orders["bid"] = bid_id
        agent.current_orders["ask"] = ask_id
        
        # --- D. Market Interaction (The "Noise Trader") ---
        # To make this interesting, we need someone to HIT the orders.
        # Let's say there's a 10% chance someone trades against us.
        
        trade_occurred = ""
        if np.random.random() < 0.1:
            # Randomly decide to Buy (hit our Ask) or Sell (hit our Bid)
            if np.random.random() < 0.5:
                # Market Buy -> Hits our Ask -> We sell -> Inventory decreases
                book.match_order(1, True) 
                agent.inventory_q -= 1
                trade_occurred = "SOLD (Inv -1)"
            else:
                # Market Sell -> Hits our Bid -> We buy -> Inventory increases
                book.match_order(1, False)
                agent.inventory_q += 1
                trade_occurred = "BOUGHT (Inv +1)"
                
        # --- E. Reporting ---
        print(f"{t:<5} | {current_mid_price:.2f}   | {agent.inventory_q:<4} | "
              f"{bid_f:.2f}     | {bid_int:<8} | {ask_int:<8} | {trade_occurred}")
        
        # Optional: Sleep to visualize slow-mo
        # time.sleep(0.05)

if __name__ == "__main__":
    run_simulation()
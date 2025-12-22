import numpy as np
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation
import lob_engine
from strategy import AvellanedaStoikovAgent # Import your agent logic

# ==========================================
# 1. The Simulation Wrapper
# ==========================================
class MarketSimulator:
    def __init__(self):
        self.book = lob_engine.OrderBook()
        self.agent = AvellanedaStoikovAgent(risk_aversion=0.5, volatility=2.0)
        self.mid_price = 10000.0
        self.time_step = 0
        
        # History for plotting
        self.history = {
            "time": [],
            "mid_price": [],
            "bid_price": [],
            "ask_price": [],
            "res_price": [],
            "inventory": []
        }

    def step(self):
        """Advances the simulation by one tick"""
        self.time_step += 1
        
        # 1. Market Move (Geometric Brownian Motion)
        shock = np.random.normal(0, self.agent.sigma)
        self.mid_price += shock
        
        # 2. Agent Calculation
        bid_f, ask_f = self.agent.calculate_quotes(self.mid_price)
        bid_int, ask_int = int(bid_f), int(ask_f)
        
        # Reservation price (for visualization only)
        # Re-calculating purely for the plot logic
        res_price = self.mid_price - (self.agent.inventory_q * self.agent.gamma * (self.agent.sigma**2))

        # 3. Execution (Cancel/Replace)
        if self.agent.current_orders["bid"]:
            self.book.cancel_order(self.agent.current_orders["bid"])
        if self.agent.current_orders["ask"]:
            self.book.cancel_order(self.agent.current_orders["ask"])
            
        bid_id = self.time_step * 2 + 1
        ask_id = self.time_step * 2 + 2
        
        self.book.add_order(bid_id, bid_int, 1, True)
        self.book.add_order(ask_id, ask_int, 1, False)
        
        self.agent.current_orders["bid"] = bid_id
        self.agent.current_orders["ask"] = ask_id
        
        # 4. Market Interaction (Random Walk Hits)
        # Higher probability (20%) to make the plot interesting
        if np.random.random() < 0.2:
            if np.random.random() < 0.5:
                self.book.match_order(1, True) # Hit Ask (We Sell)
                self.agent.inventory_q -= 1
            else:
                self.book.match_order(1, False) # Hit Bid (We Buy)
                self.agent.inventory_q += 1

        # 5. Record Data
        self.history["time"].append(self.time_step)
        self.history["mid_price"].append(self.mid_price)
        self.history["bid_price"].append(bid_f)
        self.history["ask_price"].append(ask_f)
        self.history["res_price"].append(res_price)
        self.history["inventory"].append(self.agent.inventory_q)
        
        # Keep buffer small to prevent memory lag (last 100 points)
        max_len = 100
        for key in self.history:
            self.history[key] = self.history[key][-max_len:]

# ==========================================
# 2. The Visualization Logic
# ==========================================
sim = MarketSimulator()




# # Setup Plot
# fig, (ax_price, ax_inv) = plt.subplots(2, 1, figsize=(10, 8), sharex=True)
# plt.style.use('dark_background') # Looks more "Quant"

# def update(frame):
#     # Run 1 simulation step
#     sim.step()
    
#     # Update Price Chart
#     ax_price.clear()
#     ax_price.set_title("Market Dynamics & Market Maker Quotes")
#     ax_price.plot(sim.history["time"], sim.history["mid_price"], label="Mid Price", color="white", alpha=0.5)
#     ax_price.plot(sim.history["time"], sim.history["bid_price"], label="My Bid", color="lime", linestyle="--")
#     ax_price.plot(sim.history["time"], sim.history["ask_price"], label="My Ask", color="red", linestyle="--")
#     ax_price.plot(sim.history["time"], sim.history["res_price"], label="Reservation Price", color="cyan", alpha=0.7)
#     ax_price.legend(loc="upper left")
#     ax_price.grid(True, alpha=0.2)
    
#     # Update Inventory Chart
#     ax_inv.clear()
#     ax_inv.set_title("Inventory Risk")
#     # Color bars based on sign
#     colors = ['lime' if x > 0 else 'red' for x in sim.history["inventory"]]
#     ax_inv.bar(sim.history["time"], sim.history["inventory"], color=colors, alpha=0.7)
#     ax_inv.axhline(0, color='white', linewidth=1)
#     ax_inv.set_ylabel("Net Position")
#     ax_inv.set_ylim(-10, 10) # Fix y-axis to see stress clearly
#     ax_inv.grid(True, alpha=0.2)

# # Run Animation
# ani = FuncAnimation(fig, update, interval=100) # 100ms per frame
# plt.tight_layout()
# plt.show()

plt.style.use("dark_background")

plt.rcParams.update({
    "figure.facecolor": "#0E1117",
    "axes.facecolor": "#0E1117",
    "axes.edgecolor": "#AAAAAA",
    "axes.labelcolor": "#DDDDDD",
    "text.color": "#DDDDDD",
    "xtick.color": "#BBBBBB",
    "ytick.color": "#BBBBBB",
    "grid.color": "#333333",
    "grid.linestyle": "--",
    "grid.alpha": 0.3,
    "legend.frameon": False,
    "font.size": 11
})


fig, (ax_price, ax_inv) = plt.subplots(
    2, 1, figsize=(12, 8), sharex=True,
    gridspec_kw={"height_ratios": [3, 1]}
)

# ---- Price Axis ----
ax_price.set_title("Market Dynamics & Avellaneda–Stoikov Quotes", pad=10)
ax_price.set_ylabel("Price")
ax_price.grid(True)

mid_line, = ax_price.plot([], [], color="white", lw=1.5, alpha=0.6, label="Mid Price")
bid_line, = ax_price.plot([], [], color="#00FF7F", lw=1.2, ls="--", label="Bid Quote")
ask_line, = ax_price.plot([], [], color="#FF4C4C", lw=1.2, ls="--", label="Ask Quote")
res_line, = ax_price.plot([], [], color="#00BFFF", lw=1.2, alpha=0.9, label="Reservation Price")

ax_price.legend(loc="upper left")

# ---- Inventory Axis ----
ax_inv.set_title("Inventory Exposure", pad=8)
ax_inv.set_ylabel("Inventory")
ax_inv.set_xlabel("Time Step")
ax_inv.axhline(0, color="white", lw=1, alpha=0.8)
# ax_inv.set_ylim(-20, 20)
if sim.history["inventory"]:
    max_inv = max(abs(q) for q in sim.history["inventory"])
else:
    max_inv = 0

bucket = 10 * (max_inv // 10 + 1)

ax_inv.set_ylim(-bucket, bucket)

ax_inv.grid(True)


def update(frame):
    sim.step()

    t = sim.history["time"]

    # Update price lines
    mid_line.set_data(t, sim.history["mid_price"])
    bid_line.set_data(t, sim.history["bid_price"])
    ask_line.set_data(t, sim.history["ask_price"])
    res_line.set_data(t, sim.history["res_price"])

    # ax_price.set_xlim(min(t), max(t))
    if len(t) > 1:
        ax_price.set_xlim(t[0], t[-1])

    ax_price.set_ylim(
        min(sim.history["bid_price"]) - 5,
        max(sim.history["ask_price"]) + 5
    )

    # Update inventory bars
    # ax_inv.collections.clear()
    for bar in ax_inv.patches:
        bar.remove()

    colors = ["#00FF7F" if q > 0 else "#FF4C4C" for q in sim.history["inventory"]]
    ax_inv.bar(t, sim.history["inventory"], color=colors, alpha=0.8, width=0.8)

    return mid_line, bid_line, ask_line, res_line

ani = FuncAnimation(
    fig,
    update,
    interval=100,
    blit=False,
    cache_frame_data=False
)


plt.tight_layout(pad=2)
plt.show()

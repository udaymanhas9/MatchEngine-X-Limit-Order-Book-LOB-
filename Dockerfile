# ==========================================
# Stage 1: The Builder
# Compiles the C++ Engine. Heavy tools (g++, cmake) live here.
# ==========================================
FROM python:3.10-slim AS builder

# 1. Install Build Dependencies
# - build-essential: gcc, g++, make
# - cmake: for build configuration
# - git: to fetch pybind11 (if not vendored)
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# 2. Copy Source Code
COPY . .

# 3. Build the C++ Extension
# We build inside /app/build
RUN mkdir build && cd build && \
    cmake .. && \
    make -j$(nproc)

# ==========================================
# Stage 2: The Runtime
# Lightweight. Only contains Python, the compiled .so, and scripts.
# ==========================================
FROM python:3.10-slim

WORKDIR /app

# 1. Install Python Dependencies
# We use --no-cache-dir to keep the image small
RUN pip install --no-cache-dir numpy matplotlib

# 2. Copy Artifacts from Builder Stage
# We grab the compiled shared object (.so) from the previous stage
COPY --from=builder /app/build/*.so /app/

# 3. Copy Python Strategies
COPY python/strategy.py .
COPY python/dashboard.py . 

# 4. Set the Default Command
# We default to the text-based strategy because GUI (matplotlib) 
# requires complex X11 forwarding in Docker.
CMD ["python", "strategy.py"]
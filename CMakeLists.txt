cmake_minimum_required(VERSION 3.14)
project(lob_engine)

# 1. Set C++ Standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 2. Optimization Flags (CRITICAL for HFT)
# -O3: Aggressive optimization
# -march=native: Use instructions specific to your CPU (e.g., AVX2/NEON)
if(MSVC)
    add_compile_options(/O2)
else()
    add_compile_options(-O3 -march=native -fPIC)
endif()

# 3. Fetch Pybind11 automatically
include(FetchContent)
FetchContent_Declare(
  pybind11
  GIT_REPOSITORY https://github.com/pybind/pybind11.git
  GIT_TAG        v2.11.1
)
FetchContent_MakeAvailable(pybind11)

# 4. Create the Python Module
# Note: "lob_engine" matches the name in PYBIND11_MODULE inside bindings.cpp
pybind11_add_module(lob_engine bindings/bindings.cpp OrderBook.cpp)

# 5. (Optional) Keep the standalone C++ executable for debugging
add_executable(lob_test main.cpp OrderBook.cpp)
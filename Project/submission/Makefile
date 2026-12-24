# Shared release flags and sources
CXX = g++
CPPFLAGS = -Isrc
CXXFLAGS = -std=c++11 -O2 -Wall -Wextra -pedantic -pthread
CORE = src/bmp.cpp src/resize.cpp
# Optional local AddressSanitizer runtime
ASAN_LIBDIR ?= $(realpath ../work/asan/usr/lib64)
# Use the same directory when linking and running
ASAN_LINK = $(if $(ASAN_LIBDIR),-L$(ASAN_LIBDIR) -Xlinker -rpath -Xlinker $(ASAN_LIBDIR))
ASAN_FLAGS = -std=c++11 -O1 -g -Wall -Wextra -pedantic -pthread -fsanitize=address -fno-omit-frame-pointer

# Run these targets even if names collide
.PHONY: all test bench asan
all: build/resize

# Create the output directory on demand
build:
	mkdir -p $@

# Build the resizer after the directory exists
build/resize: src/main.cpp $(CORE) src/image.h | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) src/main.cpp $(CORE) -o $@

# Boundary tests call the mapping function directly
build/clamp: tests/clamp.cpp src/resize.cpp src/image.h | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) tests/clamp.cpp src/resize.cpp -o $@

# Boundary, basic and additional pixel checks
test: build/resize build/clamp
	./build/clamp
	python3 tests/basic.py ./build/resize
	python3 tests/bonus.py ./build/resize

# Benchmark the same resizing code without file access
build/bench: experiments/bench.cpp src/resize.cpp src/image.h | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) experiments/bench.cpp src/resize.cpp -o $@

# Raw timings, median chart and method comparisons
bench: build/bench
	./build/bench > build/timings.csv
	python3 experiments/plot.py build/timings.csv build/timings.svg
	./build/bench compare > build/speedups.csv

# Instrument both test executables for memory errors
build/resize-asan: src/main.cpp $(CORE) src/image.h | build
	$(CXX) $(CPPFLAGS) $(ASAN_FLAGS) src/main.cpp $(CORE) $(ASAN_LINK) -o $@

build/clamp-asan: tests/clamp.cpp src/resize.cpp src/image.h | build
	$(CXX) $(CPPFLAGS) $(ASAN_FLAGS) tests/clamp.cpp src/resize.cpp $(ASAN_LINK) -o $@

# Check leaks and stop on the first memory error
asan: build/resize-asan build/clamp-asan
	ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 python3 tests/basic.py ./build/resize-asan
	ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 python3 tests/bonus.py ./build/resize-asan --clamp ./build/clamp-asan

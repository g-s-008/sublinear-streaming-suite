CXX := g++
CXXFLAGS := -O3 -std=c++17 -Wall -Wextra -Iinclude

all: benchmark

benchmark: src/benchmark.cpp include/*.hpp
	$(CXX) $(CXXFLAGS) src/benchmark.cpp -o benchmark

run: benchmark
	./benchmark

clean:
	rm -f benchmark results/*.csv results/*.png
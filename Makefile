CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2 -Iinclude

all: build/demo build/tests

build/demo: src/main.cpp src/packet.cpp include/*.hpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/main.cpp src/packet.cpp -o $@

build/tests: tests/test_main.cpp src/packet.cpp include/*.hpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) tests/test_main.cpp src/packet.cpp -o $@

test: build/tests
	./build/tests

run: build/demo
	./build/demo

clean:
	rm -rf build

.PHONY: all test run clean

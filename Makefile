CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Werror -pedantic -O2
CPPFLAGS += -Isrc
.PHONY: all test clean
all: build/hello_world build/monitor

build:
	mkdir -p build

build/hello_world: examples/hello_world.cpp src/frame.h src/radio.h src/target/locallink/radio.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) examples/hello_world.cpp src/target/locallink/radio.cpp -o $@

build/monitor: tools/monitor.cpp src/radio.h src/target/locallink/radio.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -DRADIO_RX_ONLY tools/monitor.cpp src/target/locallink/radio.cpp -o $@

build/mac_test: test/mac.cpp src/frame.h src/radio.h | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) test/mac.cpp -o $@

test: all build/mac_test
	./build/mac_test
	python3 test/test.py
	sh test/frame.sh
	sh test/broadcast.sh
	python3 test/acceptance.py

clean:
	rm -rf build

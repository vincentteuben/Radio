CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Werror -pedantic -O2
CPPFLAGS += -Isrc
.PHONY: all test clean
all: build/hello_world build/monitor build/cybernet_station

build:
	mkdir -p build

build/hello_world: examples/hello_world.cpp src/frame.h src/radio.h src/target/locallink/radio.cpp src/mac_wait.h | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) examples/hello_world.cpp src/target/locallink/radio.cpp -o $@

build/monitor: tools/monitor.cpp src/radio.h src/target/locallink/radio.cpp src/mac_wait.h | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -DRADIO_RX_ONLY tools/monitor.cpp src/target/locallink/radio.cpp -o $@

build/mac_test: test/mac.cpp src/frame.h src/radio.h src/mac.h src/mac_wait.h | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) test/mac.cpp -o $@

build/mac_station: test/mac_station.cpp src/mac.h src/mac_wait.h src/frame.h src/radio.h src/target/locallink/radio.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -pthread test/mac_station.cpp src/target/locallink/radio.cpp -o $@

build/mac_null_station: test/mac_station.cpp src/mac.h src/mac_wait.h src/frame.h src/target/null/radio.cpp src/target/null/radio_null.h src/radio.h | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -DRADIO_NULL_TEST -Isrc/target/null test/mac_station.cpp src/target/null/radio.cpp -o $@

build/ack_station: test/ack_station.cpp src/mac.h src/mac_wait.h src/frame.h src/target/locallink/radio.cpp src/radio.h | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) test/ack_station.cpp src/target/locallink/radio.cpp -o $@

build/ack_null_station: test/ack_station.cpp src/mac.h src/mac_wait.h src/frame.h src/target/null/radio.cpp src/radio.h src/target/null/radio_null.h | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -DRADIO_NULL_TEST -Isrc/target/null test/ack_station.cpp src/target/null/radio.cpp -o $@

build/ack_test: test/ack.cpp src/mac.h src/mac_wait.h src/frame.h src/radio.h | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) test/ack.cpp -o $@

build/cybernet_station: tools/cybernet_station.cpp src/mac.h src/mac_wait.h src/frame.h src/radio.h | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) tools/cybernet_station.cpp -o $@

test: all build/mac_test build/mac_station build/mac_null_station build/ack_station build/ack_null_station build/ack_test
	./build/mac_test
	./build/ack_test
	python3 test/test.py
	sh test/frame.sh
	sh test/broadcast.sh
	python3 test/acceptance.py
	timeout 120 python3 test/mac_complete.py
	timeout 30 python3 test/ack.py
	python3 test/cybernet.py

clean:
	rm -rf build

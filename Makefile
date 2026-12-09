CXX ?= c++
.PHONY: test
test:
	mkdir -p .host-build
	$(CXX) -std=c++17 -Wall -Wextra -Werror -Iinclude src/protocol.cpp tests/protocol_test.cpp -o .host-build/protocol_test
	.host-build/protocol_test

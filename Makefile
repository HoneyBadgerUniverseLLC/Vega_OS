CXX ?= c++
SWIFTC ?= swiftc
HOST_OS := $(shell uname -s)
.PHONY: test
ifeq ($(HOST_OS),Darwin)
.PHONY: keychain-store
keychain-store: .host-build/vega-keychain-store
.host-build/vega-keychain-store: tools/vega_keychain_store.swift
	mkdir -p .host-build
	$(SWIFTC) -O tools/vega_keychain_store.swift -o $@
test: keychain-store
endif
test:
	mkdir -p .host-build
	$(CXX) -std=c++17 -Wall -Wextra -Werror -Iinclude tests/pilot_session_test.cpp -o .host-build/pilot_session_test
	.host-build/pilot_session_test
	$(CXX) -std=c++17 -Wall -Wextra -Werror -Iinclude src/app_core.cpp src/pilot_files.cpp tests/pilot_files_test.cpp -o .host-build/pilot_files_test
	.host-build/pilot_files_test
	$(CXX) -std=c++17 -Wall -Wextra -Werror -Iinclude tests/pilot_conformance.cpp -o .host-build/pilot_conformance
	python3 tests/pilot_conformance.py
	$(CXX) -std=c++17 -Wall -Wextra -Werror -Iinclude src/protocol.cpp tests/protocol_test.cpp -o .host-build/protocol_test
	.host-build/protocol_test
	$(CC) -std=c11 -Wall -Wextra -Werror apps/tesseragrid/engine_test.c -o .host-build/tessera_engine_test
	.host-build/tessera_engine_test
	$(CXX) -std=c++17 -Wall -Wextra -Werror -c apps/tesseragrid/tessera_app.cpp -o .host-build/tessera_app.o
	$(CXX) -std=c++17 -Wall -Wextra -Werror -Iinclude src/app_core.cpp tests/app_core_test.cpp -o .host-build/app_core_test
	.host-build/app_core_test

	$(CXX) -std=c++17 -Wall -Wextra -Werror -Iinclude src/unix_shell.cpp tests/unix_shell_test.cpp -o .host-build/unix_shell_test
	.host-build/unix_shell_test

	$(CXX) -std=c++17 -Wall -Wextra -Werror -Imain tests/memory_policy_test.cpp -o .host-build/memory_policy_test
	.host-build/memory_policy_test

	PYTHONDONTWRITEBYTECODE=1 python3 tests/remote_client_test.py
	PYTHONDONTWRITEBYTECODE=1 python3 tests/usb_pair_test.py

	PYTHONDONTWRITEBYTECODE=1 python3 tests/transfer_client_test.py

	$(CXX) -std=c++17 -Wall -Wextra -Werror -Iinclude src/reversi.cpp tests/reversi_test.cpp -o .host-build/reversi_test
	.host-build/reversi_test

	$(CXX) -std=c++17 -Wall -Wextra -Werror -Iinclude tests/life_stripe_test.cpp -o .host-build/life_stripe_test
	.host-build/life_stripe_test

	$(CXX) -std=c++17 -Wall -Wextra -Werror -Imain tests/graphics_layout_test.cpp -o .host-build/graphics_layout_test
	.host-build/graphics_layout_test

	$(CXX) -std=c++17 -Wall -Wextra -Werror -Imain tests/burrows_session_test.cpp -o .host-build/burrows_session_test
	.host-build/burrows_session_test

	$(CXX) -std=c++17 -Wall -Wextra -Werror -Imain tests/pointer_test.cpp -o .host-build/pointer_test
	.host-build/pointer_test

	$(CXX) -std=c++17 -Wall -Wextra -Werror -Iinclude tests/theme_policy_test.cpp -o .host-build/theme_policy_test
	.host-build/theme_policy_test

	$(CXX) -std=c++17 -Wall -Wextra -Werror -Iinclude tests/rfb_wire_test.cpp -o .host-build/rfb_wire_test
	.host-build/rfb_wire_test

	$(CXX) -std=c++17 -Wall -Wextra -Werror -Itests/vnc_stubs -Imain -Iinclude main/vnc_lab.cpp tests/vnc_session_test.cpp -o .host-build/vnc_session_test
	.host-build/vnc_session_test

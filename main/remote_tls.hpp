// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
#include <cstdint>
bool tls_configure(const uint8_t* key, size_t len);
void tls_shutdown();
bool tls_accept(int fd);
void tls_disconnect();
// Return 1 for success, 0 for retry, -1 for failure.
int tls_handshake();
int tls_read(unsigned char* dst, size_t len);
// Positive bytes written, zero for retry, negative for failure.
int tls_write(const char* data, size_t len);

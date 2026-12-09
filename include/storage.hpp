// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
bool read_boot_banner(char* output, std::size_t capacity);
bool mount_system_card();

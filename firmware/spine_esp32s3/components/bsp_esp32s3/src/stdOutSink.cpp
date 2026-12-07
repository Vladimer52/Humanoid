/*
 * Copyright (c) 2026 Vladimir Makarov
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "stdOutSink.hpp"

void bsp::StdOutSink::Write(const char* data, size_t len) noexcept { fwrite(data, 1, len, stdout); }

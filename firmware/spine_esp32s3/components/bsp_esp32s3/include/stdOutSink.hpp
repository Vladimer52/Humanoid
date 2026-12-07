/*
 * Copyright (c) 2026 Vladimir Makarov
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include "logger.hpp"
#include <cstdio>

namespace bsp {
class StdOutSink final : public sys::log::ILogSink {
  public:
    void Write(const char* data, size_t len) noexcept override;
};
} // namespace bsp

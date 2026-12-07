/*
 * Copyright (c) 2026 Vladimir Makarov
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include <cstdint>
#include <expected>

namespace sys {

#define RETURN_IF_ERROR(expr)                                                                      \
    do {                                                                                           \
        auto _r = (expr);                                                                          \
        if (!_r)                                                                                   \
            return std::unexpected(_r.error());                                                    \
    } while (0)

enum class Domain : uint8_t {
    kNone = 0,
    kSystem,
    kProto,
    kUsbCdc,
    kUartBus,
    kServo,
    kImu,
    kFsr,
    kMotion,
    kSafety,
};

enum class Severity : uint8_t {
    kRecoverable = 0, // A single failure can be repeated / ignored (e.g., 1 corrupted CRC)
    kDegraded = 1,    // Requires a transition to MODE_DAMPING
    kFatal = 2,       // Immediate MODE_ESTOP
};

enum class ErrorCode : uint16_t {
    kOk = 0,
    kInvalidArgument,
    kNotInitialized,
    kBusy,
    kTimeout,
    kBufferOverflow,
    kCrcMismatch,
    kFramingError,
    kSeqGap,
    kHwFault,
    kBusCollision,
    kOutOfRange,
    kOverTemperature,
    kOverCurrent,
    kEStopTriggered,
};

struct [[nodiscard]] Error {
    Domain domain{Domain::kNone};
    Severity severity{Severity::kRecoverable};
    ErrorCode code{ErrorCode::kOk};

    constexpr bool Ok() const noexcept { return code == ErrorCode::kOk; }
    constexpr explicit operator bool() const noexcept { return !Ok(); }
    // packing in the 32 bit word for sending
    constexpr uint32_t Pack() const noexcept {
        return (static_cast<uint32_t>(domain) << 24) | (static_cast<uint32_t>(severity) << 16) |
               static_cast<uint32_t>(code);
    }
    // fabricated error
    static constexpr Error Make(Domain domain, Severity severity, ErrorCode code) noexcept {
        return Error{domain, severity, code};
    }

    template <typename T> using Result = std::expected<T, Error>;
    using Status = std::expected<void, Error>;
};

} // namespace sys

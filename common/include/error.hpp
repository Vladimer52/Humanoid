/*
 * Copyright (c) 2026 Vladimir Makarov
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include "error_codes.h"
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
    kNone = SYS_DOMAIN_NONE,
    kSystem = SYS_DOMAIN_SYSTEM,
    kProto = SYS_DOMAIN_PROTO,
    kUsbCdc = SYS_DOMAIN_USB_CDC,
    kUartBus = SYS_DOMAIN_UART_BUS,
    kServo = SYS_DOMAIN_SERVO,
    kImu = SYS_DOMAIN_IMU,
    kFsr = SYS_DOMAIN_FSR,
    kMotion = SYS_DOMAIN_MOTION,
    kSafety = SYS_DOMAIN_SAFETY,
    kSpiBus = SYS_DOMAIN_SPI_BUS,
};

enum class Severity : uint8_t {
    kRecoverable = SYS_SEVERITY_RECOVERABLE, // A single failure can be repeated / ignored
    kDegraded = SYS_SEVERITY_DEGRADED,       // Requires a transition to MODE_DAMPING
    kFatal = SYS_SEVERITY_FATAL,             // Immediate MODE_ESTOP
    kInfo = SYS_SEVERITY_INFO,
};

enum class ErrorCode : uint16_t {
    kOk = SYS_ERR_OK,
    kInvalidArgument = SYS_ERR_INVALID_ARG,
    kNotInitialized = SYS_ERR_NOT_INITIALIZED,
    kBusy = SYS_ERR_BUSY,
    kTimeout = SYS_ERR_TIMEOUT,
    kBufferOverflow = SYS_ERR_BUFFER_OVERFLOW,
    kCrcMismatch = SYS_ERR_CRC_MISMATCH,
    kFramingError = SYS_ERR_FRAMING_ERROR,
    kSeqGap = SYS_ERR_SEQ_GAP,
    kHwFault = SYS_ERR_HW_FAULT,
    kBusCollision = SYS_ERR_BUS_COLLISION,
    kOutOfRange = SYS_ERR_OUT_OF_RANGE,
    kOverTemperature = SYS_ERR_OVER_TEMPERATURE,
    kOverCurrent = SYS_ERR_OVER_CURRENT,
    kEStopTriggered = SYS_ERR_E_STOP_TRIGGERED,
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

    // unpacking 32-bit raw error from C HAL
    static constexpr Error FromRaw(sys_err_raw_t raw) noexcept {
        const auto raw_dom = static_cast<sys_domain_t>((raw >> 24) & 0xFFU);
        const auto raw_sev = static_cast<sys_severity_t>((raw >> 16) & 0xFFU);
        const auto raw_err = static_cast<sys_error_code_t>(raw & 0xFFFFU);

        return Error{
            raw_dom <= SYS_DOMAIN_SPI_BUS ? static_cast<Domain>(raw_dom) : Domain::kNone,
            raw_sev <= SYS_SEVERITY_FATAL ? static_cast<Severity>(raw_sev) : Severity::kFatal,
            raw_err <= SYS_ERR_ESTOP_TRIGGERED ? static_cast<ErrorCode>(raw_err)
                                               : ErrorCode::kHwFault,
        };
    }
};

template <typename T> using Result = std::expected<T, Error>;
using Status = std::expected<void, Error>;

} // namespace sys

/*
 * Copyright (c) 2026 Vladimir Makarov
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once
#include "error.hpp"
#include <cstdarg>
#include <cstddef>
#include <cstdint>

namespace sys::log {
enum class Level : uint8_t {
    kTrace = 0,
    kDebug,
    kInfo,
    kWarning,
    kError,
    kFatal,
};

class ILogSink {
  public:
    virtual ~ILogSink() = default;
    virtual void Write(const char* data, size_t size) noexcept = 0;
};

struct Config {
    Level min_level{Level::kInfo};
    ILogSink* sink{nullptr};
};

/// @brief inititialize static ring buffer logger with config
/// @param config
void Init(const Config& config) noexcept;
Level GetLevel() noexcept;
void SetLevel(Level level) noexcept;

/// @brief main function to write log messages to the ring buffer
/// @param level
/// @param domain
/// @param line
/// @param fmt
/// @param
void LogWrite(Level level, Domain domain, uint32_t line, const char* fmt, ...) noexcept
    __attribute__((format(printf, 4, 5)));

/// @brief Specialized overload for quick logging of struct Error without formatting
/// @param level
/// @param err
/// @param line
/// @param msg
void LogError(Level level, Error err, uint32_t line, const char* msg = "") noexcept;

size_t Flush() noexcept;

uint32_t GetDroppedCount() noexcept;

} // namespace sys::log

#define LOG_INFO(domain, fmt, ...)                                                                 \
    ::sys::log::LogWrite(::sys::log::Level::kInfo, domain, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_WARN(domain, fmt, ...)                                                                 \
    ::sys::log::LogWrite(::sys::log::Level::kWarning, domain, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_ERROR(domain, fmt, ...)                                                                \
    ::sys::log::LogWrite(::sys::log::Level::kError, domain, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_ERR_OBJ(err, msg) ::sys::log::LogError(::sys::log::Level::kError, err, __LINE__, msg)

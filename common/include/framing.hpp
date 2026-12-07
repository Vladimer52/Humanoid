/*
 * Copyright (c) 2026 Vladimir Makarov
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include "error.hpp"
#include <cstdint>
#include <span>
#include <stddef.h>

#define MAX_PAYLOAD_SIZE (256UL)

namespace proto {
inline constexpr uint8_t kFrameDelimiter = 0x00;
inline constexpr size_t kCrcSize = sizeof(uint32_t);
inline constexpr size_t kMaxPayloadSize = MAX_PAYLOAD_SIZE;

/// @brief Worst case of COBS: +1 byte for every 254 bytes of data + 1 service header + 0x00
/// @param raw_len
/// @return
constexpr size_t MaxEncodedSize(size_t raw_len) noexcept { return raw_len + (raw_len / 254) + 2; }

inline constexpr size_t kMaxWireFrameSize = MaxEncodedSize(kMaxPayloadSize + kCrcSize);

[[nodiscard]] uint32_t CalcCrc32(std::span<const uint8_t> data) noexcept;

// Packages payload: counts CRC32_LE, encodes (payload + crc) in COBS and puts 0x00 at the end.
// Returns the subspan of the recorded part of out_wire, ready to be sent to write().
[[nodiscard]] sys::Result<std::span<const uint8_t>> PackFrame(std::span<const uint8_t> payload,
                                                              std::span<uint8_t> out_wire) noexcept;

[[nodiscard]] sys::Result<std::span<const uint8_t>>
UnpackFrame(std::span<const uint8_t> encoded_frame, std::span<uint8_t> out_payload) noexcept;

} // namespace proto

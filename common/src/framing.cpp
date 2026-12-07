/*
 * Copyright (c) 2026 Vladimir Makarov
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "framing.hpp"
#include <array>

#ifdef ESP_PLATFORM
#include <esp_rom_crc.h>
#endif
#include <cstring>
namespace {
consteval std::array<uint32_t, MAX_PAYLOAD_SIZE> MakeCrc32Table() noexcept {
    std::array<uint32_t, MAX_PAYLOAD_SIZE> table{};
    for (uint32_t i = 0; i < MAX_PAYLOAD_SIZE; i++) {
        uint32_t crc = i;
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 1) ? ((crc >> 1) ^ 0xEDB88320) : (crc >> 1);
        }
        table[i] = crc;
    }
    return table;
}

#ifndef ESP_PLATFORM
inline constexpr auto kCrc32Table = MakeCrc32Table();
#endif

sys::Result<size_t> CobsEncode(std::span<const uint8_t> raw, std::span<uint8_t> out) noexcept {
    if (out.empty()) {
        return std::unexpected(sys::Error::Make(sys::Domain::kProto, sys::Severity::kRecoverable,
                                                sys::ErrorCode::kBufferOverflow));
    }

    size_t write_idx = 1; // Индекс текущей позиции записи (0-й байт зарезервирован под первый code)
    size_t code_idx = 0;  // Позиция, куда запишем длину текущего блока ненулевых байт
    uint8_t code = 1;

    for (uint8_t byte : raw) {
        if (byte == 0) {
            out[code_idx] = code;
            if (write_idx >= out.size()) {
                return std::unexpected(sys::Error::Make(sys::Domain::kProto,
                                                        sys::Severity::kRecoverable,
                                                        sys::ErrorCode::kBufferOverflow));
            }
            code_idx = write_idx++;
            code = 1;
        } else {
            if (write_idx >= out.size()) {
                return std::unexpected(sys::Error::Make(sys::Domain::kProto,
                                                        sys::Severity::kRecoverable,
                                                        sys::ErrorCode::kBufferOverflow));
            }
            out[write_idx++] = byte;
            ++code;

            // Достигли лимита блока (254 ненулевых байта подряд) — закрываем блок кодом 0xFF
            if (code == 0xFF) {
                out[code_idx] = code;
                if (write_idx >= out.size()) {
                    return std::unexpected(sys::Error::Make(sys::Domain::kProto,
                                                            sys::Severity::kRecoverable,
                                                            sys::ErrorCode::kBufferOverflow));
                }
                code_idx = write_idx++;
                code = 1;
            }
        }
    }

    out[code_idx] = code;
    return write_idx;
}

// Декодирует COBS-кадр (уже без завершающего 0x00) в out.
// Поддерживает работу in-place (когда encoded.data() == out.data()).
sys::Result<size_t> CobsDecode(std::span<const uint8_t> encoded, std::span<uint8_t> out) noexcept {
    if (encoded.empty()) {
        return std::unexpected(sys::Error::Make(sys::Domain::kProto, sys::Severity::kRecoverable,
                                                sys::ErrorCode::kFramingError));
    }

    size_t read_idx = 0;
    size_t write_idx = 0;

    while (read_idx < encoded.size()) {
        const uint8_t code = encoded[read_idx++];
        if (code == 0) {
            return std::unexpected(sys::Error::Make(
                sys::Domain::kProto, sys::Severity::kRecoverable, sys::ErrorCode::kFramingError));
        }

        const size_t data_len = static_cast<size_t>(code - 1U);
        if (read_idx + data_len > encoded.size()) {
            return std::unexpected(sys::Error::Make(
                sys::Domain::kProto, sys::Severity::kRecoverable, sys::ErrorCode::kFramingError));
        }
        if (write_idx + data_len > out.size()) {
            return std::unexpected(sys::Error::Make(
                sys::Domain::kProto, sys::Severity::kRecoverable, sys::ErrorCode::kBufferOverflow));
        }

        for (size_t i = 0; i < data_len; ++i) {
            const uint8_t byte = encoded[read_idx++];
            if (byte == 0) {
                // Внутри COBS-тела не может встречаться разделитель 0x00
                return std::unexpected(sys::Error::Make(sys::Domain::kProto,
                                                        sys::Severity::kRecoverable,
                                                        sys::ErrorCode::kFramingError));
            }
            out[write_idx++] = byte;
        }

        // Если блок не полный (< 254 байт) и это не конец кадра — восстанавливаем удаленный 0x00
        if (code < 0xFF && read_idx < encoded.size()) {
            if (write_idx >= out.size()) {
                return std::unexpected(sys::Error::Make(sys::Domain::kProto,
                                                        sys::Severity::kRecoverable,
                                                        sys::ErrorCode::kBufferOverflow));
            }
            out[write_idx++] = 0x00;
        }
    }

    return write_idx;
}
} // namespace

namespace proto {
uint32_t CalcCrc32(std::span<const uint8_t> data) noexcept {
    if (data.empty())
        return 0;
#ifdef ESP_PLATFORM
    return esp_rom_crc32_le(0, data.data(), data.size());
#else
    uint32_t crc = 0xFFFFFFFF;
    for (uint8_t byte : data) {
        crc = (crc >> 8) ^ kCrc32Table[(crc ^ byte) & 0xFF];
    }
    return crc ^ 0xFFFFFFFF;
#endif
}

sys::Result<std::span<const uint8_t>> PackFrame(std::span<const uint8_t> payload,
                                                std::span<uint8_t> out_wire) noexcept {
    if (payload.size() > kMaxPayloadSize) {
        return std::unexpected(sys::Error::Make(sys::Domain::kProto, sys::Severity::kRecoverable,
                                                sys::ErrorCode::kInvalidArgument));
    }

    // 1. Собираем на стеке [payload || CRC32_LE]
    std::array<uint8_t, kMaxPayloadSize + kCrcSize> raw_buf{};
    if (!payload.empty()) {
        std::memcpy(raw_buf.data(), payload.data(), payload.size());
    }

    const uint32_t crc = CalcCrc32(payload);
    const size_t crc_offset = payload.size();
    raw_buf[crc_offset + 0] = static_cast<uint8_t>(crc & 0xFFU);
    raw_buf[crc_offset + 1] = static_cast<uint8_t>((crc >> 8U) & 0xFFU);
    raw_buf[crc_offset + 2] = static_cast<uint8_t>((crc >> 16U) & 0xFFU);
    raw_buf[crc_offset + 3] = static_cast<uint8_t>((crc >> 24U) & 0xFFU);

    // 2. Кодируем в COBS
    const auto raw_span = std::span<const uint8_t>{raw_buf.data(), payload.size() + kCrcSize};
    const auto enc_res = CobsEncode(raw_span, out_wire);
    if (!enc_res) {
        return std::unexpected(enc_res.error());
    }

    // 3. Дописываем финальный маркер конца кадра 0x00
    const size_t encoded_len = *enc_res;
    if (encoded_len + 1 > out_wire.size()) {
        return std::unexpected(sys::Error::Make(sys::Domain::kProto, sys::Severity::kRecoverable,
                                                sys::ErrorCode::kBufferOverflow));
    }
    out_wire[encoded_len] = kFrameDelimiter;

    return out_wire.subspan(0, encoded_len + 1);
}

sys::Result<std::span<const uint8_t>> UnpackFrame(std::span<const uint8_t> encoded_frame,
                                                  std::span<uint8_t> out_payload) noexcept {
    // 1. Декодируем COBS -> получаем [payload || CRC32_LE]
    const auto dec_res = CobsDecode(encoded_frame, out_payload);
    if (!dec_res) {
        return std::unexpected(dec_res.error());
    }

    const size_t decoded_len = *dec_res;
    if (decoded_len < kCrcSize) {
        return std::unexpected(sys::Error::Make(sys::Domain::kProto, sys::Severity::kRecoverable,
                                                sys::ErrorCode::kFramingError));
    }

    // 2. Отделяем полезную нагрузку от 4 байт CRC32 и сверяем контрольную сумму
    const size_t payload_len = decoded_len - kCrcSize;
    const auto payload_span = std::span<const uint8_t>{out_payload.data(), payload_len};

    const uint32_t rx_crc = static_cast<uint32_t>(out_payload[payload_len + 0]) |
                            (static_cast<uint32_t>(out_payload[payload_len + 1]) << 8U) |
                            (static_cast<uint32_t>(out_payload[payload_len + 2]) << 16U) |
                            (static_cast<uint32_t>(out_payload[payload_len + 3]) << 24U);

    if (rx_crc != CalcCrc32(payload_span)) {
        return std::unexpected(sys::Error::Make(sys::Domain::kProto, sys::Severity::kRecoverable,
                                                sys::ErrorCode::kCrcMismatch));
    }

    return payload_span;
}
} // namespace proto

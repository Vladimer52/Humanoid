

#include "logger.hpp"
#include <atomic>
#include <cstdio>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>

namespace {
constexpr size_t kRingSize = 64;
constexpr size_t kRingMask = kRingSize - 1;

struct LogEntry {
    int64_t timestamp_us{0};
    sys::log::Level level{sys::log::Level::kInfo};
    sys::Domain domain{sys::Domain::kNone};
    uint8_t core_id{0};
    uint32_t line{0};
    char text[128]{0};
};

struct RingState {
    LogEntry buffer[kRingSize]{};
    size_t head{0};
    size_t tail{0};
    std::atomic<uint32_t> dropped{0};
    sys::log::ILogSink* sink{nullptr};
    std::atomic<sys::log::Level> min_level{sys::log::Level::kInfo};
    portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
};
RingState ring_state;
} // namespace

namespace {
// @brief A RAII-style guard for a spinlock that automatically releases the lock when it goes out of
// scope.
class SpinLockGuard {
  public:
    explicit SpinLockGuard(portMUX_TYPE& mux) noexcept : mux_(mux) {
        if (xPortInIsrContext()) {
            portENTER_CRITICAL_ISR(&mux_);
            is_isr = true;
        } else {
            portENTER_CRITICAL(&mux_);
        }
    }

    ~SpinLockGuard() noexcept {
        if (is_isr) {
            portEXIT_CRITICAL_ISR(&mux_);
        } else {
            portEXIT_CRITICAL(&mux_);
        }
    }

    SpinLockGuard(const SpinLockGuard&) = delete;
    SpinLockGuard& operator=(const SpinLockGuard&) = delete;

  private:
    portMUX_TYPE& mux_;
    bool is_isr{false};
};
} // namespace
/*
On the ESP32-S3, reading and writing a 32‑bit atomic with std::memory_order_relaxed are compiled
into a single machine instruction l32i/s32i without any locking.
*/
sys::log::Level sys::log::GetLevel() noexcept {
    return ring_state.min_level.load(std::memory_order_relaxed);
}

void sys::log::SetLevel(sys::log::Level lvl) noexcept {
    ring_state.min_level.store(lvl, std::memory_order_relaxed);
}

uint32_t sys::log::GetDroppedCount() noexcept {
    return ring_state.dropped.load(std::memory_order_relaxed);
}

void sys::log::LogWrite(sys::log::Level level, Domain domain, uint32_t line, const char* fmt,
                        ...) noexcept {
    if (level < sys::log::GetLevel()) {
        return;
    }

    LogEntry entry;
    entry.timestamp_us = esp_timer_get_time();
    entry.level = level;
    entry.domain = domain;
    entry.core_id = xPortGetCoreID();
    entry.line = line;

    va_list args;
    va_start(args, fmt);
    vsnprintf(entry.text, sizeof(entry.text), fmt, args);
    va_end(args);

    {
        SpinLockGuard lock(ring_state.mux);
        const size_t next_head = (ring_state.head + 1) & kRingMask;
        if (next_head == ring_state.tail) {
            ring_state.dropped.fetch_add(1, std::memory_order_relaxed);
        } else {
            ring_state.buffer[ring_state.head] = entry;
            ring_state.head = next_head;
        }
    }
}

size_t sys::log::Flush() noexcept {
    if (ring_state.sink == nullptr)
        return 0;

    size_t flushed_count = 0;
    char out_line[176];

    while (true) {
        LogEntry item;

        {
            SpinLockGuard lock(ring_state.mux);
            if (ring_state.head == ring_state.tail) {
                break; // buffer is empty, return from while
            }

            item = ring_state.buffer[ring_state.tail];
            ring_state.tail = (ring_state.tail + 1) & kRingMask;
        }

        int len = snprintf(out_line, sizeof(out_line),
                           "[%" PRId64 " us][C%u][L%d][D%d:%" PRIu32 "] %s\r\n", item.timestamp_us,
                           item.core_id, static_cast<int>(item.level),
                           static_cast<int>(item.domain), item.line, item.text);

        if (len > 0) {
            size_t write_len = static_cast<size_t>(len) < sizeof(out_line)
                                   ? static_cast<size_t>(len)
                                   : sizeof(out_line) - 1;
            ring_state.sink->Write(out_line, write_len);
        }
        ++flushed_count;
    }
    return flushed_count;
}

void sys::log::Init(const Config& cfg) {
    SpinLockGuard lock(ring_state.mux);
    ring_state.head = 0;
    ring_state.tail = 0;
    ring_state.sink = cfg.sink;
    SetLevel(cfg.min_level);
}

void sys::log::LogError(Level level, Error err, uint32_t line, const char* msg) noexcept {
    LogWrite(level, err.domain, line, "err=0x%08lX (code=%u, sev=%u) %s",
             static_cast<unsigned long>(err.Pack()), static_cast<unsigned>(err.code),
             static_cast<unsigned>(err.severity), msg ? msg : "");
}

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint8_t sys_domain_t;
typedef uint8_t sys_severity_t;
typedef uint16_t sys_error_code_t;
typedef uint32_t sys_err_raw_t; // 0 - OK

enum {
    SYS_DOMAIN_NONE = 0,
    SYS_DOMAIN_SYSTEM,   // 1
    SYS_DOMAIN_PROTO,    // 2
    SYS_DOMAIN_USB_CDC,  // 3
    SYS_DOMAIN_UART_BUS, // 4
    SYS_DOMAIN_SERVO,    // 5
    SYS_DOMAIN_IMU,      // 6
    SYS_DOMAIN_FSR,      // 7
    SYS_DOMAIN_MOTION,   // 8
    SYS_DOMAIN_SAFETY,   // 9
    SYS_DOMAIN_SPI_BUS,  // 10
};

enum {
    SYS_SEVERITY_RECOVERABLE = 0,
    SYS_SEVERITY_DEGRADED = 1,
    SYS_SEVERITY_FATAL = 2,
    SYS_SEVERITY_INFO = 3,
};

enum {
    SYS_ERR_OK = 0,
    SYS_ERR_INVALID_ARG = 1,
    SYS_ERR_NOT_INITIALIZED = 2,
    SYS_ERR_BUSY = 3,
    SYS_ERR_TIMEOUT = 4,
    SYS_ERR_BUFFER_OVERFLOW = 5,
    SYS_ERR_CRC_MISMATCH = 6,
    SYS_ERR_FRAMING_ERROR = 7,
    SYS_ERR_SEQ_GAP = 8,
    SYS_ERR_HW_FAULT = 9,
    SYS_ERR_BUS_COLLISION = 10,
    SYS_ERR_OUT_OF_RANGE = 11,
    SYS_ERR_OVER_TEMPERATURE = 12,
    SYS_ERR_OVER_CURRENT = 13,
    SYS_ERR_E_STOP_TRIGGERED = 14

};

static inline sys_err_raw_t sys_err_pack(sys_domain_t domain, sys_severity_t severity,
                                         sys_error_code_t code) {
    if (code == SYS_ERR_OK)
        return 0;

    return ((uint32_t)(domain & 0xFF) << 24) | ((uint32_t)(severity & 0xFF) << 16) |
           ((uint32_t)(code & 0xFFFF));
}

#ifdef __cplusplus
}
#endif

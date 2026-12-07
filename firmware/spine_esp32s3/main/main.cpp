/*
 * Copyright (c) 2026 Vladimir Makarov
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "error.hpp"
#include "logger.hpp"
#include "stdOutSink.hpp"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stdio.h>

bsp::StdOutSink g_stdout_sink;

extern "C" void app_main(void) {

    sys::log::Init({
        .min_level = sys::log::Level::kDebug,
        .sink = &g_stdout_sink,
    });

    LOG_INFO(sys::Domain::kSystem, "Spine booting..");

    // tmp:
    while (true) {
        sys::log::Flush();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

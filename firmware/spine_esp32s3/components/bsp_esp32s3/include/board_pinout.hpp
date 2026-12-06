/*
 * Copyright (c) 2026 Vladimir Makarov
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include <driver/gpio.h>
#include <driver/spi_master.h>
#include <driver/uart.h>

namespace bsp::pins {

// --- USB-OTG (TinyUSB CDC -> Brain) ---
// Фиксированы аппаратно в ESP32-S3: USB_D- = GPIO19, USB_D+ = GPIO20

// --- UART0: Left Leg (6 DoF, Half-Duplex 1 Mbps) ---
inline constexpr uart_port_t kUartLeftLegPort = UART_NUM_0;
inline constexpr gpio_num_t kUartLeftLegTx = GPIO_NUM_4;
inline constexpr gpio_num_t kUartLeftLegRx = GPIO_NUM_5;
inline constexpr gpio_num_t kUartLeftLegRts = GPIO_NUM_6;

// --- UART1: Right Leg (6 DoF, Half-Duplex 1 Mbps) ---
inline constexpr uart_port_t kUartRightLegPort = UART_NUM_1;
inline constexpr gpio_num_t kUartRightLegTx = GPIO_NUM_7;
inline constexpr gpio_num_t kUartRightLegRx = GPIO_NUM_15;
inline constexpr gpio_num_t kUartRightLegRts = GPIO_NUM_16;

// --- UART2: Arms + Head (8 DoF, Half-Duplex 1 Mbps) ---
inline constexpr uart_port_t kUartUpperBodyPort = UART_NUM_2;
inline constexpr gpio_num_t kUartUpperBodyTx = GPIO_NUM_17;
inline constexpr gpio_num_t kUartUpperBodyRx = GPIO_NUM_18;
inline constexpr gpio_num_t kUartUpperBodyRts = GPIO_NUM_21;

// --- SPI2 (FSPI): IMU ICM-42688-P ---
inline constexpr spi_host_device_t kImuSpiHost = SPI2_HOST;
inline constexpr gpio_num_t kImuSpiCs = GPIO_NUM_10;
inline constexpr gpio_num_t kImuSpiMosi = GPIO_NUM_11;
inline constexpr gpio_num_t kImuSpiSclk = GPIO_NUM_12;
inline constexpr gpio_num_t kImuSpiMiso = GPIO_NUM_13;
inline constexpr gpio_num_t kImuDrdyInt = GPIO_NUM_9;

// --- Sensors & Safety ---
inline constexpr gpio_num_t kFsrLeftAdcPin = GPIO_NUM_1;  // ADC1_CH0
inline constexpr gpio_num_t kFsrRightAdcPin = GPIO_NUM_2; // ADC1_CH1
inline constexpr gpio_num_t kEstopInputPin = GPIO_NUM_14; // Active-low hardware E-Stop

// --- External JTAG (т.к. встроенный USB-JTAG занят USB-OTG) ---
inline constexpr gpio_num_t kJtagMtck = GPIO_NUM_39;
inline constexpr gpio_num_t kJtagMtdo = GPIO_NUM_40;
inline constexpr gpio_num_t kJtagMtdi = GPIO_NUM_41;
inline constexpr gpio_num_t kJtagMtms = GPIO_NUM_42;

} // namespace bsp::pins

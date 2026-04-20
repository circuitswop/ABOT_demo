#pragma once

#include "driver/gpio.h"

namespace ABOTInternal {

constexpr int SCREEN_WIDTH = 128;
constexpr int SCREEN_HEIGHT = 64;

constexpr int RIGHT_MOTOR_A = 13;
constexpr int RIGHT_MOTOR_B = 14;
constexpr int LEFT_MOTOR_A = 0;
constexpr int LEFT_MOTOR_B = 4;

constexpr int MUX_S0 = 12;
constexpr int MUX_S1 = 33;
constexpr int MUX_S2 = 1;
constexpr int MUX_S3 = 3;
constexpr int MUX_SIG = A0;

constexpr int GPS_RX = 16;
constexpr int GPS_TX = 17;

constexpr gpio_num_t I2S_BCLK = GPIO_NUM_27;
constexpr gpio_num_t I2S_LRCK = GPIO_NUM_26;
constexpr gpio_num_t I2S_DOUT = GPIO_NUM_25;
constexpr int SD_CS = 5;
constexpr int I2C_SDA = 21;
constexpr int I2C_SCL = 22;

} // namespace ABOTInternal

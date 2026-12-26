/**
 * @file TinyBeeExpander.hpp
 * @brief 74HC595 shift-register GPIO expander for the MKS TinyBee.
 *
 * AccelStepper, NEW_STEPPER_LIB, and Mount enable pins all go through
 * pinMode()/digitalWrite(). On this board those calls are wrapped so virtual
 * pins 128-151 update a 24-bit shadow register and clock it out on
 * GPIO25/26/27. Direct ESP32 GPIOs are forwarded to the Arduino core.
 */

#pragma once

#include "../Constants.hpp"

#if defined(ESP32) && (BOARD == BOARD_ESP32_MKS_TINYBEE)

    #include <Arduino.h>

namespace tinybee
{

void begin();
bool ready();
void writePin(uint8_t pin, uint8_t value);
int readPin(uint8_t pin);

}  // namespace tinybee

#endif

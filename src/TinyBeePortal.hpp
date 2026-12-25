#pragma once

#include "../Configuration.hpp"

#if defined(ESP32) && (BOARD == BOARD_ESP32_MKS_TINYBEE)

// Port-80 web UI, live log, UART/Wi-Fi status, and browser OTA.
// begin() and loop() return immediately when Wi-Fi is compiled out.
void tinyBeePortalBegin();
void tinyBeePortalLoop();

#endif

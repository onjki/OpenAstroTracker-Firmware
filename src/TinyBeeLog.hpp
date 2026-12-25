#pragma once

#include "../Configuration.hpp"

#if defined(ESP32) && (BOARD == BOARD_ESP32_MKS_TINYBEE)

    #include <stddef.h>
    #include <stdint.h>

// Ring buffer of recent TinyBee boot, UART, Wi-Fi, and web-console lines.
// Appends never wait for a client, so a missing or slow browser cannot stall
// the main loop or the stepper ISRs.
void tinyBeeLog(const char *line);
void tinyBeeLogf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
// Same as tinyBeeLog, and also prints the line on USB Serial. Use only during
// setup(), before the Meade/LX200 loop starts, so oat-rig is unaffected.
void tinyBeeLogBoot(const char *line);
void tinyBeeLogBootf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

// Copies log text with sequence numbers greater than `fromSeq` into `out`.
// Returns the newest sequence number written, or `fromSeq` when nothing is new.
uint32_t tinyBeeLogCopySince(uint32_t fromSeq, char *out, size_t outSize);
uint32_t tinyBeeLogNewestSeq();

#endif

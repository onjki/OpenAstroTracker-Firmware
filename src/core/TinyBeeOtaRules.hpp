#pragma once

/**
 * @file TinyBeeOtaRules.hpp
 * @brief Host-testable checks for a TinyBee browser OTA application image.
 *
 * Browser updates must be an ESP32 app `.bin` (first byte 0xE9). A merged
 * `0x0` USB image starts with padding, so the magic-byte check rejects it
 * before flash is erased or the mount is stopped.
 */

#include <stddef.h>
#include <stdint.h>

namespace oat
{
namespace core
{
namespace tinybee_ota
{

constexpr uint8_t Esp32ImageMagic    = 0xE9;
constexpr size_t UnknownImageSize    = static_cast<size_t>(0xFFFFFFFFu);
constexpr size_t DefaultOtaSlotBytes = 0x330000u;  // default_8MB.csv app0/app1 size

enum class RejectReason
{
    None = 0,
    MissingFile,
    BadExtension,
    Empty,
    BadMagic,
    TooLarge,
    NoPartition,
};

/** True when `filename` ends with `.bin` (case-insensitive). */
bool hasBinExtension(const char *filename);

/** True when `firstByte` is the ESP32 image magic 0xE9. */
bool isEsp32AppImageMagic(uint8_t firstByte);

/** True when `size` is UPDATE_SIZE_UNKNOWN / unknown. */
bool isUnknownSize(size_t size);

/**
 * True when `size` is unknown, or is non-zero and fits in `partitionSize`.
 * A zero partition size is treated as "slot missing".
 */
bool sizeFitsPartition(size_t size, size_t partitionSize);

/**
 * Checks available at upload start: a `.bin` name, a present OTA slot, and a
 * declared size that is unknown or fits the slot.
 */
RejectReason validateStart(const char *filename, size_t declaredSize, size_t partitionSize);

/**
 * Checks the first payload chunk: at least one byte, magic 0xE9, and a running
 * total that still fits the OTA slot.
 */
RejectReason validateFirstChunk(const uint8_t *data, size_t length, size_t partitionSize);

/** Checks a later chunk against the OTA slot size. `bytesSoFar` includes this chunk. */
RejectReason validateProgress(size_t bytesSoFar, size_t partitionSize);

/** Checks the finished upload size. */
RejectReason validateFinished(size_t totalSize, size_t partitionSize);

/** Short English message suitable for an HTTP 400 body. */
const char *rejectMessage(RejectReason reason);

}  // namespace tinybee_ota
}  // namespace core
}  // namespace oat

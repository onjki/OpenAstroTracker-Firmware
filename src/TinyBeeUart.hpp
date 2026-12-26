#pragma once

#include "../Configuration.hpp"

#if defined(ESP32) && (BOARD == BOARD_ESP32_MKS_TINYBEE)

    #include <Arduino.h>
    #include <Stream.h>

// One half-duplex UART pin per EZ2209. Every driver stays at address 0 because
// BTT left MS1/MS2 unconnected. Serial2 TX and RX are matrix-routed onto the
// active pin. Datagrams are sent push-pull, then the pad returns to open-drain
// before the driver reply. UART runs only at boot and during on-demand probes.
class TinyBeeHalfDuplexPort : public Stream
{
  public:
    explicit TinyBeeHalfDuplexPort(uint8_t pin);

    void begin();
    int available() override;
    int read() override;
    int peek() override;
    void flush() override;
    size_t write(uint8_t value) override;
    size_t write(const uint8_t *buffer, size_t size) override;
    int availableForWrite() override;

    uint8_t pin() const
    {
        return _pin;
    }

  private:
    void select();
    uint8_t _pin;
};

// GPIO14 is tied to GPIO18 and GPIO13 is tied to GPIO23 on TinyBee V1.0_003.
// Keep both high-Z so they never fight the AZ/ALT UART lines.
void tinyBeeHoldTiedUartPins();

extern TinyBeeHalfDuplexPort tinyBeeUartRA;
extern TinyBeeHalfDuplexPort tinyBeeUartDEC;
extern TinyBeeHalfDuplexPort tinyBeeUartAZ;
extern TinyBeeHalfDuplexPort tinyBeeUartALT;
extern TinyBeeHalfDuplexPort tinyBeeUartFOCUS;

#endif

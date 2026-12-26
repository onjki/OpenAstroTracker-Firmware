#include "../Configuration.hpp"

#if defined(ESP32) && (BOARD == BOARD_ESP32_MKS_TINYBEE)

    #include "TinyBeeUart.hpp"

    #include <driver/gpio.h>

namespace
{
constexpr uint32_t kBaud      = 57600;
constexpr uint8_t kTiedGpio13 = TINYBEE_UART_TIED_GPIO13;
constexpr uint8_t kTiedGpio14 = TINYBEE_UART_TIED_GPIO14;
int8_t gActivePin             = -1;
bool gUartStarted             = false;

void holdTiedPins()
{
    pinMode(kTiedGpio13, INPUT);
    pinMode(kTiedGpio14, INPUT);
}

void makeOpenDrain(uint8_t pin)
{
    // uart_set_pin leaves TX as push-pull. TMC2209 single-wire needs open-drain
    // so the driver can pull the line low against the external 4.7 kOhm pull-up.
    gpio_set_direction(static_cast<gpio_num_t>(pin), GPIO_MODE_INPUT_OUTPUT_OD);
    gpio_set_pull_mode(static_cast<gpio_num_t>(pin), GPIO_FLOATING);
}

void releasePin(uint8_t pin)
{
    gpio_set_direction(static_cast<gpio_num_t>(pin), GPIO_MODE_INPUT);
    gpio_set_pull_mode(static_cast<gpio_num_t>(pin), GPIO_FLOATING);
}
}  // namespace

TinyBeeHalfDuplexPort tinyBeeUartRA(TINYBEE_UART_RA_PIN);
TinyBeeHalfDuplexPort tinyBeeUartDEC(TINYBEE_UART_DEC_PIN);
TinyBeeHalfDuplexPort tinyBeeUartAZ(TINYBEE_UART_AZ_PIN);
TinyBeeHalfDuplexPort tinyBeeUartALT(TINYBEE_UART_ALT_PIN);

void tinyBeeHoldTiedUartPins()
{
    holdTiedPins();
}

TinyBeeHalfDuplexPort::TinyBeeHalfDuplexPort(uint8_t pin) : _pin(pin)
{
}

void TinyBeeHalfDuplexPort::begin()
{
    holdTiedPins();
    select();
    setTimeout(15);
}

void TinyBeeHalfDuplexPort::select()
{
    holdTiedPins();
    if (gUartStarted && gActivePin == static_cast<int8_t>(_pin))
    {
        makeOpenDrain(_pin);
        return;
    }

    if (gUartStarted)
    {
        Serial2.flush();
        while (Serial2.available() > 0)
        {
            Serial2.read();
        }
        const uint8_t previousPin = static_cast<uint8_t>(gActivePin);
        Serial2.setPins(_pin, _pin);
        if (gActivePin >= 0)
        {
            releasePin(previousPin);
        }
    }
    else
    {
        Serial2.begin(kBaud, SERIAL_8N1, _pin, _pin);
        gUartStarted = true;
    }

    makeOpenDrain(_pin);
    gActivePin = static_cast<int8_t>(_pin);
    delayMicroseconds(50);
}

int TinyBeeHalfDuplexPort::available()
{
    select();
    return Serial2.available();
}

int TinyBeeHalfDuplexPort::read()
{
    select();
    return Serial2.read();
}

int TinyBeeHalfDuplexPort::peek()
{
    select();
    return Serial2.peek();
}

void TinyBeeHalfDuplexPort::flush()
{
    select();
    Serial2.flush();
}

size_t TinyBeeHalfDuplexPort::write(uint8_t value)
{
    select();
    return Serial2.write(value);
}

size_t TinyBeeHalfDuplexPort::write(const uint8_t *buffer, size_t size)
{
    select();
    return Serial2.write(buffer, size);
}

int TinyBeeHalfDuplexPort::availableForWrite()
{
    select();
    return Serial2.availableForWrite();
}

#endif

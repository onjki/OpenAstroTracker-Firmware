#include "../Configuration.hpp"

#if defined(ESP32) && (BOARD == BOARD_ESP32_MKS_TINYBEE)

    #include "TinyBeeUart.hpp"

    #include <driver/gpio.h>
    #include <esp_rom_gpio.h>
    #include <soc/gpio_pins.h>
    #include <soc/gpio_sig_map.h>
    #include <soc/gpio_struct.h>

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

void drainRx()
{
    while (Serial2.available() > 0)
    {
        Serial2.read();
    }
}

void releasePin(uint8_t pin)
{
    const gpio_num_t gpio = static_cast<gpio_num_t>(pin);
    // gpio_reset_pin selects GPIO IOMUX without the DPORT REG_WRITE assert that
    // PIN_FUNC_SELECT hits in this C++ translation unit.
    gpio_reset_pin(gpio);
    // INPUT disables the pad driver and restores SIG_GPIO_OUT_IDX, so the pin
    // stops driving the shared UART line.
    gpio_set_direction(gpio, GPIO_MODE_INPUT);
    gpio_set_pull_mode(gpio, GPIO_FLOATING);
    esp_rom_gpio_connect_out_signal(pin, SIG_GPIO_OUT_IDX, false, false);
}

void attachHalfDuplexPin(uint8_t pin)
{
    const gpio_num_t gpio = static_cast<gpio_num_t>(pin);

    // Bypass uart_set_pin()/IOMUX. Same-pin TX+RX makes uart_set_pin() attach TX
    // and then reconfigure RX on that pin, which disconnects U2TXD.
    gpio_reset_pin(gpio);
    gpio_set_level(gpio, 1);
    gpio_set_direction(gpio, GPIO_MODE_INPUT_OUTPUT_OD);
    // Internal pull-up sits in parallel with the external 4.7 kOhm pull-up.
    gpio_set_pull_mode(gpio, GPIO_PULLUP_ONLY);

    esp_rom_gpio_connect_out_signal(pin, U2TXD_OUT_IDX, false, false);
    esp_rom_gpio_connect_in_signal(pin, U2RXD_IN_IDX, false);

    // oen_sel=0 lets U2TXD own output-enable. pad_driver=1 is open-drain, so TX
    // pulls low for 0 and releases to Hi-Z for idle/1 while RX keeps sampling.
    GPIO.func_out_sel_cfg[pin].oen_sel = 0;
    GPIO.pin[pin].pad_driver           = 1;
}

bool startSerial2()
{
    if (gUartStarted)
    {
        return true;
    }

    // Arduino-ESP32 2.x maps begin(..., -1, -1) onto default RX2/TX2 (GPIO16/17).
    Serial2.begin(kBaud, SERIAL_8N1, -1, -1);
    if (!Serial2)
    {
        return false;
    }
    Serial2.setTimeout(15);

    releasePin(TINYBEE_UART_DEC_PIN);
    releasePin(TINYBEE_UART_RA_PIN);
    esp_rom_gpio_connect_in_signal(GPIO_MATRIX_CONST_ONE_INPUT, U2RXD_IN_IDX, false);
    drainRx();

    gUartStarted = true;
    return true;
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
    if (!startSerial2())
    {
        return;
    }
    if (gActivePin == static_cast<int8_t>(_pin))
    {
        return;
    }

    Serial2.flush();
    drainRx();
    if (gActivePin >= 0)
    {
        releasePin(static_cast<uint8_t>(gActivePin));
    }

    attachHalfDuplexPin(_pin);
    gActivePin = static_cast<int8_t>(_pin);
    delayMicroseconds(100);
    drainRx();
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

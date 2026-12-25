# MKS TinyBee V1.0 wiring and flashing

OpenAstroTracker firmware support for the Makerbase **MKS TinyBee V1.0**
(ESP32-WROOM-32U) printer mainboard, including 4-axis AutoPA (RA, DEC, ALT, AZ).

| Item | Value |
|---|---|
| Board ID | `BOARD_ESP32_MKS_TINYBEE` (1003) |
| PlatformIO env | `mks_tinybee` |
| Pins file | `boards/ESP32_MKS_TINYBEE/pins_MKS_TINYBEE.hpp` |
| Example config | `Configuration_local_examples/Configuration_local_mks_tinybee.hpp` |

Pin mapping was checked against the Makerbase V1.0_003 schematic, Marlin
`pins_MKS_TINYBEE.h`, and the FluidNC TinyBee notes.

## Why a shift-register layer exists

The ESP32 does not have enough free GPIOs for five STEP/DIR/EN drivers plus
heaters and fans. TinyBee routes those outputs through three daisy-chained
74HC595 registers clocked from:

| Signal | 74HC595 pin | ESP32 GPIO |
|---|---|---|
| DATA (SER) | 14 | GPIO27 |
| BCK (SRCLK) | 11 | GPIO25 |
| WS / latch (RCLK) | 12 | GPIO26 |

Firmware keeps a 24-bit shadow word. Each `digitalWrite` of a virtual pin
updates one bit and clocks the whole word out. Updates run under a spinlock so
the RA/DEC/AZ/ALT timer ISRs cannot tear a transfer. Shift-out is bit-banged
from GPIO registers (a few microseconds per update). Tracking rates are hertz
and slewing is a few kilohertz, so this stays well clear of Wi-Fi and LX200
serial work. TinyBee builds always use `NEW_STEPPER_LIB` (hardware timers on
core 1).

Virtual pin numbers match Marlin (`128 + bit index`):

| Bit | Marlin pin | Signal |
|---|---|---|
| 0 | 128 | X_EN |
| 1 | 129 | X_STEP |
| 2 | 130 | X_DIR |
| 3 | 131 | Y_EN |
| 4 | 132 | Y_STEP |
| 5 | 133 | Y_DIR |
| 6 | 134 | Z_EN |
| 7 | 135 | Z_STEP |
| 8 | 136 | Z_DIR |
| 9 | 137 | E0_EN |
| 10 | 138 | E0_STEP |
| 11 | 139 | E0_DIR |
| 12 | 140 | E1_EN |
| 13 | 141 | E1_STEP |
| 14 | 142 | E1_DIR |
| 15 | 143 | not connected |
| 16-23 | 144-151 | heaters, fans, beeper, spare outputs (held LOW) |

## Slot to axis mapping

| OAT axis | TinyBee slot | STEP | DIR | EN |
|---|---|---|---|---|
| RA | X | 129 | 130 | 128 |
| DEC | Y | 132 | 133 | 131 |
| AZ (AutoPA) | Z | 135 | 136 | 134 |
| ALT (AutoPA) | E0 | 138 | 139 | 137 |
| Focuser (optional) | E1 | 141 | 142 | 140 |

On ESP32, ALT and the focuser share one hardware stepper timer. Enable the E1
focuser when ALT is unused, or accept that those two axes cannot pulse at the
same time. AutoPA uses ALT on E0 and leaves E1 free.

Z1 and Z2 motor sockets on this board share the single Z driver. Use one AZ
motor on either Z socket.

Plug the driver modules in the orientation marked on the silkscreen. Motor
coils go to the 4-pin motor headers beside each driver.

## Direct ESP32 GPIOs

| Function | GPIO | Notes |
|---|---|---|
| USB serial TX/RX | 1 / 3 | On-board USB-UART, Meade/LX200 at 19200 baud |
| X- | 33 | RA Hall / endstop, active LOW, pull-up |
| Y- | 32 | DEC Hall / endstop, active LOW, pull-up |
| Z- | 22 | Spare active-LOW input |
| MT_DET | 35 | Input only |
| USART2 TX/RX | 17 / 16 | GPS, or TMC UART after the bodge below |
| I2C SDA/SCL | 21 / 4 | EXP1 LCD_EN / LCD_RS (gyro or SSD1306) |
| TH1 / TB / TH2 | 36 / 39 / 34 | Analog inputs; TH2 shares jumper J2 with SD_DET |
| 3D Touch | 2 | Output-capable only |

GPIO25/26/27 are reserved for the shift registers. Do not reuse them.

## Drivers and DIP switches

TinyBee has no MS pin header and no TMC UART wiring. Use STEP/DIR modules
(TMC2209 standalone, A4988, DRV8825) and set microstepping with the three DIP
switches under each driver. Firmware values must match those switches.

TMC2209 standalone (MS3 normally OFF):

| MS1 | MS2 | Microsteps |
|---|---|---|
| OFF | OFF | 8 |
| ON | OFF | 32 |
| OFF | ON | 64 |
| ON | ON | 16 |

A4988:

| MS1 | MS2 | MS3 | Microsteps |
|---|---|---|---|
| OFF | OFF | OFF | 1 |
| ON | OFF | OFF | 2 |
| OFF | ON | OFF | 4 |
| ON | ON | OFF | 8 |
| ON | ON | ON | 16 |

Set driver current with the module potentiometer before the first slew.
Standalone TMC2209 cannot switch microstepping between slew and track, so
`RA_TRACKING_MICROSTEPPING` must equal `RA_SLEW_MICROSTEPPING`.

### Optional TMC UART bodge

Makerbase did not route UART to the driver sockets. If you later wire
USART2 to the TMC2209 PDN_UART pads (TX GPIO17 and RX GPIO16 through the
usual 1k resistor on TX), set `DRIVER_TYPE_TMC2209_UART` and unique
`*_DRIVER_ADDRESS` values that match the MS1/MS2 DIP straps. GPS and TMC
UART cannot share Serial2 at the same time.

## AutoPA

With `AZ_STEPPER_TYPE` and `ALT_STEPPER_TYPE` enabled, the existing Meade
AutoPA commands work over USB or Wi-Fi (`:MAL#` / `:MAR#`, `:MAU#` / `:MAD#`,
`:Xh#` home, and the rest of the AZ/ALT set). The default `mks_tinybee`
environment enables both axes.

## Build and flash (USB)

1. Install [PlatformIO](https://platformio.org/).
2. Copy `Configuration_local_examples/Configuration_local_mks_tinybee.hpp` to
   `Configuration_local_mks_tinybee.hpp` in the firmware root and edit motor,
   DIP, and invert settings.
3. Power the board from USB for flashing. Motor power (12-24 V) is required
   before the drivers will move anything.
4. Build and upload:

```shell
pio run -e mks_tinybee
pio run -e mks_tinybee -t upload
pio device monitor -b 19200
```

The USB-UART enumerates as a serial port. If upload does not start, hold BOOT
(GPIO0) while tapping RESET, then release BOOT.

`:XGM#` reports `ESP32` as the hardware type. AUTO_AZ_ALT appears in the same
reply when both AutoPA axes are compiled in.

## Power

- USB alone will boot the ESP32 and run serial, but the stepper drivers need
  the 12-24 V input.
- Observe polarity on the DC input. The board has reverse-polarity protection,
  but a reversed high-current supply is still a bad idea.
- Common GND between the TinyBee, Hall sensors, and any external 5 V devices.

# Uno R3 / Click shield sketch

### Hardware

- Arduino UNO R3
- [Mikroe Click Shield (MIKROE-5739)](https://www.mikroe.com/click-shield-for-arduino-uno)
- [Fan Click (MIKROE-2004)](https://www.mikroe.com/fan-click)
- [IPS Display 2 Click (MIKROE-6078)](https://www.mikroe.com/ips-display-2-click)

| Display signal | mikroBUS pin | Socket 1 / Uno | Socket 2 / Uno |
| ---            | ---          | ---            | ---            |
| SCK            | SCK          | D13            | D13            |
| MOSI           | MOSI         | D11            | D11            |
| CS             | CS           | D10            | D8             |
| Reset          | RST          | D2             | D3             |
| Data/command   | INT          | A3             | A2             |
| Backlight      | AN           | A0             | A1             |

This mapping is for the new model MIKROE-5739 (i.e. the one with the logic
voltage shifter that supports 3.3V or 5V). See the
[v101 schematic](https://download.mikroe.com/documents/add-on-boards/click-shields/click-shield-for-arduino-uno/click_shield_for_arduino_uno_v101_Schematic.PDF).

### Notes

- Set IPS_SOCKET (1 or 2) before running
- SEESAW_ADDR is the default 0x36
- Fan Click is at 0x2F
- Board mappings use Arduino pin numbers, including analog pins as digital
  outputs, rather than mikroSDK GPIO identifiers.
- **Set the display socket's logic selector to 3.3 V**

```bash
arduino-cli compile --fqbn arduino:avr:uno .
arduino-cli upload --fqbn arduino:avr:uno --port /dev/ttyACM1 .
```

The full mikroSDK AVR HAL depends on MikroE toolchain configuration (for example
`Get_Fosc_kHz()`), so the local drivers use Arduino GPIO, SPI, Wire and delays
through `arduino_mikroe.*` instead. This adapter implements only the calls
needed by these two drivers.

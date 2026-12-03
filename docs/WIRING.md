# Hardware Wiring

## ESP32 to 3.5-inch RPi Display

| ESP32 | LCD Physical Pin | Function |
|-------|------------------|----------|
| VIN / 5V | 2 | Power |
| GND | 6 | Ground |
| GPIO23 | 19 | SPI MOSI |
| GPIO19 | 21 | SPI MISO |
| GPIO18 | 23 | SPI SCLK |
| GPIO15 | 24 | LCD CS |
| GPIO2 | 18 | LCD DC |
| GPIO4 | 22 | LCD RESET |
| GPIO22 | 26 | TOUCH CS |

LCD pin numbers refer to physical connector
positions, not BCM GPIO numbers.

## Display Configuration

- LCD driver: ILI9486
- RPI_DISPLAY_TYPE enabled
- Rotation: 1
- Resolution: 480 x 320
- SPI frequency: refer to platformio.ini
- Touch frequency: 2.5 MHz

## Touch Calibration

```cpp
uint16_t calData[5] = {
    269, 3406, 433, 3223, 3
};
```

These values were obtained from the display
used during project development.

Other displays may require recalibration.

## USB Serial

- Baudrate: 115200
- Data bits: 8
- Parity: None
- Stop bits: 1
- Development port: /dev/ttyUSB0

## Notes

- Disconnect power before changing wiring.
- Confirm the LCD connector orientation.
- ESP32 signal logic is 3.3V.
- Use a common ground.
- Do not apply 5V to ESP32 signal pins.

## Hardware References

- https://github.com/ianlunam/esp32-mpi3501
- https://github.com/Bodmer/TFT_eSPI

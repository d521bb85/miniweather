# miniweather

A desktop weather station built around the ESP32-H2 Super Mini. Turn the dial to select a reading. An arrow shows its trend. The station keeps the last hour of readings in RAM.

![Miniweather with a translucent front panel and fluted dial](docs/A6.png)

[Bambu Studio](hardware/Print/Miniweather-A6-P1S.3mf) · [STLs](hardware/STL) · [SolidCraft and STEP](hardware/CAD)

## Wiring

| Module | Connection |
| --- | --- |
| SSD1306 OLED, 128 × 64 | I²C 0x3C |
| SCD41, CO₂ | I²C 0x62 |
| BME280, pressure, temperature and humidity | I²C 0x76 |
| Potentiometer, 6 mm shaft | OUT → GPIO4 |

Share 3V3 and GND across all four 3.3 V modules. Wire the three I²C modules to SDA (GPIO10) and SCL (GPIO11). Keep I²C pull-ups at 3.3 V. Check the regulator capacity for the SCD41 before powering the board over USB-C.

![Wire colors and pin assignments for the removable front panel](docs/wiring.svg)

## Enclosure A6

Print on a P1S with a 0.4 mm nozzle and textured PEI, supports off. Plate 01 holds nine black PLA parts at 0.12 mm. Plate 02 holds the translucent gray PETG panel at 0.20 mm. Check AMS assignments before printing.

![Sensor clamps, ESP32 carrier and removable front panel](docs/Open.png)

Use 1 mm soft insulating pads on bare PCB edges under all five clamps. Tighten evenly against the posts and check that the boards stay flat.

1. Install 16 M2 × 4 mm heat-set inserts (3.2 mm OD) flush before fitting electronics. Fit ten in the [shell](docs/Chassis.png), four in the panel and two in the carrier. Use 16 DIN 912 M2 × 8 screws.
2. Seat the [SCD41](docs/SCD41.png) on the left and [BME280](docs/BME280.png) on the right, facing the [rear vents](docs/Rear.png). Use two screws per clamp (09 and 10).
3. Fit the H2 into carrier 02 with USB-C down and pins up. Fit clamp 07, slide the carrier to the rear and secure lock 03. Test the cable fit.
4. Follow the [board orientation guide](docs/orientation.svg) for the OLED and dial. Fit clamps 04 and 05. Connect the harness, clear the posts and vents, then tighten the panel diagonally. Leave a 1 mm gap under the knob.

## Firmware

Install [mise](https://mise.jdx.dev/) and a C++17 compiler. From the project root run

```sh
mise install
mise run check
mise run ports
mise run upload /dev/ttyACM0  # replace with your port
```

The serial monitor runs at 115200 baud. Send `s` to check the I²C bus. Dashes indicate missing readings.

# miniweather

A desktop weather station built around the ESP32-H2 Super Mini. Turn the dial to select a reading. An arrow shows its trend. The station keeps the last hour of readings in RAM.

![Miniweather with a translucent front panel and fluted dial](docs/A6.png)

[Bambu Studio](hardware/Print/Miniweather-A6-P1S.3mf) · [STLs](hardware/STL) · [SolidCraft and STEP](hardware/CAD)

[Front](docs/Front.png) · [Left](docs/Left.png) · [Side](docs/Side.png) · [Rear](docs/Rear.png) · [Low light](docs/Night.png) · [OLED close-up](docs/OLED.png)

## Wiring

| Module | Connection |
| --- | --- |
| SSD1306 OLED, 128 × 64 | I²C 0x3C |
| SCD41, CO₂ | I²C 0x62 |
| BME280 or BMP280, pressure and temperature | I²C 0x76 or 0x77 |
| Potentiometer, 6 mm shaft | OUT → GPIO4 |

Humidity comes from the BME280 when available, otherwise from the SCD41.

Share 3V3 and GND across all four 3.3 V modules. Wire the three I²C modules to SDA (GPIO10) and SCL (GPIO11). Keep I²C pull-ups at 3.3 V. Check the regulator capacity for the SCD41 before powering the board over USB-C.

![Wire colors and pin assignments for the removable front panel](docs/wiring.svg)

## Enclosure A6

Print on a P1S with a 0.4 mm nozzle and textured PEI, supports off. Check AMS assignments before printing.

| Plate | Material | Parts |
| --- | --- | --- |
| 01 | Black PLA | Five parts at 0.12 mm and seven bridge options at 0.10 mm |
| 02 | Translucent gray PETG | Front panel at 0.20 mm |

The [bridge guide](hardware/Bridges/README.md) shows which four to fit. The CAD and main STL set use 04S, 05B, 09L and 10L. For an existing A6, print the [bridges only](hardware/Bridges/Print/Miniweather-A6-All-Bridges-P1S.3mf).

![Sensor clamps, ESP32 carrier and removable front panel](docs/Open.png)

Dry-fit the short bridges first. Use the longer option only if a gap remains and both ends sit flush on the posts. Keep the feet clear of components and solder joints. Stop if a board bends.

1. Install 16 M2 × 4 mm heat-set inserts (3.2 mm OD) flush before fitting electronics. Fit ten in the [shell](docs/Chassis.png), four in the panel and two in the carrier. Use 16 DIN 912 M2 × 8 screws.
2. Seat the [SCD41](docs/SCD41.png) on the left and the [BME280 or BMP280](docs/BME280.png) on the right, facing the [rear vents](docs/Rear.png). Use two screws per clamp (09 and 10).
3. Fit the H2 into carrier 02 with USB-C down and pins up. Place a 1 mm soft insulating pad on the bare PCB under clamp 07. Fit the clamp, slide the carrier to the rear and secure lock 03. Test the cable fit.
4. Follow the [board orientation guide](docs/orientation.svg) for the OLED and dial. Fit 04 over the OLED and align the opening in 05B with both dial tabs. Connect the harness, clear the posts and vents, then tighten the panel diagonally. Leave a 1 mm gap under the knob.

## Firmware

Install [mise](https://mise.jdx.dev/) and a C++17 compiler. From the project root run

```sh
mise install
mise run check
mise run ports
mise run upload /dev/ttyACM0  # replace with your port
```

The serial monitor runs at 115200 baud. Send `s` to check the I²C bus. Dashes indicate missing readings.

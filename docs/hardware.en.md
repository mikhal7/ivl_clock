# Lamp, power, pinout, parts

[Русский](hardware.md) · [Back to the README](../README.en.md)

## The IVL2-7/5 indicator

Parameters from the [datasheet](datasheet/IVL2-7-5_datasheet.pdf) (in Russian):

| Parameter | Value |
|---|---|
| Glow colour | blue (the datasheet says green) |
| Brightness | 1000 cd/m2 (650 minimum) |
| Filament voltage | 2.4 V |
| Filament current | 58 +/- 6 mA |
| Anode and grid voltage, pulsed | 24 V nominal, 50 V maximum |
| Anode (segment) and grid current of one digit, pulsed | below 3 mA |
| Grid cutoff potential | -3 V |
| Duty factor | 5 |
| Character size | 5.8 x 10 mm |
| Indicator size without pins | 60.5 x 26.5 mm |
| Temperature | -45 to +70 C |
| Service life | 15,000 h |

Sources disagree on the filament tolerance: +/-0.48 V in the datasheet and 2.25 to 2.65 V in the characteristics table. Keep it at exactly 2.4 V.

This build runs the anodes and grids from a 27 V rail. Each line carries 27 V / 10 kOhm = 2.7 mA. That is under the 3 mA limit, but the rail sits above the 24 V nominal.

## Lamp pins

The diagram shows the segments of one position, the order of the positions and all 23 pins.

![Segments, positions and pins of the IVL2-7/5](images/lamp_pinout_en.png)

Pin placement on the glass, front view: the bottom row holds pins 1 to 16 from left to right at a 2.5 mm pitch, the top row holds pins 23 to 17 from left to right. The numbering runs counterclockwise. The project uses all 16 pins of the bottom row; the top row (the second pin of each pair) is free. From left to right the positions are 5, 4, colon, 2, 1.

![IVL2-7/5 front view with pin numbering](images/lamp_front_en.png)

| Pin | Function |
|---|---|
| 1 (second pin of the pair: 23) | filament |
| 16 (second pin of the pair: 17) | filament |
| 14 | segment A |
| 12 | segment B |
| 7 | segment C |
| 10 | segment D |
| 5 | segment E |
| 13 | segment F |
| 4 | segment G |
| 3 | dot 1 |
| 9 | dot 2 |
| 15 (second: 18) | grid 1 |
| 11 (second: 19) | grid 2 |
| 8 (second: 20) | grid 3 |
| 6 (second: 21) | grid 4 |
| 2 (second: 22) | grid 5 |

The filament polarity does not matter. In the schematic pin 16 is tied to the common ground.

Each pair of pins uses one pin and leaves the other free. The board pads are labelled with lamp pin numbers: 14, 12, 7, 10, 5, 13, 4, 3/9 (the joined dots), 1, 16, 15, 11, 8, 6, 2.

Positions are numbered from the right. Grid 1 (pin 15) lights the rightmost position and grid 5 (pin 2) the leftmost. Grid 3 (pin 8) lights only the two colon dots and has no digits. Dots 3 and 9 appear only together with that grid, so the board joins them.

## ULN2803A channels and Arduino pins

PCB version, [firmware/ivl_pcb](../firmware/ivl_pcb/ivl_pcb.ino):

| Chip | Input | Arduino pin | Output to lamp pin | Function |
|---|---|---|---|---|
| DD1 | IN1 | D13 | 14 | segment A |
| DD1 | IN2 | D12 | 12 | segment B |
| DD1 | IN3 | D11 | 7 | segment C |
| DD1 | IN4 | D10 | 10 | segment D |
| DD1 | IN5 | D9 | 5 | segment E |
| DD1 | IN6 | D8 | 13 | segment F |
| DD1 | IN7 | D7 | 4 | segment G |
| DD1 | IN8 | D6 | 3 and 9 | colon dots |
| DD2 | IN1 | D2 | 15 | grid 1: minutes units |
| DD2 | IN2 | A0 | 11 | grid 2: minutes tens |
| DD2 | IN3 | A1 | 8 | grid 3: colon |
| DD2 | IN4 | A2 | 6 | grid 4: hours units |
| DD2 | IN5 | A3 | 2 | grid 5: hours tens |

The other lines: the button on D3 and the I2C bus to the DS3231 on A4 (SDA) and A5 (SCL). Pins D4 and D5 are free in this firmware. DD2 inputs IN6 to IN8 are unused.

## Power

One 12 V supply feeds three branches:

1. The VIN pin of the Arduino Nano. The onboard regulator makes 5 V for the Nano itself, the RTC module and the ULN2803A inputs. Do not put 12 V on the 5V pin.
2. A buck module on the MP2307, trimmed to 2.4 V. It powers the filament.
3. A boost DC-DC trimmed to 27 V. It feeds all 13 pull-up resistors and the COM pins (10) of both ULN2803A.

On a ULN2803A the COM pin is the shared cathode of the output clamp diodes. With 5 V on it instead of 27 V, the diodes clamp every output near 5.7 V and the lamp stays dark.

First power-up. Check the rails with a meter: there must be no short between +27 V, +12 V, +5 V and ground. The COM pins (10) of both ULN2803A must go to +27 V and the GND pins (9) to ground. Power up without the lamp and check 5 V on the Nano and 27 V on the rail. Then trim the MP2307 output to exactly 2.4 V with its trimmer, switch the power off and only then connect the filament (pins 1 and 16). A cold filament reads about 10 Ohm between them, and a hot one reads higher. After switching on, the lamp pins should still show about 2.4 V and the filament current should be about 60 mA (58 +/- 6 mA in the datasheet).

A 10 kOhm resistor at 27 V dissipates about 0.07 W, so 0.25 W is enough.

## Parts

- Arduino Nano (ATmega328P), 1
- DS3231 RTC module with a backup battery, 1
- ULN2803A, 2
- IVL2-7/5, 1
- Boost DC-DC 12 to 27 V, 1
- MP2307 buck DC-DC set to 2.4 V, 1
- Resistors 10 kOhm, 0.25 W, 13
- Push button, 1
- 12 V power supply

## Schematic

GOST schematic (labels in Russian):

![GOST schematic](images/schematic_gost_ru.png)

## Board

Board layout for toner transfer:

![Board layout](images/pcb_layout.png)

Open [hardware/pcb/IVL2-7-5.lay6](../hardware/pcb/IVL2-7-5.lay6) in Sprint-Layout 6. The lamp pad labels match the IVL2-7/5 pin numbers in the table above. Before etching, compare the routing with that table and with the channel table.

## RTC

Over 3.6 days at 27 C the DS3231 fell behind by 0.2 s: a drift of 0.64 +/- 1.6 ppm, about 0.06 s per day or 1.7 s per month. Registers: Control 1C, Status 08, Aging 00.

Many DS3231 modules have a battery charging circuit. With a plain CR2032 it is disabled (remove the diode or the resistor), or a rechargeable LIR2032 is fitted instead.

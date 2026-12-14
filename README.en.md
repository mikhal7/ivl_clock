# IVL2-7/5 clock

![The IVL2-7/5 clock in a wooden case](docs/images/case.webp)

[Русская версия](README.md)

A clock built on the Soviet vacuum fluorescent indicator IVL2-7/5. A DS3231 module keeps the time, an Arduino Nano drives the lamp through two ULN2803A chips, and one button sets the time.

The repository holds the firmware, the board file for Sprint-Layout 6, the documentation with the schematics and the lamp datasheet.

## How it works

The IVL2-7/5 has five digit positions. Digits use positions 1, 2, 4 and 5, and the third position carries only the colon. The segments are shared by all positions, and a grid selects the position. The Arduino switches the grids on one after another, 2 ms each, so a full cycle takes 10 ms. The colon blinks once a second.

Every lamp line (7 segments, the dots and 5 grids) is pulled up to a +27 V rail through a 10 kOhm resistor. A ULN2803A can only pull a line to ground, which switches it off. The logic is therefore inverted: LOW at the chip input turns a line on, HIGH turns it off.

One 12 V supply feeds everything. It goes to the VIN pin of the Arduino Nano, to an MP2307 buck module (2.4 V filament) and to a boost DC-DC (27 V rail).

## Button

- A click adds one minute. The firmware waits 0.4 s for a possible second click, so the minute changes with a small delay.
- Holding for more than 0.3 s starts auto-repeat forward. After 3 s of holding the step speeds up.
- Two quick clicks followed by a press move the time backward. Holding after two clicks auto-repeats backward.
- Every adjustment resets the seconds to zero.

## Quick start

1. Make the board from [hardware/pcb/IVL2-7-5.lay6](hardware/pcb/IVL2-7-5.lay6) (Sprint-Layout 6) and assemble it following the [GOST schematic](docs/images/schematic_gost_ru.png) (labels in Russian).
2. Before connecting the lamp, trim the MP2307 to exactly 2.4 V. The first power-up steps are in the [Power](docs/hardware.en.md#power) section, the parts list is in [Parts](docs/hardware.en.md#parts).
3. In the Arduino IDE install the Arduino Nano board and Adafruit's RTClib. If uploading fails, pick the ATmega328P (Old Bootloader) processor.
4. Open [firmware/ivl_pcb/ivl_pcb.ino](firmware/ivl_pcb/ivl_pcb.ino) and upload it.
5. If the RTC lost power together with its battery, the firmware sets the compile time. Upload the sketch right before the first run and correct the minutes with the button.

## Repository layout

```
firmware/ivl_pcb/               firmware for the board (D13->IN1 ... D6->IN8, button on D3)
hardware/pcb/IVL2-7-5.lay6      printed circuit board, Sprint-Layout 6
docs/
  hardware.en.md                lamp, power, pinout, parts, schematic, board
  datasheet/                    IVL2-7/5 datasheet
  images/                       schematic, lamp drawings, board layout, case photo
LICENSE                         MIT (code)
LICENSE-CC-BY-SA-4.0.txt        CC BY-SA 4.0 (documentation, schematic, board)
```

## Project status

Checked on hardware:

- multiplexing of all positions and showing hours and minutes;
- colon blinking;
- DS3231 rate: over 3.6 days the module fell behind by 0.2 s, which is 0.64 +/- 1.6 ppm or about 0.06 s per day (at 27 C).

## Documentation

- [Lamp, power, pinout, parts, schematic, board](docs/hardware.en.md)
- [IVL2-7/5 datasheet (Russian)](docs/datasheet/IVL2-7-5_datasheet.pdf)

The datasheet comes from the lamp manufacturer, and the repository license does not cover it.

## License

- Code (`firmware/`): [MIT](LICENSE).
- Documentation, the schematic and the board file (`docs/`, `hardware/`, both READMEs, except the lamp datasheet): [CC BY-SA 4.0](LICENSE-CC-BY-SA-4.0.txt). You may copy and adapt them with attribution; derivative works must use the same license.

# Ampelparty-Ampel

Party lighting in the shape of a traffic light ("Ampel" in German). Each module is a 170 x 170 mm board with 19 WS2812B LEDs and an STM32G030F6P6. One module works on its own, three modules together form a traffic light.

- `Code/`: firmware (STM32CubeIDE)
- `Layout/`: schematic and board (KiCad)
- `docs/`: drawings used in this README

## Assembly

![Assembly with three modules or a single module, front view](docs/assembly.svg)

| Position | Colour | Place in the chain | Jumpers Switch_Input1 and Switch_Input2 |
|---|---|---|---|
| top | red | 3rd module | Slave |
| middle | yellow | 2nd module | Slave |
| bottom | green | 1st module | Master |

- Connect J6 (output) of each module to J5 (input) of the next one. Power comes in through USB-C on the master.
- With three modules, every board is mounted rotated by 180°, so USB-C is at the bottom left when seen from the front. For upright mounting, set `MODULES_ROTATED` in `Code/Core/Inc/patterns.h` to 0.
- A single module is mounted upright, with USB-C at the top right and both jumpers set to Master.

## Connections and controls

![Connectors and jumpers on the master module](docs/connections.svg)

| Connection | Function |
|---|---|
| Push button PA5 to GND, short press | shuffle → pattern 1 … 26 → shuffle |
| Push button PA5 to GND, hold for 0.8 s | switch between normal patterns and music patterns |
| Jumper PA6 to GND | open: 1 module, fitted: 3 modules (can be changed while running) |
| Microphone module on PA0 | analogue signal for the music patterns, optional, 3.3 V supply from Debug1 pin 1 |

The push button, module jumper and microphone belong on the master.

## Patterns

After power-up the firmware runs in **shuffle mode**. It shows every suitable pattern once before any of them repeats.

| No. | Pattern | Description | In shuffle mode |
|---|---|---|---|
| 1 | Red | steady red | no |
| 2 | Yellow | steady yellow | no |
| 3 | Green | steady green | no |
| 4 | Traffic light cycle | red, red and yellow, green, yellow | yes, 26 s |
| 5 | Flashing yellow | yellow flashes once per second | yes, 10 s |
| 6 | Running arrow | green arrowheads move to the right | yes, 15 s |
| 7 | Red X | steady red cross | yes, 8 s |
| 8 | Rainbow | rainbow moves diagonally across the module | yes, 25 s |
| 9 | Rainbow wheel | rainbow rotates around a white centre | yes, 25 s |
| 10 | Colour rings | coloured rings move through the module | yes, 25 s |
| 11 | Breathing | whole module fades up and down, changing colour | yes, 25 s |
| 12 | Comet | comet with a tail circles the outer ring | yes, 25 s |
| 13 | Propeller | two-bladed propeller rotates | yes, 25 s |
| 14 | Scanner | red bar swings from side to side | yes, 20 s |
| 15 | Fill | fills LED by LED from the bottom, then empties again | yes, 23 s |
| 16 | Sparkle | random LEDs light up in random colours and fade | yes, 25 s |
| 17 | Fire | flickering flames | yes, 25 s |
| 18 | Plasma | soft, flowing colour areas | yes, 25 s |
| 19 | Heartbeat | red double beat, about 60 per minute | yes, 20 s |
| 20 | Dice | rolls for 1 s, then shows the result for 4 s | yes, 20 s |
| 21 | Snowfall | snowflakes fall, settle and melt | no |
| 22 | Wild traffic light | picks green, yellow, red or red and yellow at random every 0.5 s | yes, 25 s |
| 23 | Random modules | modules switch on and off at random in random colours | yes, 20 s |
| 24 | Colour wipe | a new colour wipes from top to bottom | yes, 25 s |
| 25 | Colourful rows | coloured rows appear from the top and disappear again | yes, 20 s |
| 26 | Jumping rings | random colours jump from the centre outwards | yes, 20 s |
| 27 | VU meter | music: level from bottom to top in green, yellow and red | no |
| 28 | Level disc | music: disc grows with the level | no |
| 29 | Beat colour | music: new colour on every beat | no |
| 30 | Bass and treble | music: bass in red inside, treble in blue outside | no |
| 31 | Beat waves | music: every beat sends a wave outwards | no |

With three modules, patterns 1–5, 21–26 and the VU meter use the whole traffic light. All other patterns appear identically on each module. A single module shows all traffic light colours itself.

## Settings in the code

| Value | File | Meaning |
|---|---|---|
| `LED_BRIGHTNESS` | `main.c` | brightness in percent, does not apply to patterns 22–26 |
| `LED_MAX_MA`, `LED_MAX_MA_TOTAL` | `patterns.h` | current limit: 400 mA per module, 1000 mA in total (estimated from the colour values, not measured) |
| `MODULES_ROTATED` | `patterns.h` | mounting orientation with three modules |
| Table `patterns` | `patterns.c` | order and duration of the patterns, 0 s = not in shuffle mode |

## Building and flashing

`Drivers/`, the startup code and the linker script are not part of the repository. Generate them with STM32CubeMX from `Code/Ampelparty-Ampel.ioc`. Flash with an ST-Link on Debug1: pin 2 SWDIO, pin 4 SWCLK, pin 3 GND, with the board powered through USB-C.

> Status: the patterns have been simulated on a PC. This firmware version has not yet been built with the ARM compiler or tested on the hardware.

## Board: points for a future revision

The board works. The following points come from a review of the schematic, layout and parts list, not from measurements.

### Recommended

1. **Level shifter U3 (74HC245):** With a 5 V supply, the HC family needs about 3.5 V at its input for a guaranteed high level (0.7 x VCC). The STM32 delivers 3.3 V at most. This works in practice but is outside the specification. Fix: a type with TTL-compatible inputs (high from 2.0 V), such as 74HCT245 or 74AHCT245 in the same package with the same pinout. Only one of the eight channels is used, so a 74AHCT1G125 is enough for a new layout.
2. **No fuse in the 5 V path:** In case of a short circuit, only the power supply limits the current. Fix: a resettable fuse (PTC) behind the USB-C connector.
3. **Current demand with three modules:** Full white would need about 1.1 A per module by calculation (60 mA per LED), or about 3.4 A through one USB-C connector and 5 V traces that are mostly 1 mm wide. At present only the current limit in the firmware prevents this. Fix: a 5 V plane or wider traces and, if needed, a separate supply for each module.
4. **USB-C current is not checked:** The 5.1 kΩ resistors on CC1 and CC2 are correct, but the controller does not measure the CC voltage. It therefore cannot tell whether the source allows 0.5 A, 1.5 A or 3 A. Fix: route CC1 and CC2 to ADC inputs.
5. **Little bulk capacitance at the LEDs:** C25 (10 µF) sits on V_BUS before the jumper and is not connected to the LEDs on slave modules. Those only have 100 nF per LED and 1 µF at the voltage regulator. Fix: 100 to 470 µF on +5V per module, keeping the USB inrush current in mind.

### Convenience

6. **Mounting orientation:** With the master at the bottom, the modules have to be mounted upside down so that J6 sits right next to J5 of the next module. This also turns the silkscreen upside down. Fix: swap J5 and J6.
7. **Push button and module jumper:** PA5 and PA6 are only available as pin headers. A push button on the board and a jumper labelled "1/3 modules" would be more practical.
8. **Microphone connector:** The PA0 header has no 3.3 V, so it has to be taken from Debug1. Fix: a 3-pin header with 3.3 V, GND and signal.
9. **Unprotected signal pins:** PA0, PA1, PA5, PA6 and PA7 go straight to the controller. Fix: series resistors and ESD protection, especially with longer cables.
10. **Unused parts on slaves:** The controller, level shifter, USB-C connector and debug connector are not needed there and could be left unpopulated in a slave variant.

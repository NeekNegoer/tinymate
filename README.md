# TinyMate

A single 8-pin ATtiny412 board that sees your physical chess board and pieces and plays online through Lichess

![TinyMate 3D render](images/tinymate-3d-hero.png)

## Table of Contents

- [Features](#features)
- [How it works](#how-it-works)
- [Hardware](#hardware)
  - [Schematic](#schematic)
  - [PCB](#pcb)
  - [Pinout](#pinout)
  - [BOM](#bom)
- [Logo](#logo)
- [What's next](#whats-next)
- [Journal](#journal)

## Features

- Reads the chess board and the pieces
- Sends the board state over serial (TX/RX) to the phone/pc
- Programmable through UPDI (J2)
- Communicates with Lichess

## How it works

Each piece has a magnet and each square has a reed switch, so the board knows which squares have a piece. The software figures out which piece moved by following the game from the starting position and checking which square became empty.

## Hardware

### Schematic

Made in KiCad 10\
[hardware/tinymate.kicad_sch](hardware/tinymate.kicad_sch)

![Schematic](images/2026-11-16-schematic.png)

### PCB

Size: 41 x 24 mm

2 layers

GND on both sides

![PCB top](images/tinymate-3d-hero.png)

![PCB bottom with the logo](images/tinymate-3d-bottom.png)

![OSH Park preview](images/2026-11-18-oshpark-preview.png)

### Pinout

J1: 5V, GND, TX, RX (serial)

J2: 5V, UPDI, GND (programming)

J3: 2x8 (Lines and Columns of the Chess board)

### BOM

[hardware/tinymate-bom.csv](hardware/tinymate-bom.csv)

| Ref | Part | Part number | Qty ordered | Price (USD) |
| --- | --- | --- | --- | --- |
| U1 | ATtiny412 | ATTINY412-SSN | 2 | 1.12 |
| U2 | MCP23017 | MCP23017-E/SO | 1 | 1.62 |
| R1, R2 | 4.7k resistor (0805) | RC0805FR-074K7L | 10 | 0.38 |
| R3 | 1k resistor (0805) | RC0805FR-071KL | 10 | 0.38 |
| R4 | 10k resistor (0805) | RC0805FR-0710KL | 10 | 0.38 |
| C1, C2 | 100n capacitor (0805) | CL21B104KBCNNNC | 10 | 0.45 |
| C3 | 10u capacitor (0805) | CL21B106KOQNNNE | 5 | 1.35 |
| D1 | Red LED (0805) | LTST-C171KRKT | 5 | 0.80 |
| J1, J2, J3 | Pin headers (40-pin strips) | PRPC040SAAN-RC | 2 | 2.46 |
|  |  |  | **Parts total** | **8.94** |

3 boards in OSH Park + all parts in DigiKey = US$ 16.54

## Logo

Running pawn?

![TinyMate logo](images/tinymate-logo.png)

## What's next

- [ ] Software for the connection
- [ ] magnets
- [ ] bluetooth
- [ ] and a whole bunch of tests :sob:

## Journal

[journal.md](journal.md)

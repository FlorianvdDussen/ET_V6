## About the project

This Repo contains the files to re-use old photo-electric sensors to create a very responsive and accurate timing gate system close to Brower's or other commercial products. The goal of this project was to create a product that is easy to use and creates accurate timings for a Track&Field application, where very milisecond counts. Further documentation and photos can be found on [florianvanderdussen.nl](https://florianvanderdussen.nl/TimingGates).

This version consists of the following items for 2 gates (start+finish):
## Bill of Materials

### Main Components
- 4x SICK photo-electronic sensor + reflectors
- 4x tripods to connect the sensors
- 2x 0.91" oled screen
- 3.7v 2500mAh+ LIPO battery (slim dimensions)
- Casing + miscellanious cables and manufacturing tools


### PCB components
- 2x Arduino Nano v3.x (A1)
- 4x TPS552872RYQR Buck Converter (U1, U5)
- 2x AP2112K-3.3 Voltage Regulator (U2)

#### Connectors
- 2x JST B2B-PH-K 2-pin connector (J1) - Power Input
- 2x JST B3B-PH-K 3-pin connector (J2)
- 2x JST B4B-PH-K 4-pin connector (J4)
- 2x 2x4 Pin Socket (J3)

#### Capacitors
- 16x 100nF 0603 (C26, C17, C27, C12, C16, C13, C5, C14)
- 12x 22µF 0805 (C23, C24, C22, C2, C1, C3)
- 12x 10µF 0603 (C8, C9, C18, C11, C15, C10)
- 4x 100nF 0402 (C21, C4)
- 4x 22nF 0603 (C20, C6)
- 4x 1µF 0603 (C25, C28)
- 4x 330pF 0603 (C19, C7)
- 2x 100µF Tantalum (C29)

#### Resistors
- 10x 10kΩ 0603 (R11, R1, R13, R6, R7)
- 6x 100kΩ 0603 (R14, R19, R2)
- 6x 910Ω 0603 (R10, R20, R4)
- 4x 50mΩ 1206 (R5, R16)
- 4x 0Ω 0805 (R9, R8)
- 4x 6.34kΩ 0603 (R12, R68)
- 2x 330kΩ 0603 (R18)
- 2x 1kΩ 0603 (R25)
- 2x 3.6kΩ 0603 (R15)
- 2x 31.6kΩ 0402 (R3)

#### Inductors
- 4x XGL4020-102MEC 1mH (L2, L1)
- 2x BLM18EG601SH1D Ferrite Bead (L3)

#### Protection
- 2x 1206L110/16NR Fuse (F1)
- 2x SMF5.0A TVS Diode (TVS1)
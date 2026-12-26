# OneCell: 8S LFP Battery Management System

Chip-level ESP32-S3 controller PCB (no module), BMS firmware and simulation.

![3D view](images/board_3d.png)

**[Project report (PDF)](report/OneCell_Project_Report.pdf)**

## Overview
OneCell is a battery management system design for eight LiFePO4 cells in series. A TI BQ76952 monitors the cells and drives back-to-back protection FETs; an ESP32-S3 reads it over I2C, picks which cell to charge or bleed, and reports over isolated CAN. The fabrication files here are for the **controller board**; the pack side is defined at architecture level and exercised in firmware and simulation.

![System](images/system_architecture.png)

## Controller board
- Four layers, 56 x 43 mm, bare ESP32-S3FN8 (no module)
- Decoupling, 40 MHz crystal, RF pi network to U.FL, USB-C with ESD protection, AP2112K 3.3 V LDO
- Stack-up: signals, ground plane, 3.3 V plane, signals
- Tracks 0.127 / 0.254 mm (signal), about 0.5 mm (power); vias 0.6 / 0.3 mm
- Netlist check: 146 connections, 0 mismatches; PCB rule check: 0 clearance errors, 0 unconnected nets

![Schematic](images/schematic.png)

| Top | Ground (layer 2) |
|---|---|
| ![](images/layer1_top.png) | ![](images/layer2_gnd.png) |
| **3.3 V (layer 3)** | **Bottom** |
| ![](images/layer3_3v3.png) | ![](images/layer4_bottom.png) |

## Firmware (ESP-IDF, C)
| Function | Behaviour |
|---|---|
| Cell limits | Under-voltage 2.50 V, over-voltage 3.65 V |
| Temperature | Trip above 55 C, charging blocked below 0 C |
| Balancing | From 3.40 V when spread is at least 15 mV |
| Fail-safe | FETs off at start-up, watchdogs, latched faults |
| Data | Coulomb-counted SOC, CAN at 500 kbit/s, USB CSV log |

All 17 software-in-the-loop checks pass against a software model of the monitor and pack.

## Simulation
| Buck converter | Precharge |
|---|---|
| ![](simulation/buck.png) | ![](simulation/precharge.png) |

## Folders
| Folder | Content |
|---|---|
| hardware/schematic | KiCad schematic, PDF, connection list |
| hardware/fabrication | Gerber zip, BOM, pick-and-place |
| firmware | ESP-IDF source |
| tests | PC logic and software-in-the-loop tests |
| simulation | ngspice and Python models |
| images, report | Layer views and project report |

## Build and test
```
cd firmware && idf.py set-target esp32s3 build   # ESP-IDF v5.3.2
sh tests/run_tests.sh                            # from the repository root
```

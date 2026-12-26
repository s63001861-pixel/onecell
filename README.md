# OneCell: 8S LFP Battery Management System

Chip-level ESP32-S3 controller PCB (no module), BMS firmware and simulation.

![3D view](images/board_3d.png)

**[Project report (PDF)](report/OneCell_Project_Report.pdf)**

## Highlights
- Four-layer 56 x 43 mm board with the bare ESP32-S3FN8: decoupling, 40 MHz crystal, pi network to U.FL, USB-C with ESD protection, LDO
- Gerber, drill, BOM and pick-and-place files
- ESP-IDF firmware: protection, balancing, state of charge, CAN reporting
- 17 software-in-the-loop checks, ngspice simulations

![System](images/system_architecture.png)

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

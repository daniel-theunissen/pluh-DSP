![pluh dsp](./assets/pluh_dsp.svg)

<img src="assets/board.jpg" alt="board" width="70%">

# Project Overview

pluh-DSP is an FPGA audio DSP devkit designed to help prototype vocal audio effects. 

## System Diagram
<img src="assets/system_diagram.svg" alt="board" width="400">  <br>

  
# Schematic

The board schematic can be found [HERE](pluh-DSP.pdf)

# Firmware
<img src="assets/firmware_architecture.svg" alt="board" width="800">

## Third-party software

The firmware in [`pluh-DSP-firmware/`](pluh-DSP-firmware/) uses:

- [TinyUSB](https://github.com/hathach/tinyusb) (MIT), vendored in `pluh-DSP-firmware/src/`
- STM32CubeG0 HAL (BSD-3-Clause) and CMSIS (Apache-2.0), in `pluh-DSP-firmware/Drivers/`

See [`pluh-DSP-firmware/THIRD_PARTY_NOTICES.md`](pluh-DSP-firmware/THIRD_PARTY_NOTICES.md) for versions, copyright holders and license files.

# License

- **Hardware** (schematic, PCB layout and the other design files): [CERN-OHL-S-2.0](LICENSE), except vendor 3D models, which keep their own licenses
- **Firmware** (`pluh-DSP-firmware/`): [MIT](pluh-DSP-firmware/LICENSE), except the third-party components listed above, which keep their own licenses
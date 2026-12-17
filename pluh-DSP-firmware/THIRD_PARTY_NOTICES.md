# Third-party notices

This project's own firmware code is licensed under the MIT License, see
[`LICENSE`](LICENSE). It also includes the third-party software listed below.
Each component stays under its own license, and the original copyright and
license headers in its source files are kept unchanged.

## TinyUSB

- **Location:** `src/`
- **Upstream:** https://github.com/hathach/tinyusb
- **Version:** 0.21.0, commit `befe85e0e07afc0c87ca78598821c461d4229bc5` (2026-11-29), not modified
- **License:** MIT, see [`src/LICENSE`](src/LICENSE)
- **Copyright:** (c) 2012-2026 Ha Thach (tinyusb.org) and the TinyUSB contributors named in each file's header

Two TinyUSB port headers, `src/portable/synopsys/dwc2/dwc2_type.h` and
`src/portable/st/stm32_fsdev/fsdev_ch32.h`, also contain code that is
Copyright (c) STMicroelectronics under the BSD-3-Clause license, as stated in
their headers.

The following files in `Core/` are adapted from the TinyUSB examples. They keep
their original MIT license headers:

| File | Original copyright |
| --- | --- |
| `Core/Inc/tusb_config.h` | (c) 2019 Ha Thach (tinyusb.org) |
| `Core/Src/usb_descriptors.c` | (c) 2019 Ha Thach (tinyusb.org) |
| `Core/Src/usb_audio_ctrl.c` | (c) 2020 Reinhard Panhuber |

`Core/Inc/bsp/board_api.h` is copied unmodified from TinyUSB `hw/bsp/board_api.h`
(same commit, MIT, (c) 2019 Ha Thach). `Core/Src/board_api.c` is this project's
implementation of it.

## STM32CubeG0 HAL driver

- **Location:** `Drivers/STM32G0xx_HAL_Driver/`
- **License:** BSD-3-Clause, see [`Drivers/STM32G0xx_HAL_Driver/LICENSE.txt`](Drivers/STM32G0xx_HAL_Driver/LICENSE.txt)
- **Copyright:** (c) STMicroelectronics

## CMSIS

- **Location:** `Drivers/CMSIS/`
- **License:** Apache-2.0, see [`Drivers/CMSIS/LICENSE.txt`](Drivers/CMSIS/LICENSE.txt) and [`Drivers/CMSIS/Device/ST/STM32G0xx/LICENSE.txt`](Drivers/CMSIS/Device/ST/STM32G0xx/LICENSE.txt)
- **Copyright:** (c) Arm Limited; device files (c) STMicroelectronics

## STM32CubeMX generated code

The startup file, linker scripts, and the CubeMX-generated files in `Core/`
(`main.c`, `stm32g0xx_it.c`, `stm32g0xx_hal_msp.c`, `system_stm32g0xx.c`,
`syscalls.c` and their headers) are Copyright (c) STMicroelectronics. Their
headers say they are provided AS-IS if no LICENSE file comes with them. Code
added between `USER CODE BEGIN` / `USER CODE END` markers belongs to this
project.

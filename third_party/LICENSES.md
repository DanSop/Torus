# Third-party licenses

This folder contains the third-party code that the firmware is built with. Each component is included as a git
submodule and remains under its own license. The full license text of each component is in the license file that is
listed below.

| Component | Folder | Source | License | License file |
|---|---|---|---|---|
| FreeRTOS Kernel | `FreeRTOS-Kernel` | https://github.com/FreeRTOS/FreeRTOS-Kernel | MIT | `FreeRTOS-Kernel/LICENSE.md` |
| STM32H7 HAL and LL drivers | `stm32h7xx_hal_driver` | https://github.com/STMicroelectronics/stm32h7xx-hal-driver | BSD-3-Clause | `stm32h7xx_hal_driver/LICENSE.md` |
| CMSIS device files for the STM32H7 | `cmsis_device_h7` | https://github.com/STMicroelectronics/cmsis-device-h7 | Apache-2.0 | `cmsis_device_h7/LICENSE.md` |
| CMSIS core files | `cmsis_core` | https://github.com/STMicroelectronics/cmsis-core | Apache-2.0 | `cmsis_core/LICENSE.md` |

When a component is added or updated, check its license file and update this table if the license has changed.

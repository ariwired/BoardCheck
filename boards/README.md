# Boards

Each `.yaml` describes a board. The project's README explains the fields and how to create a new
config. The `source` field of each file says where the times came from.

Some values depend on your system and on your program. In these boards, they are assumptions:

| Boards | Field | Assumption |
|---|---|---|
| Raspberry Pi 3 B+, 4 and 5 | `system_reserved_mb` | The system and your application. `boardcheck-calibrate` measures the real value |
| Raspberry Pi Zero 2 W | `system_reserved_mb` | A system without a graphical interface |
| ESP32 and ESP32-S3 | `firmware_flash_kb` | A program with Wi-Fi. The compiler shows the size of yours |
| ESP32 | `firmware_ram_kb` | Half of the data memory. Espressif's documentation limits static allocation to 160 KB |
| ESP32-S3 | `firmware_ram_kb` | Cache, code that runs from RAM, Wi-Fi and stacks |
| STM32 | `firmware_flash_kb`, `firmware_ram_kb` | A minimal program |

These are not assumptions:

| Boards | Field | Origin |
|---|---|---|
| ESP32-S3 | `accelerator_scratch_kb` | Espressif's `person_detection` example, for the ESP-NN routines |
| STM32F446RE and F746ZG | `active_power_mw` | Mean of the energy divided by the time, in the same table of the paper cited in `source` |

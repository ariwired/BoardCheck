# Placas

Cada `.yaml` descreve uma placa. O README do projeto explica os campos e como criar uma config nova.
O campo `source` de cada arquivo diz de onde vieram os tempos.

Alguns valores dependem do seu sistema e do seu programa. Nas placas daqui, eles são suposições:

| Placas | Campo | Suposição |
|---|---|---|
| Raspberry Pi 3 B+, 4 e 5 | `system_reserved_mb` | O sistema e a sua aplicação. O `boardcheck-calibrate` mede o valor real |
| Raspberry Pi Zero 2 W | `system_reserved_mb` | Um sistema sem interface gráfica |
| ESP32 e ESP32-S3 | `firmware_flash_kb` | Um programa com Wi-Fi. O compilador mostra o tamanho do seu |
| ESP32 | `firmware_ram_kb` | Metade da memória de dados. A documentação da Espressif limita a alocação estática a 160 KB |
| ESP32-S3 | `firmware_ram_kb` | Cache, código que roda da RAM, Wi-Fi e pilhas |
| STM32 | `firmware_flash_kb`, `firmware_ram_kb` | Um programa mínimo |

Estes não são suposições:

| Placas | Campo | Origem |
|---|---|---|
| ESP32-S3 | `accelerator_scratch_kb` | Exemplo `person_detection` da Espressif, para as rotinas ESP-NN |
| STM32F446RE e F746ZG | `active_power_mw` | Média da energia dividida pelo tempo, na mesma tabela do artigo citado em `source` |

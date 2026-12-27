# STM32 Thermal ECU

This electronic control unit (ECU) runs six FreeRTOS tasks on an STM32F103 Panda board. The firmware, written in C, samples four temperature channels, calculates cooling demand and drives a relay, PWM indicator, buzzer and LCD.

With the default settings, **45 °C on the hottest valid channel gives 75% cooling demand**. A fault forces the relay on and demand to 100% without waiting for the next control cycle.

![Cooling demand rises from 0% at 30 °C to 100% at 50 °C. An example LCD shows channel 3 at 45 °C, 75% demand and the relay on.](docs/cooling-demand.svg)

[Architecture](#architecture) · [Try the host tests](#run-the-host-tests) · [Build and flash](#build-and-flash) · [UART demo](#uart-demo) · [Hardware and diagnostics](docs/THERMAL_ECU_NOTES.md)

## Architecture

![Component diagram showing the ADC, snapshot store, control task, actuator mailbox, GPIO interrupt, UART queues and LCD.](graph.png)

The acquisition task publishes one coherent snapshot. Control, telemetry and the LCD can each read it independently. The control task writes its latest request to a mailbox and wakes the actuator with a direct task notification.

A falling edge on **PB0** takes a shorter path. The interrupt handler wakes the actuator directly. The UART command task uses the same notification mechanism for `INJECT_FAULT` and `RESET_FAULT`.

| FreeRTOS task | Priority | Activation | Responsibility |
| --- | ---: | --- | --- |
| [Actuator](thermal/app/actuator_task.c) | 6 | Notification or alarm timeout | Owns all four outputs and the alarm state machine |
| [UART command](thermal/app/uart_cmd_task.c) | 5 | Queued RX bytes | Validates commands and updates configuration |
| [Acquisition](thermal/app/acquisition_task.c) | 4 | 10 ms | Samples, validates and filters each channel |
| [Control](thermal/app/control_task.c) | 3 | 50 ms | Calculates relay state and cooling demand |
| [UART transmit](thermal/app/uart_tx_task.c) | 2 | Replies and 100 ms telemetry | Feeds an interrupt-driven transmit ring |
| [LCD](thermal/app/lcd_task.c) | 1 | 250 ms | Displays mode, hottest channel, demand and relay state |

## Temperature and fault handling

**CH0** reads a potentiometer on PA0. The firmware maps the 12-bit ADC range to 0–100 °C for demonstration. **CH1–CH3** are simulated inputs that start at 35, 40 and 45 °C. Each channel has its own [fixed-point exponential moving average](thermal/comp/temp_filter.c).

| Mode | Trigger | Output |
| --- | --- | --- |
| `AUTO` | A fresh snapshot contains at least one valid channel | The relay turns on at `LOW`. PWM duty rises linearly from 0% at `LOW` to 100% at `HIGH`. |
| `DEGRADED` | The snapshot is missing, unchanged since the last control cycle, or has no valid channels | Relay on and 100% demand until fresh, valid data returns |
| `FAULT` | PB0 falling edge or `INJECT_FAULT` | Relay on, 100% demand, fault LED on and buzzer cycling until `RESET_FAULT` |

The [alarm state machine](thermal/comp/alarm_fsm.c) switches the buzzer on for 200 ms and off for 300 ms. The actuator waits for the next transition or an incoming event, leaving control free to run every 50 ms. The example below resets the fault during the third beep.

![Illustrative timing diagram. The alarm starts at 0 ms, repeats every 500 ms and stops at 1100 ms. Control remains scheduled every 50 ms.](docs/alarm-timing.svg)

## Run the host tests

From the repository root in a shell with GCC, run the [C test suite](tests/host/test_all.c) without a board or an Arm toolchain.

```sh
mkdir -p build
gcc -std=c11 -DTHERMAL_HOST_TEST -Ithermal/comp tests/host/test_all.c thermal/comp/*.c -o build/thermal-tests
./build/thermal-tests
```

**Verified host result** · `171 checks, 0 failed`

The checks cover filtering, simulation, configuration rollback, command parsing, control decisions, alarm timing, tick wraparound and formatting. Hardware timing, interrupts and RTOS scheduling require a board.

## Build and flash

Use **CMake 3.30+**, **Ninja** and the **Arm GNU Toolchain** for `arm-none-eabi`. The repository includes the FreeRTOS kernel, CMSIS headers, startup code and linker scripts.

Replace the example path with the toolchain directory that contains `bin/`. Keep `-DDEMO_VARIANT=thermal` because the template defaults to a scheduler demo.

```sh
cmake -S . -B build/thermal -G Ninja -DDEMO_VARIANT=thermal -DCMAKE_BUILD_TYPE=Release -DARM_DIR="/path/to/arm-gnu-toolchain"
cmake --build build/thermal
```

The build produces `stm32f103-rtos-template.elf`, `.hex` and `.bin` in `build/thermal/`. For ST-LINK over SWD, check the [Panda pin and switch settings](docs/THERMAL_ECU_NOTES.md) and configure OpenOCD.

```sh
cmake -S . -B build/thermal -DOPENOCD_BIN_DIR="/path/to/openocd/bin"
cmake --build build/thermal --target flash
```

## UART demo

Open the board's CH340 serial port at **9600 baud, 8N1**, with no flow control. Send uppercase commands ending in LF or CRLF. Start from a fresh boot with CH0 below 35 °C. Wait for the filtered readings to settle between changes.

| Send in order | Expected response or behaviour |
| --- | --- |
| `SET_LOW 60` | `NACK LOW_MUST_BE_BELOW_HIGH` because the default high threshold is 50 °C. The previous settings remain active. |
| `SET_SIM_CH 3 800` | `ACK SET_SIM_CH`. CH3 shows `800.0(INV)` and CH2 becomes the maximum at 40 °C, giving 50% demand. |
| `SET_SIM_CH 3 45` | CH3 returns to 45 °C and demand returns to 75%. |
| `INJECT_FAULT` | `ACK INJECT_FAULT`. The alarm starts and demand reaches 100%. |
| `RESET_FAULT` | `ACK RESET_FAULT`. The actuator follows the latest control request again. |
| `SET_HIGH 60` | `ACK SET_HIGH`. With a 45 °C maximum and `LOW` still at 30 °C, demand becomes 50%. |

With the default thresholds and CH0 at 25 °C, a typical telemetry line looks like this.

```text
TEL AUTO t=25.0,35.0,40.0,45.0 max=45.0@CH3 d=75 cpu=3% urg=0 inv=0 miss=0
```

See [hardware, validation rules and profiling](docs/THERMAL_ECU_NOTES.md), [task communication](docs/STATE_OWNERSHIP.md) and [third-party notices](THIRD_PARTY.md).

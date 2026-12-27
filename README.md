# STM32 Thermal ECU

This electronic control unit (ECU) runs six FreeRTOS tasks on an STM32F103 Panda board. The firmware, written in C, samples four temperature channels, calculates cooling demand and drives a relay, PWM indicator, buzzer and LCD.

[Architecture](#architecture) · [Try the host tests](#run-the-host-tests) · [Build and flash](#build-and-flash) · [UART demo](#uart-demo) · [Hardware and diagnostics](docs/THERMAL_ECU_NOTES.md)

## Architecture

![Component diagram showing the ADC, snapshot store, control task, actuator mailbox, GPIO interrupt, UART queues and LCD.](graph.png)

Follow the arrows from the ADC in the top left to the actuator on the right.

1. **Sample every 10 ms.** Acquisition reads the potentiometer on PA0 and three simulated channels. It filters each channel separately and publishes all four readings together.
2. **Decide every 50 ms.** Control uses the highest valid temperature in the snapshot to calculate the requested cooling level.
3. **Apply the latest request.** Control stores the request in a mailbox and sends a task notification. The actuator wakes up, reads the mailbox and updates the relay and PWM indicator.
4. **Report the result.** UART telemetry and the LCD read the same snapshot independently and show the applied cooling demand.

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

The firmware maps the 12-bit ADC reading on CH0 to 0–100 °C for demonstration. The simulated channels CH1–CH3 start at 35, 40 and 45 °C. Each channel has its own [fixed-point exponential moving average](thermal/comp/temp_filter.c).

### Why does the LCD show 75%?

Suppose the four filtered readings are **25, 35, 40 and 45 °C**. All four are valid, so CH3 sets the cooling demand. With the default limits of 30 °C and 50 °C, the calculation is `(45 − 30) / (50 − 30) × 100 = 75%`. The relay is on because 45 °C exceeds the lower limit.

The two LCD lines would read

```text
AUTO CH3 45.0C
Demand:75% R:ON
```

If CH3 becomes invalid, the controller uses CH2 at 40 °C instead. Demand falls to **50%**. Losing one channel does not trigger the alarm.

### Operating modes

| Mode | Trigger | Output |
| --- | --- | --- |
| `AUTO` | A fresh snapshot contains at least one valid channel | The relay turns on at `LOW`. PWM duty rises linearly from 0% at `LOW` to 100% at `HIGH`. |
| `DEGRADED` | The snapshot is missing, unchanged since the last control cycle, or has no valid channels | Relay on and 100% demand until fresh, valid data returns |
| `FAULT` | PB0 falling edge or `INJECT_FAULT` | Relay on, 100% demand, fault LED on and buzzer cycling until `RESET_FAULT` |

### What happens during a fault?

The [alarm state machine](thermal/comp/alarm_fsm.c) controls the buzzer independently of the 50 ms control cycle. This example assumes the readings above stay valid and a reset arrives during the third beep.

| Time after fault | Buzzer | Relay and PWM | Fault LED |
| --- | --- | --- | --- |
| 0–200 ms | First beep | On, 100% | On |
| 200–500 ms | Silent | On, 100% | On |
| 500–700 ms | Second beep | On, 100% | On |
| 700–1,000 ms | Silent | On, 100% | On |
| 1,000–1,100 ms | Third beep | On, 100% | On |
| At 1,100 ms, after `RESET_FAULT` | Silent | On, 75% | Off |

The silent gaps are part of the alarm. Only a reset clears the latched fault and restores the latest control request.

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

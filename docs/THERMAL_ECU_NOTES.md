# Panda board and verification guide

[Project overview](../README.md) · [Task communication](STATE_OWNERSHIP.md)

## Hardware

The CMake target is `STM32F103x8` (Cortex-M3). The [clock setup](../Drivers/Rcc/Rcc.c) attempts 72 MHz with an 8 MHz external clock and falls back to the internal 8 MHz clock. Inspect `g_diag.pll_72mhz_ok` when checking timing.

| Signal | STM32 connection | Use |
| --- | --- | --- |
| CH0 | PA0 / ADC1_IN0 | Potentiometer, 12-bit conversion |
| PWM indicator | PA2 / TIM2_CH3 | RED1 LED, 1 kHz duty cycle |
| Fault indicator | PA1 | RED2 LED |
| Relay and buzzer | PB5 and PB4 | Active high |
| Urgent input | PB0 / EXTI0 | Falling edge with pull-up |
| Serial console | PA9 TX and PA10 RX | USART1 through CH340 |
| LCD | PA11 RS, PA8 E, PB15–PB12 D4–D7 | HD44780-compatible 16×2 display |
| Timing probes | PC15 and PC14 | Toggle at acquisition and control releases |

The [Panda board header](../BSP/Panda/board.h) lists the switch positions. Enable A0, TX, RX, BUZ, REL1, RED1, RED2, the six LCD signals and its backlight. Disable 7-segment COM1–COM3 because those displays share LCD pins. For SW4 on PB0, select DIRECT, enable keypad DIP 8 and disable row switches 1–4. Verify the mapping for your board revision.

The ADC conversion in [thermal_cfg.h](../thermal/app/thermal_cfg.h) uses a linear demonstration scale. A physical temperature sensor would need its own calibration. RED1 visualises the requested cooling duty.

## Input validation

1. Acquisition maps PA0 readings from 0–4095 to 0–1000 tenths of a degree. Simulated channels accept decimal temperatures in °C and store them in tenths of a degree.
2. Each [filter](../thermal/comp/temp_filter.c) rejects an unavailable sample, a reading outside 0–150 °C or a step greater than 70 °C from its last valid raw reading. Invalid inputs leave the accumulator unchanged. Automatic resynchronisation is disabled by default (`TH_RESYNC_AFTER = 0`).
3. The first valid sample seeds its filter. Later samples apply an exponential moving average with weight 1/16. The maximum includes valid channels only.
4. At the default thresholds, the relay switches on at 30 °C even though PWM is still 0%. At 40 °C the duty is 50%, reaching 100% at 50 °C. There is no hysteresis.

`SET_LOW` and `SET_HIGH` accept values from 0 to 150 °C, with at most one fractional digit. Updates must preserve `LOW < HIGH`. A rejected update leaves the previous configuration intact. `SET_SIM_CH` accepts out-of-range inputs deliberately, so the filter can flag them as `(INV)`. Use channel 1, 2 or 3. The parser rejects malformed commands.

## Interpreting telemetry

| Field | Meaning |
| --- | --- |
| `t` | CH0–CH3 readings in °C. `(INV)` marks an invalid channel. |
| `max` | Highest valid reading and its channel, or `NA` if unavailable |
| `d` | Applied PWM duty in percent, including a fault override |
| `cpu` | CPU load estimate from idle cycles over a one-second window |
| `urg` | Transitions into the latched fault state |
| `inv` | Transitions to invalid channel status plus stale control cycles |
| `miss` | Acquisition and control releases for which the periodic wait was already overdue |

Telemetry is scheduled every 100 ms. A full transmit ring can cause a frame to be skipped. Inspect `g_faults.tx_dropped`, `g_faults.rx_errors` and `g_faults.nack_sent` separately from the serial summary.

## Timing experiments

Build the standard [thermal target](../README.md#build-and-flash) first. Use separate build directories when comparing variants. For example, replace `-B build/thermal` with `-B build/blocking` and append `-DALARM_IMPL_BLOCKING=ON` to the configure command, then run `cmake --build build/blocking`.

| Option | Experiment |
| --- | --- |
| Default | Let the actuator handle the alarm with a non-blocking state machine. |
| `-DALARM_IMPL_BLOCKING=ON` | Compare against a baseline that calls ten 200 ms / 300 ms buzzer cycles from the control task. Those delays total five seconds. |
| `-DTHERMAL_STRESS_TASK=ON` | Add a seventh, low-priority task. Vary `g_stressPct` in the debugger to inject load. |

The following are board measurements to collect. The host tests exercise the portable components only.

| Observation | How to check |
| --- | --- |
| Urgent response | Inspect `g_diag.urgent_latency_us_max` and compare with a logic analyser. The software timer starts in the PB0 handler or at receipt of the UART line feed. It stops after the relay, buzzer and fault LED writes, before the PWM update. |
| Control and acquisition jitter | Inspect `dev_early_max_us`, `dev_late_max_us` and `gap_max_us` in `g_relCtl` and `g_relAcq`. Compare PC14 and PC15 with the configured task periods. |
| Alarm interference | Compare `g_relCtl.gap_max_us` and `g_faults.missed_ctl` across both alarm builds after an injected fault. |
| Resource use | Inspect `g_diag.cpu_pct_max`, `g_diag.stack_free_pct` and `g_diag.heap_free_bytes` before and during stress. Use the generated map file for linker memory use. |

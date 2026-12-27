# Task communication and shared state

[Project overview](../README.md) · [Panda board and verification guide](THERMAL_ECU_NOTES.md)

![Task and interrupt paths in the thermal ECU](../graph.png)

## What crosses each task boundary

| Writer | Reader | Mechanism and reason |
| --- | --- | --- |
| Acquisition | Control, UART TX, LCD | A short critical section copies the whole [snapshot](../thermal/comp/snapshot_store.c). Every reader can access the latest data. |
| Control | Actuator | A [mailbox](../thermal/app/shared.c) holds the newest request. `EVT_NEW_REQUEST` wakes the actuator. Unread older values can be overwritten. |
| PB0 interrupt | Actuator | `xTaskNotifyFromISR` sets `EVT_URGENT_GPIO` and can wake the actuator immediately. |
| USART1 RX interrupt | Command | A 64-item queue carries each byte plus a generation tag. A detected gap causes the partial command to be discarded through the next LF. |
| Command | Actuator | `EVT_URGENT_UART` or `EVT_RESET_FAULT` signals a fault or reset. The command task signals the actuator before queuing its acknowledgement. |
| Command | Acquisition, Control | The [configuration manager](../thermal/comp/config_mgr.c) validates a candidate before publishing a complete configuration. |
| Command | UART TX | An eight-entry queue carries replies of up to 40 bytes including line endings. |
| UART TX | USART1 transmit interrupt | A 128-byte ring reserves one slot to distinguish full from empty. The interrupt drains the ring and notifies the task when empty. |
| Control and Actuator | LCD, UART TX | Each task publishes its own status. Displays report applied PWM and relay state, including any fault override. |

## Fault priority

In the default build the actuator owns the relay, buzzer, fault LED and PWM. It handles a reset before urgent notification bits, so a simultaneous new fault wins. While the fault is latched, later requests update the stored control demand without overriding the alarm. Repeated triggers leave the current buzzer phase intact.

The blocking comparison build deliberately lets the control task run the buzzer sequence. Use the default build for the six-task design shown above.

## Implementation

- [Entry point and task creation](../thermal/app/thermal_main.c)
- [Task periods, priorities and stack sizes](../thermal/app/thermal_cfg.h)
- [Shared types and notification flags](../thermal/app/shared.h)
- [UART receive and command execution](../thermal/app/uart_cmd_task.c)
- [UART replies and telemetry](../thermal/app/uart_tx_task.c)
- [Interrupt-driven USART driver](../Drivers/Usart/Usart.c)

# Real-Time Road and Railway Crossing Management System

A deterministic, multi-task embedded system that regulates and secures a junction combining a **two-way road**, **pedestrian crossings with call buttons** and a **railway line**. It runs on an **STM32F411** under **FreeRTOS**, and is supervised in real time from a **Tkinter** GUI over a UART link.

> ENIT (Ecole Nationale d'Ingenieurs de Tunis), Electrical Engineering Department, class 3AGE2, 2026-2027.
> Authors: Nour Khemiri, Nerimen Sahli.

<!-- Add a screenshot of the GUI here: ![Supervision GUI](docs/gui.png) -->

## Features

- **Day mode**: fixed automatic cycle for cars and pedestrians.
- **Night mode**: cars keep a green light until a pedestrian presses the call button.
- **Train priority**: an infrared detection interrupts whatever the system is doing, from any state. A buzzer warns, the lights go orange then red, the barriers close, and everything is released only when the train has completely passed. The selected mode then resumes at green.
- **Event-driven and deterministic**: no polling loops and no blocking delays in the critical path. Interrupts only give semaphores, and the FSM task wakes immediately.
- **Live supervision GUI**: animated drawing of the junction, current state with countdown, barrier position, buzzer, IR sensors, event log, and Day/Night switch.
- **Cross-platform GUI**: automatic USB serial port detection on Windows, macOS and Linux.

## How it works

### Operating modes

| Phase | Cars | Pedestrians | Day mode | Night mode |
|---|---|---|---|---|
| Green | green | red | 30 s | until a button press |
| Orange 1 | orange | red | 5 s | 5 s |
| Red | red | green | 20 s | 20 s |
| Orange 2 | orange | red | 5 s | 5 s |

Pedestrians are green only while the cars are red. Both car directions behave identically, and a pedestrian request from either side stops both.

### Train sequence

1. **IR 1** detects the train: buzzer on, cars orange, pedestrians red (3 s).
2. Cars red, **barriers close**.
3. Wait until the train reaches **IR 2**, then until **both sensors stay clear** for 1.5 s (this tolerates the gaps between wagons).
4. **Barriers open**, buzzer off, restart at green.

### State machine

```mermaid
stateDiagram-v2
    [*] --> Normal
    state Normal {
        [*] --> GREEN
        GREEN --> ORANGE_1: Day 30 s or Night button press
        ORANGE_1 --> RED: 5 s
        RED --> ORANGE_2: 20 s
        ORANGE_2 --> GREEN: 5 s
    }
    Normal --> TRAIN_WARNING: IR 1 detects a train
    TRAIN_WARNING --> TRAIN_CLOSING: 3 s
    TRAIN_CLOSING --> TRAIN_PASSING: barriers closing
    TRAIN_PASSING --> TRAIN_OPENING: IR 2 reached and both sensors clear for 1.5 s
    TRAIN_OPENING --> Normal: restart at GREEN
```

Day and Night share the same four normal states. The only difference is how Green is left, so the mode is a variable of a single FSM.

### Software architecture

```mermaid
flowchart LR
    BTN["Pedestrian button<br/>EXTI interrupt"] -->|give| S1(("xPedestrianSemaphore"))
    IR1["IR sensor 1<br/>EXTI interrupt"] -->|give| S2(("xTrainSemaphore"))
    IR2["IR sensor 2<br/>EXTI interrupt"] -->|give| S3(("xTrainPassedSemaphore"))
    S1 --> FSM["TrafficFSM task<br/>priority 2"]
    S2 --> FSM
    S3 --> FSM
    FSM -->|driver calls| OUT["Lights, buzzer, barriers"]
    FSM -->|status, protected by a mutex| TX["UartTx task<br/>priority 1"]
    TX <-->|USART1, 115200 baud| GUI["Tkinter GUI on the PC"]
```

Key ideas:

- **Interrupts only signal.** The button and IR interrupts give binary semaphores with `xSemaphoreGiveFromISR`, and request a context switch when a higher-priority task is woken.
- **Interruptible waits.** Every wait in the FSM is `xSemaphoreTake(xTrainSemaphore, timeout)`. A timeout means the phase is over. A semaphore means a train arrived, so the task wakes at once, wherever it is in the cycle.
- **Shared status protected by a mutex.** The FSM task publishes its state and the end time of the current phase. The UART task reads it. The mutex is held only for a few instructions and is never nested, so there is no deadlock risk.
- **Drivers never decide timing.** The functions in the driver files only act on hardware. All timing lives in the FSM.

## Hardware

| Component | Qty | Role |
|---|---|---|
| STM32F411 development board | 1 | Cortex-M4, runs FreeRTOS |
| Traffic light LED modules (R, Y, G) | 2 | Car lights, one per direction |
| 2-color LED module (red/green) | 1 to 4 | Pedestrian lights |
| Push button | 1 to 4 | Pedestrian call |
| KY-032 infrared obstacle sensors | 2 | Train detection (start and end of passage) |
| SG90 micro servos | 2 | Barriers |
| Active buzzer | 1 | Train warning |
| USB-to-serial (TTL) adapter | 1 | Link with the PC |

### Pinout

| Function | Signal | Pin | Mode |
|---|---|---|---|
| Car light 1 | Red, Yellow, Green | PE7, PE8, PE9 | GPIO output |
| Car light 2 | Red, Yellow, Green | PE10, PE11, PE12 | GPIO output |
| Pedestrian lights, side 1 | Red, Green | PD0, PD1 | GPIO output |
| Pedestrian lights, side 2 | Red, Green | PD2, PD3 | GPIO output (driven by the firmware, optional) |
| Pedestrian button | Input | PD6 | EXTI6, both edges, pull-up |
| Buzzer (active) | Signal | PE13 | GPIO output |
| Barrier servo 1 / 2 | PWM | PB4 / PB5 | TIM3 CH1 / CH2, 50 Hz |
| IR sensor 1 (train arriving) | Out | PA1 | EXTI1, falling edge, pull-up |
| IR sensor 2 (train leaving) | Out | PA2 | EXTI2, falling edge, pull-up |
| UART to PC | TX / RX | PB6 / PB7 | USART1, 115200 8N1 |

### Wiring notes

- Join **all grounds** together.
- LED modules have built-in resistors and are driven directly by the GPIO pins.
- Power the **IR sensors from 3V3** and the **servos from 5V**.
- Cross the UART lines: adapter `RX` to `PB6`, adapter `TX` to `PB7`. Do not connect the adapter's VCC.
- If the computer has a single free USB port, flash the board, then power it from a phone charger and keep the TTL adapter on the computer.

## Repository layout

```
.
├── Core/
│   ├── Inc/                 headers (traffic_fsm.h, traffic_light.h, pedestrian_light.h,
│   │                        train_interruption.h, uart_comm.h, ...)
│   └── Src/
│       ├── main.c           initialisation, scheduler start, EXTI callback dispatch
│       ├── traffic_fsm.c    FSM task, semaphores, train sequence, shared status
│       ├── traffic_light.c  car lights
│       ├── pedestrian_light.c  pedestrian lights and button (EXTI, debounce)
│       ├── train_interruption.c  buzzer, servo barriers (PWM), IR sensors
│       └── uart_comm.c      USART1, status task, command reception
├── RTOS/                    FreeRTOS kernel (ARM_CM4F port, heap_4)
├── Drivers/                 STM32 HAL and CMSIS
├── gui/gui.py               Tkinter supervision GUI
└── docs/                    specification, screenshots
```

## Build and flash the firmware

1. Open the project in **STM32CubeIDE** and build it.
2. Check these settings if the build fails:
   - `FreeRTOSConfig.h`: `configUSE_MUTEXES 1`, `configSUPPORT_DYNAMIC_ALLOCATION 1`, `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5`, and the three handler mappings (`vPortSVCHandler` to `SVC_Handler`, `xPortPendSVHandler` to `PendSV_Handler`, `xPortSysTickHandler` to `SysTick_Handler`).
   - `stm32f4xx_hal_conf.h`: `HAL_UART_MODULE_ENABLED` defined, and `stm32f4xx_hal_uart.c` present in the project.
   - All interrupt priorities used with FreeRTOS calls are 5 or less urgent.
3. Flash the board, then wire the UART as described above.

## Run the supervision GUI

Requirements: Python 3.8 or newer with Tkinter, and **pyserial**.

```bash
pip install pyserial
python gui/gui.py            # the USB serial port is detected automatically
python gui/gui.py COM5       # or force a port (Windows example)
```

- **Windows**: install the driver of your adapter chip (CH340, CP210x, FTDI). The port appears as `COMx` in Device Manager.
- **macOS**: the port appears as `/dev/cu.usbserial-...`. If Tkinter is missing, use Python from python.org or `brew install python-tk`.
- Only one program can hold the serial port at a time, so close any serial terminal first.
- The window has a **Port** drop-down (Auto or a specific port) and **Day / Night** buttons.

## UART protocol

Plain ASCII lines ending with a newline, 115200 baud, 8N1.

**Board to PC**, a status line every 200 ms:

```
S,<mode>,<state>,<cars>,<ped>,<barrier>,<buzzer>,<ir1>,<ir2>,<remaining>
```

| Field | Values |
|---|---|
| `mode` | `D` Day, `N` Night |
| `state` | `G`, `O1`, `R`, `O2` (normal cycle), `TW` train warning, `TC` barriers closing, `TP` train passing, `TO` barriers opening |
| `cars` | `G`, `O`, `R` |
| `ped` | `G`, `R` |
| `barrier` | `O` open, `M` moving, `C` closed |
| `buzzer`, `ir1`, `ir2` | `0` or `1` (`1` = sensor currently detecting) |
| `remaining` | seconds left in the current phase, `0` if the phase has no timer |

Example: `S,D,G,G,R,O,0,0,0,24`

**PC to board**, a command:

| Command | Effect |
|---|---|
| `M,D` | Switch to Day mode (applied immediately if coming from Night) |
| `M,N` | Switch to Night mode (applied at the next green) |

## Known limitations and ideas

- The wait for IR 2 has no timeout: if the sensor fails, the barriers stay closed (a safe state, but permanent). A safety timeout could reopen them after a fixed time.
- Only one pedestrian button is wired in the prototype. The spec calls for four, and the firmware is easy to extend.
- The train position in the GUI is estimated from the two sensors only.
- The 3 s warning duration before the barriers close is a placeholder.

## License

Academic project. Add a license file before publishing if you want others to reuse the code.

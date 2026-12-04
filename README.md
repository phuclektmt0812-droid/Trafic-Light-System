
# CO3009 - Two-Road Traffic Light System

## Course Information

- **Course:** CO3009 - Microprocessors and Microcontrollers
- **Semester:** 1 - Academic Year 2026-2027
- **Microcontroller:** STM32F103RB
- **Development Board:** X-NUCLEO-F103RB
- **IDE:** STM32CubeIDE
- **Firmware:** C using STM32 HAL

## Project Overview

This project implements a two-road traffic light controller using an STM32F103RB microcontroller.

The firmware provides:

- **Automatic Mode:** Runs a timed traffic-light sequence for the two roads.
- **Manual Mode:** Allows the user to advance through the traffic-light phases using push buttons.
- **Timing Adjustment Mode:** Allows the configured red, green, and amber durations to be edited and saved.
- **Temperature and Humidity Monitoring:** Reads measurements from a DHT20 sensor over I2C.
- **LCD Output:** Displays the current traffic-light state, timing information, tuning values, and sensor readings.
- **Task Scheduling:** Uses a cooperative, tick-driven scheduler to execute periodic and one-shot tasks.

## Operating Modes

### 1. Automatic Mode

The system starts in Automatic Mode.

The sequence is:

1. Both roads are set to red for the initial all-red interval.
2. Road 1 remains red while Road 2 is green.
3. Road 1 remains red while Road 2 is amber.
4. Road 1 becomes green while Road 2 is red.
5. Road 1 becomes amber while Road 2 remains red.
6. The sequence repeats from the Road 1 red / Road 2 green phase.

The initial all-red interval is configured as **1 second**. The default phase durations are:

| Parameter | Default duration |
|---|---:|
| Red | 4 seconds |
| Green | 3 seconds |
| Amber | 1 second |

The red duration is intended to equal the sum of the green and amber durations.

Press **MODE** to switch from Automatic Mode to Manual Mode. The firmware sets both roads to red during this transition.

### 2. Manual Mode

In Manual Mode, press **SELECT** to advance through the following sequence:

1. Road 1 red, Road 2 green.
2. Road 1 red, Road 2 amber.
3. Road 1 green, Road 2 red.
4. Road 1 amber, Road 2 red.
5. Return to Road 1 red, Road 2 green.

Press **MODE** to enter Timing Adjustment Mode. The firmware sets both roads to red when leaving an active manual phase for tuning.

### 3. Timing Adjustment Mode

The tuning interface allows the user to edit three parameters:

- Red duration
- Green duration
- Amber duration

Button operations:

| Button | Action |
|---|---|
| SELECT (short press) | Select the next parameter: Red → Green → Amber → Red |
| UP | Increase the selected duration |
| DOWN | Decrease the selected duration |
| MODE | Validate and save the edited values |
| SELECT (long press) | Exit tuning and return to Automatic Mode |

The adjustment step is **1 second**. The minimum value for each parameter is **1 second**.

Configured upper limits in the firmware:

| Parameter | Minimum | Maximum |
|---|---:|---:|
| Red | 1 second | 70 seconds |
| Green | 1 second | 60 seconds |
| Amber | 1 second | 10 seconds |

The firmware accepts the configuration only when:

- `Red = Green + Amber`
- `Amber <= Green`
- Each value is within its configured minimum and maximum.

If the values are invalid, the LCD displays an error message and the user remains in the tuning flow to correct the values. A valid configuration is copied to the system timing variables and used when Automatic Mode starts again.

## Hardware and Pin Assignment

The following assignments are taken from the project's `main.h` and peripheral initialization code.

### Traffic Light Outputs

Each road uses two GPIO output signals to encode its traffic-light color.

| Signal | STM32 pin | Function |
|---|---|---|
| `TL1_A` | PB3 | Road 1 color bit A |
| `TL1_B` | PB5 | Road 1 color bit B |
| `TL2_A` | PB4 | Road 2 color bit A |
| `TL2_B` | PB10 | Road 2 color bit B |

Color encoding defined in `traffic_light.h`:

| Color | A | B |
|---|---:|---:|
| OFF | 0 | 0 |
| Amber | 0 | 1 |
| Green | 1 | 0 |
| Red | 1 | 1 |

The firmware disables the JTAG interface while retaining SWD using `__HAL_AFIO_REMAP_SWJ_NOJTAG()` so that PB3 and PB4 can be used as GPIO outputs.

### Push Buttons

The application uses four active-low buttons. The button input is considered pressed when the GPIO reads `RESET`.

| Logical button | STM32 pin | Function |
|---|---|---|
| MODE | PA8 | Change operating mode / confirm tuning values |
| SELECT | PA9 | Advance manual phase / select tuning parameter |
| UP | PC7 | Increase selected tuning value |
| DOWN | PB6 | Decrease selected tuning value |

The GPIO inputs are configured with `GPIO_NOPULL`. The external button circuit must therefore provide a defined released logic level.

The onboard user button `B1` is configured on PC13, but it is not used by the application-level button handler in the current source.

### I2C Devices

I2C1 is configured in standard mode at **100 kHz** and remapped to PB8/PB9.

| Device | I2C bus | Address configured by firmware |
|---|---|---|
| DHT20 temperature/humidity sensor | I2C1 (PB8 SCL, PB9 SDA) | `0x38` (7-bit address) |
| LCD with I2C backpack | I2C1 (PB8 SCL, PB9 SDA) | `0x21` (7-bit address) |

The LCD driver shifts its 7-bit address when passing it to the STM32 HAL I2C functions.

### Other Configured Peripherals

| Peripheral | Configuration |
|---|---|
| TIM2 | Periodic interrupt used as the scheduler time base |
| USART2 | 115200 baud, 8 data bits, no parity, 1 stop bit; TX PA2, RX PA3 |
| LD2 | Onboard LED output on PA5 |

## Scheduler and Timing

The project uses a cooperative scheduler implemented in `scheduler.c`.

- `TIM2` generates the scheduler tick.
- The configured clock tree runs SYSCLK at 64 MHz.
- APB1 runs at 32 MHz; the TIM2 timer clock is 64 MHz because the APB1 prescaler is not 1.
- TIM2 prescaler is 6399 and auto-reload period is 99, giving a **10 ms scheduler tick**.
- The TIM2 interrupt calls `SCH_Update()`.
- The main loop calls `SCH_Dispatch_Tasks()` to execute tasks that become due.

Tasks registered by `main.c`:

| Task | Initial delay | Period |
|---|---:|---:|
| `timerRun` | 1 tick (10 ms) | 1 tick (10 ms) |
| `button_reading` | 1 tick (10 ms) | 1 tick (10 ms) |
| `fsm_automatic_run` | 1 tick (10 ms) | 1 tick (10 ms) |
| `fsm_manual_run` | 1 tick (10 ms) | 1 tick (10 ms) |
| `fsm_tuning_run` | 1 tick (10 ms) | 1 tick (10 ms) |
| `sensor_start_task` | 100 ticks (1 s) | 200 ticks (2 s) |
| `display_task` | 10 ticks (100 ms) | 20 ticks (200 ms) |

The DHT20 measurement is triggered periodically. The firmware schedules a read after 8 ticks (80 ms) and retries a busy sensor response up to three times, with 3 ticks (30 ms) between retries.

## Project Structure

```text
Traffic-Light-System/
├── Core/
│   ├── Inc/
│   │   ├── button.h
│   │   ├── dht20.h
│   │   ├── fsm_automatic.h
│   │   ├── fsm_manual.h
│   │   ├── fsm_tuning.h
│   │   ├── global.h
│   │   ├── lcd.h
│   │   ├── main.h
│   │   ├── scheduler.h
│   │   ├── software_timer.h
│   │   └── traffic_light.h
│   ├── Src/
│   │   ├── button.c
│   │   ├── dht20.c
│   │   ├── fsm_automatic.c
│   │   ├── fsm_manual.c
│   │   ├── fsm_tuning.c
│   │   ├── global.c
│   │   ├── lcd.c
│   │   ├── main.c
│   │   ├── scheduler.c
│   │   ├── software_timer.c
│   │   └── traffic_light.c
│   └── Startup/
├── Debug/                 # STM32CubeIDE Debug build output
├── Drivers/               # STM32 HAL and CMSIS drivers
├── .project
├── .cproject
├── .mxproject
├── Traffic-Light-System.ioc
└── Assignment.pdsprj      # Proteus project file
```

### Main Source Modules

| Module | Responsibility |
|---|---|
| `main.c` | HAL/peripheral initialization, task registration, TIM2 callback, main dispatch loop |
| `traffic_light.c/.h` | Encodes colors and writes the two roads' GPIO outputs |
| `fsm_automatic.c` | Automatic traffic-light sequence |
| `fsm_manual.c` | Button-controlled manual sequence |
| `fsm_tuning.c` | Timing parameter editing and validation |
| `button.c/.h` | Button sampling, debounce, short-press and long-press flags |
| `scheduler.c/.h` | Cooperative task scheduler |
| `software_timer.c/.h` | Software timers used by the FSMs |
| `dht20.c/.h` | DHT20 initialization, measurement trigger, data read and CRC check |
| `lcd.c/.h` | LCD control over I2C |
| `global.c/.h` | Shared application state, button indexes, timer indexes and default durations |

## Build and Flash Instructions

1. Install **STM32CubeIDE** with STM32CubeF1 support.
2. Open STM32CubeIDE.
3. Select **File → Import → Existing Projects into Workspace**.
4. Choose the extracted `Traffic-Light-System` project directory.
5. Confirm that the project is detected and finish the import.
6. Build the project using **Project → Build Project** (or the build button).
7. Connect the X-NUCLEO-F103RB board to the computer through its supported ST-LINK interface.
8. Select the project and use **Run → Debug** or **Run → Run** to program the STM32F103RB.
9. Confirm that the project builds successfully and that the target board starts in Automatic Mode.

Before flashing, check that the connected modules match the pin assignments and I2C addresses documented above. The current firmware has `TL_SIGNAL_TEST` set to `0`, so it skips the GPIO signal-test loop and proceeds to scheduler and FSM operation.

## Notes and Current Implementation Scope

- The firmware source configures the traffic-light outputs, four application buttons, DHT20, LCD, TIM2, and USART2.
- The application-level traffic-light logic uses the two-bit color encoding shown above.
- The project contains a Proteus project file (`Assignment.pdsprj`); the exact simulation model availability and wiring depend on the local Proteus installation.
- The source configures USART2, but the current application logic does not implement a UART command interface.
- `TL_SIGNAL_TEST` is a compile-time switch in `main.c`. Set it to `1` only when intentionally running the GPIO test loop; use `0` for normal project operation.

## Team Members

- **Lê Hoàng Phúc** - 2452990

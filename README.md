# STM32 Environmental Data Logger

An embedded environmental monitoring system built with the STM32F446RE microcontroller and the Bosch BME280 sensor. The firmware schedules measurements using a hardware timer, reads compensated temperature, relative humidity and atmospheric pressure over I²C, and streams measurements via UART to a Python application that validates and stores them in CSV files.

**V1 validation:** 1,872 consecutive measurements over 31 minutes and 11 seconds at 1 Hz, with no missing or duplicate sample IDs.

<img src="docs/images/hardware-setup.jpg" width="700" alt="STM32 hardware setup">

## Project demonstration


https://github.com/user-attachments/assets/e8872183-1181-42b2-afc0-af1f9b119421

<img src="docs/images/system-in-action.jpg" width="420" alt="System in operation">

## Features

- Hardware-timer-driven measurement scheduling at 1 Hz.
- Short interrupt service routine (ISR) and atomic consumption of a shared measurement flag.
- Official Bosch BME280 driver with a custom STM32 HAL adapter.
- Modular Embedded C firmware with explicit status codes and bounded communication timeouts.
- UART measurement and sensor error reporting through the onboard ST-LINK virtual COM port.
- Python CLI logger with message validation, host timestamps and a separate CSV file for each session.
- Parser unit tests, physical fault-injection tests and end-to-end stability validation.

## System architecture

```mermaid
flowchart TD
    subgraph MCU[STM32F446RE firmware]
        TIM["TIM3 interrupt · 1 Hz"] --> SCHED["Scheduler · pending flag"]
        SCHED --> MAIN[Main loop]
        MAIN --> SENSOR[Sensor module]
        SENSOR --> BOSCH[Bosch BME280 driver]
        BOSCH --> PORT[STM32 HAL adapter]
        PORT --> I2C[I2C1]
        MAIN --> UART[UART communication module]
        UART --> USART[USART2]
        MAIN --> LED[Status LED]
    end
    I2C <-->|100 kHz| BME[BME280 sensor]
    USART -->|115200 baud| VCP[ST-LINK virtual COM port]
    VCP -->|USB| PY[Python CSV logger]
    PY --> CSV[Timestamped CSV file]
```

TIM3 signals the main loop once per second. The ISR only sets a flag; sensor reads, message formatting and UART transmission execute in the main context. A short critical section protects the flag's read-and-clear operation and restores the previous interrupt state.

The BME280 operates in normal mode with 1× oversampling for all three quantities, a 500 ms standby setting and the internal IIR filter disabled. The application reads compensated values from the Bosch driver and converts pressure from Pa to hPa before transmission.

## Hardware and wiring

| Component | Details |
| --- | --- |
| Development board | ST NUCLEO-F446RE (ARM Cortex-M4) |
| Environmental sensor | Bosch BME280, GY-BME breakout |
| Connections | Four jumper wires and a USB data cable |
| Host | Computer with Python and a serial port |

Connect the sensor with the board unpowered:

| BME280 breakout | NUCLEO-F446RE | Function |
| --- | --- | --- |
| VIN | 3V3 | 3.3 V supply |
| GND | GND | Common ground |
| SCL | D15 / PB8 | I2C1 clock |
| SDA | D14 / PB9 | I2C1 data |

```mermaid
flowchart LR
    subgraph N[NUCLEO-F446RE]
        V[3V3]
        G[GND]
        C[D15 / PB8]
        D[D14 / PB9]
        U[ST-LINK USB]
    end
    subgraph B[BME280 breakout]
        VIN[VIN]
        GND[GND]
        SCL[SCL]
        SDA[SDA]
    end
    V --- VIN
    G --- GND
    C --- SCL
    D --- SDA
    U <-->|USB data cable| PC[Host computer]
```

I²C requires pull-up resistors on SCL and SDA. The MCU pins are configured as alternate-function open-drain without internal pull-ups; verify that the breakout provides appropriate pull-ups, or add suitable external pull-ups if required. Power the breakout from **3V3**, not the NUCLEO VIN pin.

<img src="docs/images/bme280-closeup.jpg" width="300" alt="BME280 sensor close-up">

### Peripheral configuration

| Parameter | Value |
| --- | --- |
| System clock / TIM3 input clock | 84 MHz / 84 MHz |
| TIM3 prescaler / auto-reload | 8399 / 9999 |
| Measurement scheduling rate | 1 Hz |
| I²C interface | I2C1, 100 kHz, 7-bit addressing |
| BME280 I²C address | `0x76` |
| UART interface | USART2, PA2 (TX), PA3 (RX) |
| Serial settings | 115200 baud, 8 data bits, no parity, 1 stop bit |
| Status LED | PA5 |
| HAL I²C / UART timeout arguments | 100 ms / 100 ms |
| Host serial read timeout | 2 s |

The TIM3 update frequency is `84,000,000 / ((8399 + 1) × (9999 + 1)) = 1 Hz`.

## Repository structure

```text
Core/
├── Inc/                         # Firmware headers
└── Src/
    ├── main.c                   # Initialization and application control flow
    ├── scheduler.c              # Timer-driven scheduling and ISR callback
    ├── sensor.c                 # BME280 initialization and measurement API
    ├── bme280_port.c            # Bosch-to-HAL I2C and delay adapter
    └── uart_comm.c              # UART formatting and transmission
Drivers/
├── BME280/                      # Official Bosch sensor driver
├── CMSIS/                       # CMSIS device and core support
└── STM32F4xx_HAL_Driver/         # STM32 HAL
tools/                          # Host-side tools (see below)
```

The `tools/` directory contains `csv_logger.py`, `test_csv_logger.py` and `requirements.txt`. The root contains the STM32CubeIDE project metadata, CubeMX `.ioc` configuration and linker scripts. Generated build outputs, virtual environments and runtime CSV/log files are excluded from Git.

## Getting started

### 1. Clone and flash the firmware

Requirements: STM32CubeIDE with the STM32F4 toolchain, a NUCLEO-F446RE board, the wired BME280 breakout and a USB data cable.

```bash
git clone https://github.com/orisharabi/stm32-environmental-data-logger.git
cd stm32-environmental-data-logger
```

1. Connect the NUCLEO board to the host through its ST-LINK USB port.
2. Import the cloned directory as an existing STM32CubeIDE project.
3. Select the **Debug** build configuration and build the project.
4. Flash the firmware to the board using STM32CubeIDE and allow it to run.

Use the checked-in project settings. The validated Debug configuration enables floating-point formatting for `snprintf`. The Release configuration has not been validated as part of V1.

### 2. Set up the Python logger

Python 3.9 or newer is required by the type annotations in the logger. Run the following commands from the repository root.

macOS / Linux:

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r tools/requirements.txt
```

Windows (PowerShell):

```powershell
py -3 -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install -r tools/requirements.txt
```

The logger uses `pyserial==3.5` and the Python standard library.

### 3. Identify the serial port and run

```bash
python -m serial.tools.list_ports
```

Close any serial terminal that is already using the port. Replace the example port with the one assigned to the NUCLEO board:

```bash
python tools/csv_logger.py --port /dev/cu.usbmodem11303
```

On Linux the port may be `/dev/ttyACM0`; on Windows it may be `COM3`.

Valid measurements are printed to the terminal and appended to a unique `tools/measurements_<session_id>.csv` file. Press `Ctrl+C` to stop logging and close the connection and file. Each new logger session creates a new CSV file.

## Communication protocol and data format

The firmware sends newline-terminated ASCII messages. Measurement messages contain five comma-separated fields:

```text
DATA,<sample_id>,<temperature_c>,<humidity_percent>,<pressure_hpa>
```

Example from the final stability test:

```text
DATA,1,22.15,72.24,1005.15
```

Sensor error messages use the following format:

```text
ERROR,SENSOR_INIT
ERROR,SENSOR_READ
ERROR,SENSOR_INVALID_ARG
```

The Python logger rejects malformed records, invalid encoding, incomplete messages, sample IDs outside the unsigned 32-bit range and non-finite numeric values. Sensor errors and serial warnings are reported in the terminal, not stored as CSV measurements.

Example CSV output:

```csv
timestamp,sample_id,temperature_c,humidity_percent,pressure_hpa
2026-12-01T10:00:19+02:00,1,22.15,72.24,1005.15
2026-12-01T10:00:20+02:00,2,22.15,72.27,1005.18
```

Timestamps are generated by the host when a valid message is received, in local time with a UTC offset and one-second resolution. Sample IDs count measurement attempts after successful sensor initialization and restart after MCU reset; they are not globally unique across sessions or resets.

### Live data logging

<img src="docs/images/live-logging.png" width="600" alt="Real-time measurement logging">

## Validation and testing

### Parser unit tests

Run from the repository root with the virtual environment active:

```bash
python -m unittest discover -s tools -p 'test_*.py' -v
```

Four unit-test methods cover 14 individual parser cases, including valid measurements, malformed messages, non-finite values, error messages and unsigned 32-bit sample ID boundaries.

### Hardware and integration tests

| Test | Observed behavior | Result |
| --- | --- | --- |
| Normal operation | Environmental measurements received and stored as CSV | PASS |
| Sensor disconnected after initialization | Sensor read error reported; invalid measurements not stored | PASS |
| Sensor reconnected after a read failure | Valid measurements resumed without MCU reset | PASS |
| Serial read timeout | Warning reported; logger continued waiting for data | PASS |
| MCU reset during logging | Logging resumed; sample IDs restarted | PASS |
| USB disconnected | Serial failure reported; logger exited without an unhandled traceback | PASS |
| User stops logger | Clean shutdown via `Ctrl+C` | PASS |

### Final end-to-end stability test

Test date: December 1, 2026. Firmware and logger revision: [`3ee5af5`](https://github.com/orisharabi/stm32-environmental-data-logger/commit/3ee5af55ec0ebda3b0c6e988c84951dc2f2a655f). The host remained connected for uninterrupted normal operation.

| Metric | Result |
| --- | ---: |
| First / last host timestamp | 10:00:19 / 10:31:30 (UTC+02:00) |
| Elapsed time between first and last record | 31 min 11 s |
| Valid CSV measurements | 1,872 |
| Sample ID range | 1–1872 |
| Missing / duplicate IDs | 0 / 0 |
| Mean observed sampling rate | 1.000 Hz |
| Consecutive timestamp intervals | 1,871 intervals of 1 s each |
| Terminal errors / warnings | None observed |
| Clean shutdown | PASS |
| Overall result | **PASS** |

The CSV was checked for record count, sequential IDs, timestamp intervals and finite numeric values. The terminal was observed for errors and warnings. These results validate end-to-end logging at the intended rate; host timestamps do not establish sub-second timing jitter or sensor calibration accuracy.

## Engineering decisions and known limitations

- The scheduler uses a binary pending flag rather than a queue. Multiple timer events can coalesce if processing is delayed; this is an explicit trade-off for the 1 Hz workload.
- I²C and UART use blocking HAL calls with configured timeout arguments outside interrupt context. The main loop uses polling rather than a low-power sleep strategy.
- Read failures after successful sensor initialization can recover on subsequent attempts. A failed startup initialization is reported once and requires MCU reset before retrying.
- The logger does not automatically reconnect after a serial disconnection. Restore the connection and start a new logger session.
- Data messages have no checksum or acknowledgement. Sample IDs make gaps observable in the CSV; the logger does not automatically detect or reject gaps or duplicate IDs.
- Host timestamps have one-second resolution. Precision timing, sensor calibration and power consumption are outside the scope of V1.

## Third-party components

The BME280 driver is provided by Bosch Sensortec. STM32 HAL and CMSIS components are included with their respective upstream license files under `Drivers/`. The application firmware, HAL adapter and Python logger integrate these components into the data acquisition system.

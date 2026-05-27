# Swan Blues – Ocean Sensing Platform

A modular, scalable firmware framework for the Blues Wireless Swan (STM32L4R5)
paired with the Adafruit Ultimate GPS FeatherWing.

---

## Directory structure

```
swan_blues/
├── platformio.ini               # Build environments & lib flags
├── include/
│   └── config.h                 # ← ALL tuneable constants live here
├── src/
│   └── main.cpp                 # Thin shim: setup() / loop() only
└── lib/
    ├── HAL/                     # Hardware Abstraction Layer
    │   ├── IUart.h              # Abstract UART interface
    │   └── ArduinoUart.h        # Concrete Arduino HardwareSerial wrapper
    ├── drivers/                 # Low-level hardware drivers (no app logic)
    │   ├── GpsTypes.h           # Shared POD structs (GpsFix, GpsDateTime)
    │   ├── GpsDriver.h/.cpp     # MTK3339 NMEA driver + state machine
    ├── services/                # Application / business-logic layer
    │   ├── GpsService.h/.cpp    # Sample gating, HDOP filter, structured log
    └── core/                    # Reusable infrastructure
        ├── Logger.h/.cpp        # Unified log (serial / SD / both)
        ├── Scheduler.h/.cpp     # Cooperative tick scheduler
        ├── SystemFsm.h/.cpp     # Top-level application state machine
```

---

## Wiring – Swan + Adafruit Ultimate GPS FeatherWing

The GPS FeatherWing stacks directly on the Swan Feather headers.
By default the module talks over `Serial1` (pins TX1 / RX1).

| GPS FeatherWing | Swan pin | Notes                          |
|-----------------|----------|-------------------------------|
| TX (GPS out)    | RX1      | NMEA sentences → MCU          |
| RX (GPS in)     | TX1      | MTK config commands ← MCU     |
| VIN             | 3V3      | Module runs on 3.3 V          |
| GND             | GND      |                               |
| PPS             | (any IO) | Optional – not yet used       |

`Serial1` is mapped to `_gpsUart(Serial1)` in `SystemFsm.cpp`.
Change this if you use a different UART.

---

## Quick start

1. Install [PlatformIO](https://platformio.org/).
2. Clone / copy this repository into your PlatformIO workspace.
3. Open a terminal in the project root:
   ```bash
   pio run -e swan_r5          # build
   pio run -e swan_r5 -t upload # flash
   pio device monitor           # serial monitor at 115200
   ```
4. Point the serial monitor at **115200 baud**.  
   With a clear sky view you should see lines like:
   ```
   [   12345][INFO ][GPS_SVC ] UTC 2025-06-01 14:22:30 | Lat 47.123456  Lon -122.654321  Alt 12.3m | Sats 9  HDOP 1.2
   ```

---

## Configuration quick-reference (`include/config.h`)

| Constant                      | Default | Effect                                        |
|-------------------------------|---------|-----------------------------------------------|
| `CFG_GPS_SAMPLE_INTERVAL_MS`  | 5000    | How often an accepted fix is logged           |
| `CFG_GPS_BAUD`                | 9600    | UART baud to the GPS module                   |
| `CFG_GPS_UPDATE_HZ`           | 1       | NMEA sentence rate (1 / 5 / 10 Hz)            |
| `CFG_GPS_MAX_HDOP`            | 5.0     | Fixes above this HDOP are discarded           |
| `CFG_SERIAL_BAUD`             | 115200  | USB-CDC debug serial rate                     |
| `CFG_TICK_MS`                 | 100     | Scheduler tick period                         |

Log verbosity and sink are set in `platformio.ini` build flags:

```ini
-DLOG_LEVEL=3          ; 0=OFF 1=ERROR 2=WARN 3=INFO 4=DEBUG
-DLOG_SINK=LOG_SINK_SERIAL   ; or LOG_SINK_SD / LOG_SINK_BOTH
```

---

## Architecture notes

### Layering rules
```
main.cpp
   └─ SystemFsm          (core)   – owns lifetime of all objects
        ├─ Scheduler      (core)   – cooperative tick dispatch
        ├─ GpsService     (service)– business logic, no hardware
        │    └─ GpsDriver (driver) – hardware, no business logic
        │         └─ IUart (HAL)  – abstracts HardwareSerial
        └─ Logger         (core)   – cross-cutting, used everywhere
```

**A layer may only depend on layers below it.**  
Services never `#include` HAL headers; drivers never `#include` service headers.

### Adding a new sensor (e.g. a pressure sensor)

1. Add `lib/HAL/ISpi.h` (or reuse `IUart.h` if UART-based).
2. Create `lib/drivers/PressureDriver.h/.cpp`.
3. Create `lib/services/PressureService.h/.cpp`.
4. In `SystemFsm`:
   - Declare member objects (`_pressureDriver`, `_pressureService`).
   - Call `begin()` on each in `SystemFsm::begin()`.
   - Register a scheduler task for `_pressureService.update()`.
5. No other files change.

### Adding the SD log sink

1. Implement `SDLogger::writeLine(const char*)` in a new `lib/core/SDLogger.cpp`.
2. Uncomment the stub in `Logger.cpp`.
3. Change `platformio.ini` to `-DLOG_SINK=LOG_SINK_BOTH`.
4. Set `CFG_SD_CS_PIN` in `config.h`.

### GpsDriver UART note

`Adafruit_GPS` internally holds a `Stream*`.  The current driver passes the
`HardwareSerial` pointer directly through the `ArduinoUart` wrapper.
For a cleaner unit-test setup you can subclass `Adafruit_GPS` and override
`read()` / `available()` to delegate to `IUart` – see the Adafruit GPS library
source for the virtual interface.

---

## Extending the state machine

`SystemFsm::State` currently defines `BOOT → RUNNING → SLEEP / FAULT`.  
To add low-power sleep:

1. Add your sleep entry logic in `SystemFsm::_enterSleep()`.
2. Schedule the transition (e.g. after N samples, or on a timer).
3. On wake, re-initialise hardware and call `_enterRunning()`.

---

## Dependencies

| Library                    | Version | Purpose                |
|----------------------------|---------|------------------------|
| Adafruit GPS Library       | ^1.7.4  | NMEA parser / MTK cmds |
| Adafruit BusIO             | ^1.16.1 | Required by above      |

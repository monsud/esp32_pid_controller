# ESP32 PID Controller

![ESP32](https://img.shields.io/badge/ESP32--S3-ESP--IDF%20v5.4.3-blue)
![FreeRTOS](https://img.shields.io/badge/FreeRTOS-multicore-green)
![MQTT](https://img.shields.io/badge/MQTT-HiveMQ-orange)
![License](https://img.shields.io/badge/license-MIT-lightgrey)

Closed-loop PID temperature controller running on ESP32-S3 with remote
configuration via MQTT, persistent SPIFFS logging, and real-time telemetry.
The thermal process is fully simulated — no external hardware required.

---

## Features

- **PID control loop at 10Hz** — positional form with anti-windup and bumpless transfer
- **Simulated first-order thermal process** — realistic model with Gaussian noise
- **Remote configuration via MQTT** — setpoint, gains (Kp/Ki/Kd), mode (AUTO/MANUAL), manual output
- **Real-time telemetry** — JSON publish every 500ms with SP, PV, error, output, mode
- **Alarm system** — HIGH/LOW thresholds with configurable confirmation samples and QoS 2 publish
- **Persistent logging** — SPIFFS with log rotation at 256KB
- **System health monitor** — heap usage and connectivity check every 5s
- **WiFi auto-reconnect** — with forced DNS (8.8.8.8) for hotspot/ICS networks
- **Fully configurable** — all parameters via `idf.py menuconfig`, no hardcoded values

---

## Architecture

```
┌──────────────────────────────────────────────────────────┐
│  PRIORITY 23 │ mqtt_manager_task   — broker I/O          │
│  PRIORITY 22 │ control_task        — PID loop @ 10Hz     │
│  PRIORITY 21 │ monitor_task        — health check @ 5s   │
│  PRIORITY 20 │ alarm_manager_task  — threshold detection  │
│  PRIORITY  2 │ logger_task         — SPIFFS write         │
└──────────────────────────────────────────────────────────┘

process_model ──► control_task ──► pid_controller ──► output
                       │                                 │
                  alarm_manager                 mqtt_manager (publish)
                       │
                  logger_task (SPIFFS)

mqtt_manager (subscribe) ──► g_cmd_queue ──► control_task
```

---

## MQTT Topics

| Topic | Direction | QoS | Payload |
|-------|-----------|-----|---------|
| `/pid/node/esp32/control/state` | Publish | 1 | `{"ts":…,"sp":…,"pv":…,"err":…,"out":…,"mode":"AUTO","kp":…,"ki":…,"kd":…}` |
| `/pid/node/esp32/control/setpoint` | Subscribe | 1 | `{"setpoint": 50.0}` |
| `/pid/node/esp32/control/gains` | Subscribe | 1 | `{"kp": 2.0, "ki": 0.5, "kd": 0.1}` |
| `/pid/node/esp32/control/mode` | Subscribe | 1 | `{"mode": 0}` (0=AUTO, 1=MANUAL) |
| `/pid/node/esp32/control/output` | Subscribe | 1 | `{"output": 45.0}` |
| `/pid/node/esp32/alarm` | Publish | 2 | `{"type":"HIGH","pv":…,"threshold":…,"active":true}` |
| `/pid/node/esp32/node/health` | Publish | 0 | `{"free_heap":…,"wifi":true,"mqtt":true}` |

---

## Process Model

The thermal process is simulated using a **first-order model** discretised
with the Euler forward method:

```
dT/dt = ( K × u  −  (T − T_amb) ) / τ
```

| Parameter | Value | Description |
|-----------|-------|-------------|
| `K` | 0.8 | Steady-state gain |
| `τ` | 10 s | Thermal time constant |
| `T_amb` | 20 °C | Ambient temperature |
| Noise | ±0.1 °C | Gaussian (Box-Muller) |
| Sample period | 100 ms | 10 Hz control loop |

---

## Project Structure

```
esp32_pid_controller/
├── CMakeLists.txt
├── partitions.csv
└── main/
    ├── CMakeLists.txt
    ├── Kconfig.projbuild
    ├── main.c
    ├── config.h
    ├── types.h
    ├── rtos_handles.h / .c
    ├── wifi_manager.h / .c
    ├── mqtt_manager.h / .c
    ├── pid_controller.h / .c
    ├── process_model.h / .c
    ├── control_task.h / .c
    ├── alarm_manager.h / .c
    ├── logger_task.h / .c
    └── system_monitor.h / .c
```

---

## Requirements

- ESP32-S3 devkit (or any ESP32-S3 module)
- [ESP-IDF v5.4.3](https://github.com/espressif/esp-idf)
- WiFi 2.4GHz network
- MQTT broker (default: `broker.hivemq.com`)

---

## Build & Flash

```powershell
# Configure parameters (WiFi, MQTT broker, PID defaults, alarm thresholds)
idf.py menuconfig

# Full clean build
idf.py fullclean
idf.py build

# Erase flash and program (required first time for partition table)
idf.py -p COM20 erase-flash
idf.py -p COM20 flash monitor
```

---

## Configuration via menuconfig

All parameters are configurable without touching source code:

| Parameter | Kconfig symbol | Default |
|-----------|---------------|---------|
| WiFi SSID | `CONFIG_ESP_WIFI_SSID` | `AREA1` |
| WiFi Password | `CONFIG_ESP_WIFI_PASSWORD` | — |
| MQTT Broker URL | `CONFIG_BROKER_URL` | `mqtt://broker.hivemq.com` |
| MQTT Topic Prefix | `CONFIG_MQTT_TOPIC_PREFIX` | `/pid/node/esp32` |
| Default Kp | `CONFIG_PID_DEFAULT_KP_X100` | `200` (= 2.00) |
| Default Ki | `CONFIG_PID_DEFAULT_KI_X100` | `50` (= 0.50) |
| Default Kd | `CONFIG_PID_DEFAULT_KD_X100` | `10` (= 0.10) |
| Default Setpoint | `CONFIG_PID_DEFAULT_SETPOINT` | `50` °C |
| Alarm HIGH | `CONFIG_ALARM_THRESHOLD_HIGH` | `85` °C |
| Alarm LOW | `CONFIG_ALARM_THRESHOLD_LOW` | `5` °C |

> **Note:** Kp, Ki, Kd are stored as integers ×100 in Kconfig
> (Kconfig does not support float). They are converted in `config.h`.

---

## Known Limitations

- Sensor is simulated — no physical I2C/SPI driver
- JSON parsing is minimal (no external library) — malformed payloads are silently ignored
- No TLS on MQTT — suitable for development only
- SPIFFS log is not accessible remotely yet (planned for OTA phase)

---

## Roadmap

- [ ] MQTT bidirectional commands  (implemented)
- [ ] SPIFFS persistent logging  (implemented)
- [ ] Deep sleep between control cycles
- [ ] OTA firmware update via MQTT/HTTPS
- [ ] TLS on MQTT broker connection
- [ ] Real BME280 sensor driver

---

## License

MIT — free to use, modify and distribute.

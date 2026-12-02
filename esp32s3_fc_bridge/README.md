# ESP32-S3 First Officer — Unified Firmware (`FirstOfficer-ESP`)

Single unified firmware for **ESP32-S3 DevKitC-1 N8R8 / N16R8** (`8 MB` flash, `qio_opi`) supporting **both** **FC Mode (Onboard UART Wireless Bridge + Log Download + HUD)** and **PC Mode (Laptop USB Ground Transmission + Phone HUD)** automatically with no re-flashing needed.

- **Wi-Fi AP:** `FirstOfficer-ESP` &nbsp;|&nbsp; **Password:** `12345678`
- **Phone HUD:** `http://192.168.4.1/` *(4-Dial LXNAV + Voice + Crosswind + Light Mode + Full-Screen Messages + GPS Fix/Sats)*
- **Bridge Settings & UART Diagnostics:** `http://192.168.4.1/bridge`
- **MAVLink Server Ports:** `TCP 192.168.4.1:5760` (Mission Planner logs/params) and `UDP 14550`

---

## Mode 1: FC Mode — Wired to ArduPilot Flight Controller (Log Download + HUD)
Use this when the ESP32-S3 is connected directly to an ArduPilot FC telemetry UART inside the aircraft.

### Wiring (Crossover!)
| ESP32-S3 DevKitC-1 | Direction | ArduPilot FC UART (`TELEMx`) |
| --- | :---: | --- |
| `GPIO 18` (`RX`) | $\leftarrow$ | `TX` |
| `GPIO 17` (`TX`) | $\rightarrow$ | `RX` |
| `GND` | $\leftrightarrow$ | `GND` *(required common ground)* |
| `5V` | $\leftarrow$ | `5V` BEC (1.5A+ recommended for Wi-Fi peak current) |

### ArduPilot Configuration & Behavior
- Set **`SERIALx_PROTOCOL = 2`** (MAVLink2).
- Set **`SERIALx_BAUD = 921`** (`921600` recommended for high-speed DataFlash log downloads).
- **X.25 CRC Verification & Auto-Baud Probing:** Every decoded frame is validated against its MAVLink v1/v2 X.25 CRC to prevent baud-mismatch or electrical-noise garbage on the HUD and TCP bridge. If zero valid MAVLink packets arrive within `1.8 s`, the firmware automatically probes `921600 -> 115200 -> 57600 -> 460800 -> 230400 -> 1500000`, locking and saving the detected baud to NVS on the first valid packet.
- **Wireless Log Download & Parameters:** Join Wi-Fi **`FirstOfficer-ESP`**, set Mission Planner connection to **`TCP` -> `192.168.4.1` port `5760`**, then open **Ctrl+F -> MAVFtp** or **DataFlash Logs -> Download DataFlash Log via Mavlink**.
- **Auto HUD Stream Request:** When no Mission Planner TCP client is attached, the ESP32 automatically sends `REQUEST_DATA_STREAM` for Attitude (15 Hz), VFR_HUD (10 Hz), Position/GPS (5 Hz), Wind/Battery (3 Hz), and Sys Status (2 Hz).
- **Optional Flight-Safety Wi-Fi Sleep:** In `http://192.168.4.1/bridge`, you can enable *"Turn Wi-Fi OFF when FC is Armed"* (takes effect **only** when telemetry arrives over onboard FC UART `GPIO 17/18`).

---

## Mode 2: PC Mode — Plugged into Laptop USB (Ground Transmission + Phone HUD)
Use this at the field when Mission Planner is connected to the aircraft over telemetry radio/USB on your laptop, and you want to relay HUD + voice to your phone without internet or a PC hotspot.

### Setup
1. Plug USB-C into the ESP32-S3 DevKit's **`UART`** USB-C connector *(the CH343 USB-to-UART bridge, e.g. `COM7` — **not** the native `USB` JTAG port)*.
2. In **Mission Planner**, press **`Ctrl+F`** -> **Mavlink**.
3. Select the ESP32's **`COM` port** (CH343) at **`115200`** baud -> click **Connect**.
4. Connect your phone to Wi-Fi **`FirstOfficer-ESP`** (`12345678`) -> open **`http://192.168.4.1/`**.

### PC Mode Safeguards
- **Clean Binary `Serial`:** `Serial` runs at `115200` baud with **zero** ASCII debug prints (`CORE_DEBUG_LEVEL=0`), so Mission Planner's MAVLink forwarding parser stays clean.
- **Never Sleeps Wi-Fi When Armed:** Armed Wi-Fi sleep is automatically disabled whenever `lastUsbRxMs` is active (`< 10 s`), so the phone HUD stays online throughout the flight even if NVS sleep-on-arm was enabled previously.

---

## Build, Flash & Troubleshooting

### Build & Upload (CPU-Safe `-j 2`)
```bash
cd esp32s3_fc_bridge
pio run -j 2 -t upload --upload-port COM7
```
*(Replace `COM7` with your DevKit's `UART` COM port from Device Manager or `pio device list`.)*

### Onboard RGB LED (`GPIO 48` / `GPIO 38`) Status
| LED Color | Meaning |
| --- | --- |
| **Amber** | Booted / waiting for valid MAVLink telemetry |
| **Blue-Cyan** | Active CRC-verified MAVLink telemetry (HUD live) |
| **Green** *(brighter at > 1 KB/s)* | Mission Planner connected on TCP `5760` |
| **Purple** | Wi-Fi OFF (Armed Wi-Fi Sleep active in FC Mode) |

### `/bridge` Diagnostic Messages (`http://192.168.4.1/bridge`)
- **`LOCKED MAVLINK @ <baud> baud`**: Valid FC telemetry locked and forwarding cleanly.
- **`PROBING BAUD ... (<raw> B, <err> bad pkts)`**: Electrical signal is arriving on `GPIO 18`, but no valid MAVLink frames yet — verify `FC TX -> GPIO 18`, `FC RX -> GPIO 17` (not swapped), shared `GND`, and `SERIALx_PROTOCOL = 2`.
- **`0 bytes on GPIO18 RX`**: No UART data detected — check `TX -> RX` crossover, wiring continuity, and FC UART power/configuration.
